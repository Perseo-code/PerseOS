#pragma once
#include <memory.h>
#include <string.h>

void reverse(void* array, size_t size, size_t component_size);
void* reverse_new_array(const void* array, size_t size, size_t component_size);