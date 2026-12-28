#pragma once
#include <stdint.h>
#include <string.h>

#ifdef _VGA_TEXT_MODE

#define VGA_HEIGHT 25
#define VGA_WIDTH 80



static volatile uint16_t* VGA = (volatile uint16_t*)0xB8000;

void putchar(const char, const uint8_t);
void print(const char* text);
void printColor(const char* text, VGAColors color, VGAColors background);
void println(const char* text);
void eraseLast();
void eraseRow(int row);
void clean_screen();
#else
#include <drivers/vga/framebuffer.h>
#endif