#pragma once
#include <stdint.h>
#include <paging/paging.h>
#include <stddef.h>
#include <stdbool.h>

struct BlockHeader {
    uint32_t size;
    bool free;
    struct BlockHeader* next;
};

#define HEADER_SIZE \
    ((sizeof(struct BlockHeader) + 7) & ~(size_t)7)

#define HEAP_START 0xD0000000

extern struct BlockHeader* firstBlock;

void heap_init();
void* kmalloc(uintptr_t size);
void kfree(void*);
void* krealloc(void* ptr, uintptr_t size);

// I'm filled with DETERMINATION