#include <memory.h>
#include <drivers/vga/vga.h>
#include <stdbool.h>

#define HEADER_SIZE \
    ((sizeof(struct BlockHeader) + 7u) & ~7u)
#define PAGE_SIZE 4096
struct BlockHeader {
    uint32_t size;
    bool free;
    struct BlockHeader* next;
};

struct BlockHeader* firstBlock = NULL;

void heap_init() {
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

void* allocateFromBlock(struct BlockHeader* block, uintptr_t size) {
    if (block->size >= size + HEADER_SIZE + 8)
    {
        struct BlockHeader* newBlock =
            (struct BlockHeader*)
            (
                (uint8_t*)block
                + HEADER_SIZE
                + size
            );

        newBlock->size =
            block->size
            - size
            - HEADER_SIZE;

        newBlock->free = true;
        newBlock->next = block->next;

        block->next = newBlock;
        block->size = size;
    }

    block->free = false;

    return (uint8_t*)block + HEADER_SIZE;
}


void* kmalloc(uintptr_t size)
{
    // Align every allocation to 8 bytes.
    // Example:
    // 1  -> 8
    // 9  -> 16
    // 13 -> 16
    size = (size + 7) & ~7;

    // Start looking from the beginning of the heap.
    if (firstBlock == NULL) {
        return NULL;
    }
    struct BlockHeader* current = firstBlock;
    struct BlockHeader* last = NULL;
    /*print("firstBlock = ");
    print(hexToString((uint32_t)firstBlock));
    print("\n");

    if (firstBlock != NULL) {
        print("size = ");ough?
        if (current->free && current->size >= size)
        {
        print(intToString(firstBlock->size));
        print("\n");

        print("free = ");
        print(firstBlock->free ? "true\n" : "false\n");
    }*/
    // Walk through every current.
    while (current != NULL)
    {
        // Is this current free and large enough?
        if (current->free && current->size >= size)
        {
            // Allocate the block
            return allocateFromBlock(current, size);
        }

        // This current wasn't suitable.
        // Try the next one.
        last = current;
        current = current->next;
    }

    // No current was large enough.
    uint32_t page = pmm_alloc_page();

    if (page == 0) {
        // Out of physical memory
        return NULL;
    }
    
    struct BlockHeader* newBlock = (struct BlockHeader*)page;

    newBlock->size = PAGE_SIZE - HEADER_SIZE;
    newBlock->free = true;
    newBlock->next = NULL;

    // Add it to the linked list
    if (last->free)
    {
        last->size += HEADER_SIZE + PAGE_SIZE;
    }
    else
    {
        last->next = newBlock;
    }

    current = newBlock;
    return allocateFromBlock(newBlock, size);
}

void kfree(void* ptr)
{
    // Freeing NULL does nothing.
    if (ptr == NULL)
        return;

    // The user pointer points AFTER the header.
    //
    // Move backwards to recover it.
    struct BlockHeader* current =
        (struct BlockHeader*)
        (
            (uint8_t*)ptr
            - HEADER_SIZE
        );

    // Mark the current as free.
    // A future kmalloc() can reuse it.
    current->free = true;
    
    // Coalescing (Merge adjancent free currents)
    current = firstBlock;

    while (current && current->next)
    {
        if (current->free && current->next->free)
        {
            current->size +=
                HEADER_SIZE
                + current->next->size;

            current->next = current->next->next;

            continue;
        }

        current = current->next;
    }
}

void* krealloc(void* ptr, size_t newSize) {
    // Reallocate the selection.
    if (ptr == NULL) {
        return kmalloc(newSize);
    }

    if (newSize == 0) {
        kfree(ptr);
        return NULL;
    }

    struct BlockHeader* current = (struct BlockHeader*)((uint8_t*)ptr - HEADER_SIZE);
    
    size_t alignedNewSize = (newSize + 7) & ~7;
    if (alignedNewSize <= current->size) {
        

        if (current->size >= alignedNewSize + HEADER_SIZE + 8) {
            
            char* current_payload_start = (char*)current + HEADER_SIZE;
            struct BlockHeader* next_free_current = (struct BlockHeader*)(current_payload_start + alignedNewSize);

            next_free_current->size = current->size - alignedNewSize - HEADER_SIZE;
            next_free_current->free = true;
            next_free_current->next = current->next;

            current->size = alignedNewSize;
            current->next = next_free_current;
        }
        
        return ptr; 
    }

    if (current->next != NULL && current->next->free && (current->size + HEADER_SIZE + current->next->size) >= newSize) {
        current->size += HEADER_SIZE + current->next->size;
        current->next = current->next->next;

        return ptr;
    }

    void* new_ptr = kmalloc(newSize);
    if (new_ptr == NULL) return NULL;

    memcpy(new_ptr, ptr, current->size);

    kfree(ptr);
    return new_ptr;
}
