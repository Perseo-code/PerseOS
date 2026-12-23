
#include <stdint.h>
#include <stddef.h>

#include <tests/memory/memorytest.h>

// --------------------------------------------------
// Test utilities
// --------------------------------------------------

static bool check(bool condition, const char* name)
{
    if (condition)
    {
        print("[PASS] ");
        println(name);
    }
    else
    {
        print("[FAIL] ");
        println(name);
    }

    return condition;
}

static bool check_pattern(uint8_t* ptr, size_t size, uint8_t value)
{
    for (size_t i = 0; i < size; i++)
    {
        if (ptr[i] != value)
            return false;
    }

    return true;
}

static void fill_pattern(uint8_t* ptr, size_t size, uint8_t value)
{
    for (size_t i = 0; i < size; i++)
        ptr[i] = value;
}


// --------------------------------------------------
// 1. Basic allocation
// --------------------------------------------------

bool test_basic_allocation(void)
{
    uint8_t* a = kmalloc(16);
    uint8_t* b = kmalloc(32);
    uint8_t* c = kmalloc(64);

    if (!a || !b || !c)
    {
        if (a) kfree(a);
        if (b) kfree(b);
        if (c) kfree(c);

        return check(false, "Basic allocation");
    }

    fill_pattern(a, 16, 'A');
    fill_pattern(b, 32, 'B');
    fill_pattern(c, 64, 'C');

    bool valid =
        check_pattern(a, 16, 'A') &&
        check_pattern(b, 32, 'B') &&
        check_pattern(c, 64, 'C');

    kfree(a);
    kfree(b);
    kfree(c);

    return check(valid, "Basic allocation");
}


// --------------------------------------------------
// 2. Splitting and coalescing
// --------------------------------------------------

bool test_coalescing(void)
{
    uint8_t* a = kmalloc(64);
    uint8_t* b = kmalloc(64);
    uint8_t* c = kmalloc(64);

    if (!a || !b || !c)
    {
        if (a) kfree(a);
        if (b) kfree(b);
        if (c) kfree(c);

        return check(false, "Coalescing allocation");
    }

    // Free blocks in a non-sequential order.
    kfree(b);
    kfree(a);
    kfree(c);

    // All three should now be part of a merged region.
    size_t combined_size = 192 + (2 * HEADER_SIZE);

    uint8_t* merged = kmalloc(combined_size);

    bool valid = merged == a;

    if (merged)
        kfree(merged);

    return check(valid, "Coalescing");
}


// --------------------------------------------------
// 3. Heap expansion
// --------------------------------------------------

bool test_heap_expansion(void)
{
    // Request more than one page.
    size_t size = PAGE_SIZE * 3;

    uint8_t* ptr = kmalloc(size);

    if (!ptr)
        return check(false, "Heap expansion");

    fill_pattern(ptr, size, 'X');

    bool valid = check_pattern(ptr, size, 'X');

    kfree(ptr);

    return check(valid, "Heap expansion");
}


// --------------------------------------------------
// 4. krealloc
// --------------------------------------------------

bool test_krealloc(void)
{
    uint8_t* ptr = kmalloc(32);

    if (!ptr)
        return check(false, "krealloc initial allocation");

    fill_pattern(ptr, 32, 'R');

    // Shrinking.
    uint8_t* smaller = krealloc(ptr, 16);

    if (!smaller)
    {
        kfree(ptr);
        return check(false, "krealloc shrinking");
    }

    bool shrink_valid =
        check_pattern(smaller, 16, 'R');

    // Growing.
    uint8_t* larger = krealloc(smaller, 128);

    if (!larger)
    {
        kfree(smaller);
        return check(false, "krealloc growing");
    }

    bool grow_valid =
        check_pattern(larger, 16, 'R');

    // Check newly available memory can be written.
    fill_pattern(larger + 16, 112, 'G');

    bool new_space_valid =
        check_pattern(larger + 16, 112, 'G');

    kfree(larger);

    return check(
        shrink_valid && grow_valid && new_space_valid,
        "krealloc resizing and preservation"
    );
}


// --------------------------------------------------
// 5. Invalid operations
// --------------------------------------------------

bool test_invalid_operations(void)
{
    // NULL operations.
    kfree(NULL);

    bool null_realloc =
        krealloc(NULL, 32) != NULL;

    // Double-free.
    void* ptr = kmalloc(32);

    if (!ptr)
        return check(false, "Invalid operations");

    kfree(ptr);
    kfree(ptr);

    // Invalid interior pointer.
    kfree((uint8_t*)ptr + 1);

    // Verify allocator still works.
    void* another = kmalloc(32);

    bool valid = null_realloc && another != NULL;

    if (another)
        kfree(another);

    return check(valid, "Invalid operations");
}


// --------------------------------------------------
// 6. Stress testing
// --------------------------------------------------

#define STRESS_COUNT 100
#define STRESS_SIZE 64

bool test_stress(void)
{
    uint8_t* allocations[STRESS_COUNT] = {0};

    // Allocate and fill.
    for (uint32_t i = 0; i < STRESS_COUNT; i++)
    {
        allocations[i] = kmalloc(STRESS_SIZE);

        if (!allocations[i])
            goto failure;

        fill_pattern(
            allocations[i],
            STRESS_SIZE,
            (uint8_t)i
        );
    }

    // Free every second allocation.
    for (uint32_t i = 0; i < STRESS_COUNT; i += 2)
    {
        kfree(allocations[i]);
        allocations[i] = NULL;
    }

    // Allocate new blocks in the freed spaces.
    for (uint32_t i = 0; i < STRESS_COUNT; i += 2)
    {
        allocations[i] = kmalloc(STRESS_SIZE);

        if (!allocations[i])
            goto failure;

        fill_pattern(
            allocations[i],
            STRESS_SIZE,
            (uint8_t)(255 - i)
        );
    }

    // Verify every allocation.
    for (uint32_t i = 0; i < STRESS_COUNT; i++)
    {
        uint8_t expected =
            (i % 2 == 0) ? (uint8_t)(255 - i) : (uint8_t)i;

        if (!check_pattern(
            allocations[i],
            STRESS_SIZE,
            expected))
        {
            goto failure;
        }
    }

    for (uint32_t i = 0; i < STRESS_COUNT; i++)
        kfree(allocations[i]);

    return check(true, "Stress testing");

failure:

    for (uint32_t i = 0; i < STRESS_COUNT; i++)
    {
        if (allocations[i])
            kfree(allocations[i]);
    }

    return check(false, "Stress testing");
}


// --------------------------------------------------
// Test entry point
// --------------------------------------------------

void memory_run_tests(void)
{
    uint32_t passed = 0;
    uint32_t failed = 0;

    println("=== PerseOS Memory Tests ===");

    if (test_basic_allocation()) passed++;
    else failed++;

    if (test_coalescing()) passed++;
    else failed++;

    if (test_heap_expansion()) passed++;
    else failed++;

    if (test_krealloc()) passed++;
    else failed++;

    if (test_invalid_operations()) passed++;
    else failed++;

    if (test_stress()) passed++;
    else failed++;

    println("============================");

    print("Passed: ");
    println(intToString(passed));

    print("Failed: ");
    println(intToString(failed));
}
