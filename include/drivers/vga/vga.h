#pragma once
#include <stdint.h>
#include <string.h>
#define VGA_HEIGHT 25
#define VGA_WIDTH 80
#define VGA_WHITE 0x07
static volatile uint16_t* VGA = (volatile uint16_t*)0xB8000;

void putchar(const char, const uint8_t);
void print(const char* text);
void println(const char* text);
void eraseLast();
void eraseRow(int row);
void clean_screen();