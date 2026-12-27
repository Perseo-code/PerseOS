#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <multiboot_tags.h>
#define PAGE_SIZE 4096

extern uint32_t page_directory[1024];
extern uint32_t first_page_table[1024];
extern uint8_t *bitmap;
extern uint8_t *protection_bitmap;
extern uint8_t kernel_start;
extern uint8_t kernel_end;
void paging_init(void);
extern void paging_enable(uint32_t* page_directory);
void pmm_init(struct mb2_tag_mmap *mmap);
uint32_t pmm_alloc_page(bool protection);
bool pmm_free_page(uint32_t addr);

#define RECURSIVE_REGION_START 0xFFC00000

uint32_t* vmm_get_page_table(uint32_t dir_index, bool create, bool protect);
bool vmm_map_page(uint32_t phys_addr, uint32_t virt_addr, uint8_t flags);
bool vmm_unmap_page(uint32_t virt_addr);
uint32_t vmm_translate(uint32_t virtual_address);

static inline void invlpg(uint32_t addr) {
    asm volatile ("invlpg (%0)" :: "r"(addr) : "memory");
}

static inline void setBit(uint32_t bit) // Add reserve bit
{
    bitmap[bit / 8] |= 1 << (bit % 8);
}

static inline void setProtectionBit(uint32_t bit) {
    protection_bitmap[bit / 8] |= 1 << (bit % 8);
}

static inline void clearBit(uint32_t bit) // Remove reserve bit
{
    bitmap[bit / 8] &= ~(1 << (bit % 8));
}

static inline void clearProtectionBit(uint32_t bit) {
    protection_bitmap[bit / 8] &= ~(1 << (bit % 8));
}

static inline bool testBit(uint32_t bit) // See what value that reserve bit has
{
    return bitmap[bit / 8] & (1 << (bit % 8));
}

static inline bool testProtectionBit(uint32_t bit) {
    return protection_bitmap[bit / 8] & (1 << (bit % 8));
}