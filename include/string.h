#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

const char* intToString(int value);
const char* hexToString(uint32_t value);
uint32_t stringToUInt32(const char* str, bool* ok);
int32_t stringToInt(const char* str, bool* ok);
bool streq(const char* a, const char* b);
char* strcpy(char* a, const char* b);
void stradd(char* dest, const char* a, const char* b);
uint32_t strlen(const char*);
void join(char* dest, const char* appended, size_t pos);
void* memset(void* dest, int val, unsigned long count);
void* memcpy(void* dest, const void* src, size_t n);

#ifdef __cplusplus
}
#endif