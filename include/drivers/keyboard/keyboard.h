#pragma once
#include <drivers/vga/vga.h>
#include <io/io.h>
#include <stdbool.h>
#include <stddef.h>
typedef void (*EnterCallback)(const char*);
void setEnterCallback(EnterCallback callback);

extern char inputBuffer[256];
extern uint32_t input_length;

extern const char keymap[128];
extern const char shiftKeymap[128];

void readKey();