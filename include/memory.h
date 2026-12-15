#pragma once
#include <stdint.h>
#include <paging/paging.h>
#include <stddef.h>
//#include <drivers/vga/vga.hpp>
struct BlockHeader {
    uint32_t size;
    bool free;
    struct BlockHeader* next;
};

#define HEADER_SIZE \
    (sizeof(struct BlockHeader) + 7) & ~7;
static uint8_t* heap_start;
extern struct BlockHeader* firstBlock;
static uint8_t* heap_end;

inline void heap_init() {
    uint32_t page = pmm_alloc_page();
    if (page == 0) {
        return;
    }
    firstBlock = (struct BlockHeader*)page;
    firstBlock->size =
        4096 - HEADER_SIZE;

    firstBlock->free = true;
    firstBlock->next = NULL;
}
void* kmalloc(uintptr_t size);
void kfree(void*);
void* krealloc(void* ptr, uintptr_t size);

// I'm filled with DETERMINATION