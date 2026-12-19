#pragma once
#include <stdint.h>
#include <drivers/vga/vga.h>

void timer_init(uint16_t frequency);

void millis();
uint32_t seconds(); 
uint32_t localSeconds();
uint32_t getTimer();
uint32_t getGlobalTimer();
void resetTimer();