
#include <stdint.h>
#include <stddef.h>
#include <drivers/vga/vga.h>
#include <memory.h>
// --------------------------------------------------
// Test utilities
// --------------------------------------------------

static bool check(bool condition, const char* name);

static bool check_pattern(uint8_t* ptr, size_t size, uint8_t value);

static void fill_pattern(uint8_t* ptr, size_t size, uint8_t value);

// --------------------------------------------------
// 1. Basic allocation
// --------------------------------------------------

bool test_basic_allocation(void);


// --------------------------------------------------
// 2. Splitting and coalescing
// --------------------------------------------------

bool test_coalescing(void);


// --------------------------------------------------
// 3. Heap expansion
// --------------------------------------------------

bool test_heap_expansion(void);


// --------------------------------------------------
// 4. krealloc
// --------------------------------------------------

bool test_krealloc(void);


// --------------------------------------------------
// 5. Invalid operations
// --------------------------------------------------

bool test_invalid_operations(void);


// --------------------------------------------------
// 6. Stress testing
// --------------------------------------------------

#define STRESS_COUNT 100
#define STRESS_SIZE 64

bool test_stress(void);

// --------------------------------------------------
// Test entry point
// --------------------------------------------------

void memory_run_tests(void);