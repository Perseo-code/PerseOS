#pragma once
#include <stdint.h>
#include <string.h>
#define VGA_HEIGHT 25
#define VGA_WIDTH 80

typedef enum VGAColors : uint8_t {
    VGA_BLACK,
    VGA_BLUE,
    VGA_GREEN,
    VGA_CYAN,
    VGA_RED,
    VGA_MAGENTA,
    VGA_BROWN,
    VGA_GREY,
    VGA_DARK_GREY,
    VGA_LIGHT_BLUE,
    VGA_LIGHT_GREEN,
    VGA_LIGHT_CYAN,
    VGA_LIGHT_RED,
    VGA_LIGHT_MAGENTA,
    VGA_YELLOW,
    VGA_WHITE
} VGAColors;

static volatile uint16_t* VGA = (volatile uint16_t*)0xB8000;

void putchar(const char, const uint8_t);
void print(const char* text);
void printColor(const char* text, VGAColors color, VGAColors background);
void println(const char* text);
void eraseLast();
void eraseRow(int row);
void clean_screen();