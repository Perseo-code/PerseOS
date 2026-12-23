#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

const char* intToString(int value);
const char* hexToString(uint32_t value);
uint32_t stringToUInt32(const char* str, bool* ok);
int32_t stringToInt(const char* str, bool* ok);
bool streq(const char* a, const char* b);
char* strcpy(char* a, const char* b);
void stradd(char* dest, const char* a, const char* b);
uint32_t strlen(const char*);
bool join(char* dest, const char* appended, size_t capacity, size_t pos);
void* memset(void* dest, int val, unsigned long count);
void* memcpy(void* dest, const void* src, size_t n);
