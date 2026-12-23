#pragma once
#include <stdint.h>

struct IDTEntry { // Similar to the GDT
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  zero; // Same structure as the segments
    uint8_t  flags;
    uint16_t offset_high;
} __attribute__((packed));

struct IDTR {
    uint16_t limit; // Table size in bytes - 1
    uint32_t base; // Lineal idt direction
} __attribute__((packed));


extern struct IDTEntry idt[256];
static struct IDTR idtr;
void idt_set_gate(
    uint8_t vector,
    uint32_t handler,
    uint16_t selector,
    uint8_t flags); // Create a gate so the device can be configured as an interrupt


void idt_init(); // Start the idt
void idt_load(struct IDTR*); // Load the IDT using the function from the stub