#ifndef _VGA_TEXT_MODE

#include <drivers/vga/framebuffer.h>
#include <memory.h>
#include <string.h>
#include <math.h>s
#define GAP_PIXELS 9
#define OFFSET(x, y) ((y) * pitch + (x) * (bpp / 8))
//#define POS(x, y) OFFSET(x, y) / 4
uint32_t max_width = 0;
uint32_t max_height = 0;
FBColors default_bg_color = FB_WHITE;
FBColors default_fg_color = FB_BLACK;
FBScreenType fb_type = DIRECT_RGB_COLOR;
uint8_t red_pos = 0;
uint8_t blue_pos = 0;
uint8_t green_pos = 0;
uint32_t pitch;
volatile uint8_t* framebuffer = 0;
uint64_t framebuffer_size = 0;
uint8_t bpp;

uint16_t current_x = 0;
uint16_t current_y = 0;

bool FBinit(const struct mb2_tag_framebuffer fb_tag) {
    if (fb_tag.fb_type != 1) return false;
    max_width = fb_tag.width;
    max_height = fb_tag.height;
    framebuffer_size = (uint64_t)fb_tag.pitch * (uint64_t)fb_tag.height;
    uint64_t aligned_addr = fb_tag.addr & ~(PAGE_SIZE - 1);
    uint64_t offset = fb_tag.addr - aligned_addr;
    uint64_t mapping_size = framebuffer_size + offset;
    uint32_t needed_pages = (mapping_size + PAGE_SIZE - 1) / PAGE_SIZE;
    uint32_t* addresses = kmalloc(sizeof(uint32_t) * needed_pages);
    if (addresses == NULL) return false;
    uint32_t addresses_size = 0;
    bool works;
    for (uint32_t i = 0; i < needed_pages; i++) {
        works = vmm_map_page(aligned_addr + (i * PAGE_SIZE), FRAMEBUFFER_STARTING_ADDRESS + (i * PAGE_SIZE), 3);
        if (!works) {
            for (uint32_t i = 0; i < addresses_size; i++) {
                vmm_unmap_page(addresses[i]);
            }
            kfree(addresses);
            return false;
        }
        addresses[addresses_size] = FRAMEBUFFER_STARTING_ADDRESS + (i * PAGE_SIZE);
        addresses_size++;
    }
    kfree(addresses);
    fb_type = fb_tag.fb_type;
    framebuffer = (volatile uint8_t*)(uintptr_t)FRAMEBUFFER_STARTING_ADDRESS + offset;
    red_pos = fb_tag.red_field_position;
    blue_pos = fb_tag.blue_field_position;
    green_pos = fb_tag.green_field_position;
    pitch = fb_tag.pitch;
    bpp = fb_tag.bpp;
    return true;
}


void put_pixel(uint16_t x, uint16_t y, FBColors color) {
    uint8_t red = (color >> red_pos) & 0xFF;
    uint8_t blue = (color >> blue_pos) & 0xFF;
    uint8_t green = (color >> green_pos) & 0xFF;
    uint32_t pixel = (red << red_pos) | (green << green_pos) | (blue << blue_pos);
    *(volatile uint32_t*)(framebuffer + OFFSET(x, y)) = pixel;
}

void fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, FBColors color) {
    for (uint16_t i = y1; i < y2; i++) {
        if (i >= max_height) continue;
        for (uint16_t j = x1; j < x2; j++) {
            if (j >= max_width) continue;
            put_pixel(j, i, color);
        }
    }
}

void clear_bg(FBColors color) {
    fill(0, 0, (max_width - 1), (max_height - 1), color);
}

void drawChar(char c, uint16_t x, uint16_t y,
              FBColors fg, FBColors bg)
{
    if ((uint8_t)c >= 128)
        c = '?';

    const uint8_t* glyph = font8x8[(uint8_t)c];

    for (uint16_t row = 0; row < 8; row++)
    {
        for (uint16_t col = 0; col < 8; col++)
        {
            bool pixel = glyph[row] & (1 << col);

            put_pixel(
                x + col,
                y + row,
                pixel ? fg : bg
            );
        }
    }
}

void putchar(char character, FBColors fg) {
    if (current_x >= max_width - 1 || character == '\n') {
        current_y += GAP_PIXELS;
        current_x = 0;
        return;
    }
    drawChar(character, current_x, current_y, fg, default_bg_color);
    current_x += GAP_PIXELS;
}

void putcharColor(char character, FBColors fg, FBColors bg) {
    if (current_x >= max_width - 1 || character == '\n') {
        current_y += GAP_PIXELS;
        current_x = 0;
        return;
    }
    drawChar(character, current_x, current_y, fg, bg);
    current_x += GAP_PIXELS;
}

void printColor(const char* text, FBColors fg, FBColors bg) {
    size_t len = strlen(text);
    for (int i = 0; i < len; i++) {
        putcharColor(text[i], fg, bg);
    }
}

void print(const char* text) {
    size_t len = strlen(text);
    for (int i = 0; i < len; i++) {
        putchar(text[i], default_fg_color);
    }
}

void println(const char* text) {
    print(text);
    print("\n");
}

void clean_screen() {
    clear_bg(default_bg_color);
    current_x = 0;
    current_y = 0;
}

void eraseLast() {
    uint32_t pixel_x = current_x;
    uint32_t pixel_y = current_y;
    if (current_x > 0) {
        pixel_x -= GAP_PIXELS;
    }
    if (current_x == 0 && current_y > 0) {
        pixel_y -= GAP_PIXELS;
        uint32_t cols = (max_width + 1) / 9;
        pixel_x = (cols - 1) * GAP_PIXELS;
    }
    for (uint32_t row = 0; row < 8; row++) {
        for (uint32_t col = 0; col < 8; col++) {
            put_pixel(pixel_x + col, pixel_y + row, default_bg_color);
        }
    }

    current_x = pixel_x;
    current_y = pixel_y;
}

void drawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, FBColors color) {
    int16_t x = x1;
    int16_t y = y1;
    int16_t dx = abs(x1 - x2);
    int16_t dy = -abs(y1 - y2);
    int8_t sx = x1 < x2 ? 1 : -1;
    int8_t sy = y1 < y2 ? 1 : -1;
    int16_t error = dx + dy;
    int16_t e2 = 0;
    
    while (x != x2 || y != y2) {
        if (!((x >= max_width || y >= max_height) || (x < 0 || y < 0))) {
            put_pixel(x, y, color);
        }
        
        if (x == x2 && y == y2) {
            return;
        }

        e2 = error * 2;
        if (e2 >= dy) {
            error += dy;
            x += sx;
        }
        if (e2 <= dx) {
            error += dx;
            y += sy;
        }
    }
}

void drawRect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, FBColors stroke) {
    drawLine(x1, y1, x2, y1, stroke);
    drawLine(x2, y1, x2, y2, stroke);
    drawLine(x1, y1, x1, y2, stroke);
    drawLine(x1, y2, x2, y2, stroke);
}

void fillRect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, FBColors fcolor) {
    if (x2 >= max_width || y2 >= max_height) {
        return;
    }
    fill(x1 + 1, y1 + 1, x2 - 1, y2 - 1, fcolor);
}

void drawFilledRect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, FBColors stroke, FBColors fcolor) {
    drawRect(x1, y1, x2, y2, stroke);
    fillRect(x1, y1, x2, y2, fcolor);
}

static void drawCirclePixel(int16_t x, int16_t y, FBColors color) {
    if (x >= 0 && x < max_width && y >= 0 && y < max_height) {
        put_pixel((uint16_t)x, (uint16_t)y, color);
    }
}

void drawCircle(uint16_t cx, uint16_t cy, uint16_t radius, FBColors color) {
    if (radius < 0) return;

    int16_t x = 0;
    int16_t y = radius;
    int16_t decision = 1 - radius;

    while (x <= y) {
        // Draw the 8 symmetrical points.
        drawCirclePixel(cx + x, cy + y, color);
        drawCirclePixel(cx - x, cy + y, color);
        drawCirclePixel(cx + x, cy - y, color);
        drawCirclePixel(cx - x, cy - y, color);

        drawCirclePixel(cx + y, cy + x, color);
        drawCirclePixel(cx - y, cy + x, color);
        drawCirclePixel(cx + y, cy - x, color);
        drawCirclePixel(cx - y, cy - x, color);

        if (decision < 0) {
            decision += 2 * x + 3;
        } else {
            decision += 2 * (x - y) + 5;
            y--;
        }

        x++;
    }
}

void drawHorizontalSpan(int32_t x1, int32_t x2, int32_t y, FBColors color) {
    if (y < 0 || y >= max_height) return;

    if (x1 > x2) {
        int32_t temp = x1;
        x1 = x2;
        x2 = temp;
    }

    if (x1 < 0) x1 = 0;
    if (x2 >= max_width) x2 = max_width - 1;

    for (int32_t x = x1; x <= x2; x++) {
        put_pixel(x, y, color);
    }
}

void fillCircle(uint16_t cx, uint16_t cy, uint16_t radius, FBColors color) {
    int32_t center_x = cx;
    int32_t center_y = cy;

    int32_t x = 0;
    int32_t y = radius;
    int32_t decision = 1 - radius;

    while (x <= y) {
        drawHorizontalSpan(center_x - x, center_x + x, center_y + y, color);
        drawHorizontalSpan(center_x - x, center_x + x, center_y - y, color);

        if (x != y) {
            drawHorizontalSpan(center_x - y, center_x + y, center_y + x, color);
            drawHorizontalSpan(center_x - y, center_x + y, center_y - x, color);
        }

        if (decision < 0) {
            decision += 2 * x + 3;
        } else {
            decision += 2 * (x - y) + 5;
            y--;
        }

        x++;
    }
}

void drawFillCircle(uint16_t x, uint16_t y, uint16_t radius, FBColors stroke, FBColors filled) {
    drawCircle(x, y, radius, stroke);
    fillCircle(x, y, radius - 1, filled);
}

void drawEquilateralTriangle(uint16_t x, uint16_t y, uint16_t h, uint16_t b, FBColors stroke) {
    uint16_t base_start = x - (b / 2);
    uint16_t height_in_screen = y + h;
    drawLine(base_start, height_in_screen, x, y, stroke);
    uint16_t base_end = x + (b / 2);
    drawLine(base_start, height_in_screen, base_end, height_in_screen, stroke);
    drawLine(base_end, height_in_screen, x, y, stroke);
}

void fillEquilateralTriangle(uint16_t x, uint16_t y, uint16_t h, uint16_t b, FBColors color) {
    int32_t base_y = (int32_t)y + h;

    if (h == 0 || b == 0) return;

    for (int32_t current_y = y; current_y <= base_y; current_y++) {
        int32_t progress = current_y - y;

        int32_t left = (int32_t)x - ((int32_t)b * progress) / (2 * h);
        int32_t right = (int32_t)x + ((int32_t)b * progress) / (2 * h);

        drawHorizontalSpan(left, right, current_y, color);
    }
}


void drawFillEqTriangle(uint16_t x, uint16_t y, uint16_t h, uint16_t b, FBColors stroke, FBColors bg) {
    fillEquilateralTriangle(x, y, h, b, bg);
    drawEquilateralTriangle(x, y, h, b, stroke);
}
#endif