#include <array.h>

void reverse(void* array, size_t size, size_t component_size) {
    if (array == NULL) return;
    if (component_size == 0) return;
    uint8_t* byte_array = (uint8_t*)array;
    uint8_t* temp = kmalloc(component_size);
    if (!temp) return;
    for (size_t i = 0; i < size / 2; i++) {
        
        memcpy(temp, &byte_array[i * component_size], component_size);
        memcpy(&byte_array[i * component_size], &byte_array[(size - 1 - i) * component_size], component_size);
        memcpy(&byte_array[(size - 1 - i) * component_size], temp, component_size);
        
    }
    kfree(temp);
}

void* reverse_new_array(const void* array, size_t size, size_t component_size) {
    if (array == NULL) return NULL;

    void* new_array = kmalloc(size * component_size);
    memcpy(new_array, array, size * component_size);
    reverse(new_array, size, component_size);
    return new_array;
}