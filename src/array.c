#include <array.h>

void reverse(void* array, size_t size) {
    if (array == NULL) return;

    uint8_t* byte_array = (uint8_t*)array;
    for (size_t i = 0; i < size; i++) {
        uint8_t temp = byte_array[i];
        byte_array[i] = byte_array[size - 1 - i];
        byte_array[size - 1 - i] = temp;
    }
}

void* reverse_new_array(const void* array, size_t size) {
    if (array == NULL) return NULL;

    void* new_array = kmalloc(size);
    memcpy(new_array, array, size);
    reverse(new_array, size);
    return new_array;
}