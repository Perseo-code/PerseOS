#include <paging/paging.h>
#include <error/error.h>
#include <string.h>
#include <debugger/debugger.h>
#define BITMAP_SIZE 2048
#define MAX_FRAMES 16384
uint8_t bitmap[BITMAP_SIZE];
uint8_t protection_bitmap[BITMAP_SIZE];
uint32_t page_directory[1024] __attribute__((aligned(4096))); // Each 4 KiB
uint32_t first_page_table[1024] __attribute__((aligned(4096))); // In total 8 KiB

#define DEBUG_HALT 0

void paging_init() {
    for (uint32_t i = 0; i < 1024; i++)
    {
        first_page_table[i] = (i * 0x1000) | 3;
    }

    memset(page_directory, 0, sizeof(page_directory));
    
    page_directory[0] =     
        ((uint32_t)first_page_table) | 3;
    
    page_directory[1023] = ((uint32_t)page_directory) | 3;
    paging_enable(page_directory);
}

void pmm_init()
{
    memset(bitmap, 0, BITMAP_SIZE);
    memset(protection_bitmap, 0, BITMAP_SIZE);    
    uint32_t kernel_start_index = (uintptr_t)&kernel_start / PAGE_SIZE;
    uint32_t kernel_end_index = ((uintptr_t)&kernel_end + PAGE_SIZE - 1) / PAGE_SIZE;
    for (uint32_t i = kernel_start_index; i < kernel_end_index; i++) {
        setBit(i);
        setProtectionBit(i);
    }
    for (uint32_t i = 0; i < 256; i++) {
        setBit(i);
        setProtectionBit(i);
    }

    /*println(testBit(256) ? "Bit 256 is active" : "Bit 256 is inactive");
    println(testBit(257) ? "Bit 257 is active" : "Bit 257 is inactive");
    println(testBit(269) ? "Bit 269 is active" : "Bit 269 is inactive");
    println(testBit(270) ? "Bit 270 is active" : "Bit 270 is inactive");
    print("Bitmap index 32: ");
    println(hexToString(bitmap[32]));*/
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
    for (uint32_t i = 0; i < MAX_FRAMES; i++) {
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
    if (addr / PAGE_SIZE >= MAX_FRAMES) return false;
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

TODO: Implement dynamic page table allocation.
Current architecture:
32-bit x86.
Classic non-PAE paging.
1024 Page Directory entries.
1024 Page Table entries per directory entry.
4 KiB pages.
Currently only the first 4 MiB are identity-mapped.
Tasks:
Implement dynamic Page Table allocation.
Allocate a physical page for a new Page Table using the PMM.
Make the allocated physical page accessible to the kernel.
Initialize all 1024 entries to zero.
Install the Page Table's physical address into the
appropriate Page Directory entry.
Set the required flags (Present, Writable, etc.).
Implement virtual-to-physical page mapping.
Handle existing mappings and allocation failures.
Invalidate the relevant TLB entry after changing mappings.
IMPORTANT:
The PMM currently tracks 64 MiB.
The PMM reserves the first 1 MiB.
The current paging setup maps only 4 MiB.
Physical memory addresses are currently being treated
as directly accessible pointers.
This assumption must be addressed before dynamically
accessing page tables outside the mapped region.
After implementing paging, revisit the kernel heap. 
*/