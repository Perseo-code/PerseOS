#pragma once

#include <stdint.h>
#include <stdbool.h>
#define PAGE_SIZE 4096

extern uint32_t page_directory[1024];
extern uint32_t first_page_table[1024];
extern uint8_t bitmap[2048];
extern uint8_t protection_bitmap[2048];
extern uint8_t kernel_start;
extern uint8_t kernel_end;
void paging_init();
extern void paging_enable(uint32_t* page_directory);
void pmm_init();
uint32_t pmm_alloc_page(bool protection);
bool pmm_free_page(uint32_t addr);
uint32_t* vmm_get_page_table(uint32_t dir_index, bool create, bool protect);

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