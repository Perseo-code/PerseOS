#include <paging/paging.h>
#include <error/error.h>
#include <string.h>
#include <debugger/debugger.h>
#include <multiboot_tags.h>
uint8_t *bitmap = NULL;
uint8_t *protection_bitmap = NULL;
uint32_t total_frames = 0;
uint32_t bitmap_size = 0;
uint32_t page_directory[1024] __attribute__((aligned(4096))); // Each 4 KiB
uint32_t first_page_table[1024] __attribute__((aligned(4096))); // In total 8 KiB

#define DEBUG_HALT 0

void paging_init() {
    memset(page_directory, 0, sizeof(page_directory));

    // Entry 0: 0..4 MiB (covers BIOS, VGA, Multiboot tags, kernel, and both bitmaps)
    for (uint32_t i = 0; i < 1024; i++) {
        first_page_table[i] = (i * 0x1000) | 3;
    }
    page_directory[0] = ((uint32_t)first_page_table) | 3;

    // Optional: map 4..8 MiB ONLY if protection_bitmap ever reaches past 4 MiB
    uintptr_t bm_end = (uintptr_t)protection_bitmap + bitmap_size;
    if (bm_end > 0x400000) {
        uint32_t *pt1 = (uint32_t *)pmm_alloc_page(true);
        for (uint32_t i = 0; i < 1024; i++) {
            pt1[i] = (0x400000 + i * 0x1000) | 3;
        }
        page_directory[1] = ((uint32_t)pt1) | 3;
    }

    page_directory[1023] = ((uint32_t)page_directory) | 3;
    paging_enable(page_directory);
}


void pmm_init(struct mb2_tag_mmap *mmap) {
    uint8_t *end = (uint8_t *)mmap + mmap->size;

    uint64_t max_addr = 0;
    for (struct mb2_mmap_entry *e = mmap->entries;
         (uint8_t *)e < end;
         e = (void *)((uint8_t *)e + mmap->entry_size))
    {
        if (e->type == MB2_MEMORY_AVAILABLE) {
            uint64_t top = e->addr + e->len;
            if (top > 0x100000000ULL) top = 0x100000000ULL; // 4 GiB limit for 32-bit
            if (top > max_addr) max_addr = top;
        }
    }

    total_frames = max_addr / PAGE_SIZE;
    bitmap_size = (total_frames + 7) / 8;

    uintptr_t k_end = ((uintptr_t)&kernel_end + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    bitmap = (uint8_t *)k_end;
    protection_bitmap = bitmap + bitmap_size;

    memset(bitmap, 0xFF, bitmap_size);
    memset(protection_bitmap, 0xFF, bitmap_size);

    for (struct mb2_mmap_entry *e = mmap->entries;
         (uint8_t *)e < end;
         e = (void *)((uint8_t *)e + mmap->entry_size))
    {
        if (e->type == MB2_MEMORY_AVAILABLE) {
            uint32_t end_frame = (e->addr + e->len) / PAGE_SIZE;
            if (end_frame > total_frames) end_frame = total_frames;

            for (uint32_t i = e->addr / PAGE_SIZE; i < end_frame; i++) {
                clearBit(i);
                clearProtectionBit(i);
            }
        }
    }

    uint32_t used_end = ((uintptr_t)protection_bitmap + bitmap_size + PAGE_SIZE - 1) / PAGE_SIZE;
    for (uint32_t i = 0; i < used_end; i++) {
        setBit(i);
        setProtectionBit(i);
    }
}


uint32_t vmm_create_virtual_addr(uint16_t directory_index, uint16_t table_index, uint16_t offset) {
    if (directory_index > 0x03FF || table_index > 0x03FF || offset > 0x0FFF) {
        RAISE(MEMERR, ERR_INVALID_PARAMS_VMM, false, NULL);
        return 0;
    }
    uint32_t result = ((uint32_t)directory_index << (10 + 12)) | ((uint32_t)table_index << 12) | ((uint32_t)offset);
    return result;
}

struct Data {
    uint32_t dir_index;
    uint32_t table_index;
    uint32_t offset;
};

struct Data vmm_decode_virtual_address(uint32_t virtual_addr) {
    struct Data result;
    result.dir_index = virtual_addr >> (12 + 10);
    result.table_index = virtual_addr >> (12) & 0x000003FF;
    result.offset = virtual_addr & 0x00000FFF;
    return result;
}

uint32_t index_to_virtual_address(uint32_t dir_index) {
    return 0xFFC00000 + (dir_index * 0x1000);
}

uint32_t pmm_alloc_page(bool protect)
{
    for (uint32_t i = 0; i < total_frames; i++) {
        if (!testBit(i) && !testProtectionBit(i)) {
            setBit(i);
            if (protect) setProtectionBit(i);
            return i * PAGE_SIZE;
        }
    }

    return 0;
}

bool pmm_free_page(uint32_t addr)
{
    if (addr % PAGE_SIZE != 0) return false;
    if (addr / PAGE_SIZE >= total_frames) return false;
    if (!testBit(addr / PAGE_SIZE)) return false;
    if (testProtectionBit(addr / PAGE_SIZE)) return false;
    clearBit(addr / PAGE_SIZE);
    return true;
}

uint32_t* vmm_get_page_table(uint32_t dir_index, bool create, bool protect) {
    if (dir_index >= 1023) return NULL;
    uint32_t page = page_directory[dir_index];
    if (!create && !(page & 1)) return NULL;
    if (create) {
        if (page & 1) return NULL;
        TIMED_CHECKPOINT("Allocating page\n");
        page = pmm_alloc_page(protect);
        print(hexToString(page));
        print("\n");
    }
    if (page == 0) return NULL;
    if (create) page_directory[dir_index] = page | 3;
    TIMED_CHECKPOINT("Creating virtual address \n");
    uint32_t virt_addr = index_to_virtual_address(dir_index);
    uint32_t* result = (uint32_t*)virt_addr;
    if (create) {
        invlpg(virt_addr);
        TIMED_CHECKPOINT("invalidating virtual address \n");
        result[0] = 0;
        result[1023] = 0;
        TIMED_CHECKPOINT("after writing a 0");
        memset(result, 0, PAGE_SIZE);
        TIMED_CHECKPOINT("after memset\n");
    }
    return result;
}

bool vmm_map_page(uint32_t phys_addr, uint32_t virt_addr, uint8_t flags) {
    if (flags > 0x07) return false;
    if (!(flags & 1)) return false;
    if (virt_addr >= RECURSIVE_REGION_START) return false;
    if (((phys_addr % PAGE_SIZE)) != 0 || ((virt_addr % PAGE_SIZE) != 0)) return false;
    struct Data virt_data = vmm_decode_virtual_address(virt_addr);
    uint32_t* page_table = NULL;
    uint32_t index = page_directory[virt_data.dir_index];
    if (!(index & 1)) {
        page_table = vmm_get_page_table(virt_data.dir_index, true, false);
    } else {
        page_table = vmm_get_page_table(virt_data.dir_index, false, false);
    }
    if (page_table == NULL) return false;
    uint32_t* entry = &page_table[virt_data.table_index];
    if (*entry & 1) return false;
    *entry = phys_addr | ((uint32_t)flags);
    invlpg(virt_addr);
    TIMED_CHECKPOINT("invalidating virtual address \n");
    return true;
}


bool vmm_unmap_page(uint32_t virt_addr) {
    if (virt_addr % PAGE_SIZE != 0) return false;
    if (virt_addr >= RECURSIVE_REGION_START) return false;
    struct Data virt_data = vmm_decode_virtual_address(virt_addr);
    uint32_t* page_table = vmm_get_page_table(virt_data.dir_index, false, false);
    if (page_table == NULL) return false;
    uint32_t* pte = &page_table[virt_data.table_index];
    if (!(*pte & 1)) return false;
    *pte = 0;
    invlpg(virt_addr);
    return true;
}

uint32_t vmm_translate(uint32_t virtual_address) { // Translate from virtual address to physical address
    struct Data d = vmm_decode_virtual_address(virtual_address);
    uint32_t* page_table = vmm_get_page_table(d.dir_index, false, false);
    if (page_table == NULL) return 0;
    uint32_t* pte = &page_table[d.table_index];
    if (!(*pte & 1)) return 0;
    return (*pte & 0xFFFFF000) + d.offset;
}
/*
I hate this part of OS developing ;-;
*/