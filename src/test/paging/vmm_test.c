
#include <stdint.h>
#include <stdbool.h>

#include <paging/paging.h>

#define VMM_TEST_ADDRESS 0x00400000

bool vmm_test(void)
{
    // 1. Allocate a physical frame.
    uint32_t physical = pmm_alloc_page(false);

    if (physical == 0)
        return false;

    // 2. Map it into virtual memory.
    if (!vmm_map_page(physical, VMM_TEST_ADDRESS, 3)) {
        pmm_free_page(physical);
        return false;
    }

    // 3. Check basic translation.
    if (vmm_translate(VMM_TEST_ADDRESS) != physical)
        goto cleanup;

    // 4. Check translation with a non-zero offset.
    uint32_t offset = 0x234;

    if (vmm_translate(VMM_TEST_ADDRESS + offset) != physical + offset)
        goto cleanup;

    // 5. Mapping an already-mapped page should fail.
    if (vmm_map_page(physical, VMM_TEST_ADDRESS, 3))
        goto cleanup;

    // 6. Unmap the page.
    if (!vmm_unmap_page(VMM_TEST_ADDRESS))
        goto cleanup;

    // 7. Translation should now fail.
    if (vmm_translate(VMM_TEST_ADDRESS) != 0)
        goto cleanup;

    // 8. Unmapping it again should fail.
    if (vmm_unmap_page(VMM_TEST_ADDRESS))
        goto cleanup;

    // 9. Release the physical frame.
    return pmm_free_page(physical);

cleanup:
    vmm_unmap_page(VMM_TEST_ADDRESS);
    pmm_free_page(physical);
    return false;
}
