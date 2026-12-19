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

#define PAGE_SIZE 4096

static uint8_t* heap_start;
extern struct BlockHeader* firstBlock;
static uint8_t* heap_end;

void heap_init();
void* kmalloc(uintptr_t size);
void kfree(void*);
void* krealloc(void* ptr, uintptr_t size);

// I'm filled with DETERMINATION