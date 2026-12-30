#ifndef PERSEOS_VGA_FRAMEBUFFER_H
#define PERSEOS_VGA_FRAMEBUFFER_H

#ifndef _VGA_TEXT_MODE
#include <stdint.h>
#include <multiboot_tags.h>
#include <drivers/vga/font8x8.h>
#include <paging/paging.h>
#include <math.h>

#define FRAMEBUFFER_STARTING_ADDRESS 0xA0000000

extern volatile uint8_t* framebuffer; 
extern uint32_t max_width;
extern uint32_t max_height;

typedef enum FBColors : uint32_t {
    FB_BLACK,
    FB_RED = 0xFF0000,
    FB_BLUE = 0x0000FF,
    FB_GREEN = 0x00FF00,
    FB_PURPLE = 0xFF00FF,
    FB_YELLOW = 0xFFFF00,
    FB_WHITE = 0xFFFFFF
} FBColors;

extern FBColors default_bg_color;
extern FBColors default_fg_color;

typedef enum FBScreenType {
    INDEXED_COLOR,
    DIRECT_RGB_COLOR,
    EGA_TEXT_MODE
} FBScreenType;

typedef struct RGB {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t alpha;
} RGB;

bool FBinit(struct mb2_tag_framebuffer);

void put_pixel(uint16_t x, uint16_t y, FBColors color);
void clear_bg(FBColors color);
void drawChar(char character, uint16_t x, uint16_t y, FBColors fg, FBColors bg);
void putchar(char character, FBColors fg);
void print(const char* text);
void println(const char* text);
void printColor(const char* text, FBColors fg, FBColors bg);
void eraseLast();
void clean_screen();
void drawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, FBColors color);
void drawRect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, FBColors stroke);
void fillRect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, FBColors fcolor);
void drawFilledRect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, FBColors stroke, FBColors fcolor);
void drawCircle(uint16_t cx, uint16_t cy, uint16_t radius, FBColors color);
void fillCircle(uint16_t cx, uint16_t cy, uint16_t radius, FBColors color);
void drawFillCircle(uint16_t x, uint16_t y, uint16_t radius, FBColors stroke, FBColors filled);
void drawEquilateralTriangle(uint16_t x, uint16_t y, uint16_t h, uint16_t b, FBColors stroke);
void fillEquilateralTriangle(uint16_t x, uint16_t y, uint16_t h, uint16_t b, FBColors color);
void drawFillEqTriangle(uint16_t x, uint16_t y, uint16_t h, uint16_t b, FBColors stroke, FBColors bg);
#endif
#endif