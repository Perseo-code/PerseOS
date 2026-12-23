#include <memory.h>
#include <drivers/vga/vga.h>
#include <stdbool.h>


struct BlockHeader* firstBlock = NULL;
size_t heap_end = 0;
bool called = false;
void heap_init() {
    if (called) return;
    uint32_t page = pmm_alloc_page(false);
    if (page == 0) {
        return;
    }

    bool mapped = vmm_map_page(page, HEAP_START, 3);
    if (!mapped) {pmm_free_page(page);return;}
    called = true;
    firstBlock = (struct BlockHeader*)HEAP_START;
    firstBlock->size =
        PAGE_SIZE - HEADER_SIZE;

    firstBlock->free = true;
    firstBlock->next = NULL;
    heap_end = PAGE_SIZE + HEAP_START;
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


void* kmalloc(uint32_t size)
{
    if (size == 0) return NULL;

    size = (size + 7) & ~7;

    if (firstBlock == NULL) return NULL;

    struct BlockHeader* current = firstBlock;
    struct BlockHeader* last = NULL;

    while (current != NULL)
    {
        if (current->free && current->size >= size)
            return allocateFromBlock(current, size);

        last = current;
        current = current->next;
    }

    uint32_t all_pages = (size + HEADER_SIZE + PAGE_SIZE - 1) / PAGE_SIZE;
    uint32_t expansion_base = heap_end;
    uint32_t mapped_bytes = all_pages * PAGE_SIZE;

    // Keep track of physical pages so we can roll back on failure.
    uint32_t physical_pages[all_pages];

    for (uint32_t i = 0; i < all_pages; i++)
    {
        uint32_t page = pmm_alloc_page(false);

        if (page == 0)
        {
            for (uint32_t j = 0; j < i; j++)
            {
                vmm_unmap_page(expansion_base + j * PAGE_SIZE);
                pmm_free_page(physical_pages[j]);
            }

            return NULL;
        }

        physical_pages[i] = page;

        if (!vmm_map_page(page, expansion_base + i * PAGE_SIZE, 3))
        {
            pmm_free_page(page);

            for (uint32_t j = 0; j < i; j++)
            {
                vmm_unmap_page(expansion_base + j * PAGE_SIZE);
                pmm_free_page(physical_pages[j]);
            }

            return NULL;
        }
    }

    struct BlockHeader* newBlock =
        (struct BlockHeader*)expansion_base;

    newBlock->size = mapped_bytes - HEADER_SIZE;
    newBlock->free = true;
    newBlock->next = NULL;

    heap_end += mapped_bytes;

    if (last->free)
    {
        last->size += HEADER_SIZE + newBlock->size;
        current = last;
    }
    else
    {
        last->next = newBlock;
        current = newBlock;
    }

    return allocateFromBlock(current, size);
}


void kfree(void* ptr)
{
    // Freeing NULL does nothing.
    if (ptr == NULL)
        return;

    // Find the actual block in the heap.
    struct BlockHeader* current = firstBlock;

    while (current != NULL)
    {
        if ((uint8_t*)current + HEADER_SIZE == (uint8_t*)ptr)
            break;

        current = current->next;
    }

    // Invalid pointer or block not found.
    if (current == NULL || current->free)
        return;

    // Mark the current block as free.
    current->free = true;

    // Coalescing (merge adjacent free blocks).
    current = firstBlock;

    while (current && current->next)
    {
        if (current->free && current->next->free)
        {
            current->size +=
                HEADER_SIZE + current->next->size;

            current->next = current->next->next;

            continue;
        }

        current = current->next;
    }
}



void* krealloc(void* ptr, size_t newSize)
{
    // Reallocate the selection.
    if (ptr == NULL)
        return kmalloc(newSize);

    if (newSize == 0)
    {
        kfree(ptr);
        return NULL;
    }

    // Find and validate the allocation.
    struct BlockHeader* current = firstBlock;

    while (current != NULL)
    {
        if ((uint8_t*)current + HEADER_SIZE == (uint8_t*)ptr)
            break;

        current = current->next;
    }

    if (current == NULL || current->free)
        return NULL;

    // Align the requested size.
    if (newSize > (size_t)-1 - 7)
        return NULL;

    size_t alignedNewSize = (newSize + 7) & ~(size_t)7;

    // SHRINKING
    if (alignedNewSize <= current->size)
    {
        if (current->size >= alignedNewSize + HEADER_SIZE + 8)
        {
            char* current_payload_start = (char*)current + HEADER_SIZE;

            struct BlockHeader* next_free_current =
                (struct BlockHeader*)(current_payload_start + alignedNewSize);

            next_free_current->size =
                current->size - alignedNewSize - HEADER_SIZE;

            next_free_current->free = true;
            next_free_current->next = current->next;

            current->size = alignedNewSize;
            current->next = next_free_current;

            // Merge with the following block if it is free.
            if (next_free_current->next != NULL &&
                next_free_current->next->free)
            {
                next_free_current->size +=
                    HEADER_SIZE + next_free_current->next->size;

                next_free_current->next =
                    next_free_current->next->next;
            }
        }

        return ptr;
    }

    // GROWING INTO THE NEXT FREE BLOCK
    if (current->next != NULL &&
        current->next->free &&
        (current->size + HEADER_SIZE + current->next->size) >= alignedNewSize)
    {
        current->size += HEADER_SIZE + current->next->size;
        current->next = current->next->next;

        // Split excess space if possible.
        if (current->size >= alignedNewSize + HEADER_SIZE + 8)
        {
            char* current_payload_start = (char*)current + HEADER_SIZE;

            struct BlockHeader* next_free_current =
                (struct BlockHeader*)(current_payload_start + alignedNewSize);

            next_free_current->size =
                current->size - alignedNewSize - HEADER_SIZE;

            next_free_current->free = true;
            next_free_current->next = current->next;

            current->size = alignedNewSize;
            current->next = next_free_current;
        }

        return ptr;
    }

    // ALLOCATE SOMEWHERE ELSE
    void* new_ptr = kmalloc(alignedNewSize);

    if (new_ptr == NULL)
        return NULL;

    memcpy(new_ptr, ptr, current->size);

    kfree(ptr);

    return new_ptr;
}

