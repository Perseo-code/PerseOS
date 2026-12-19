#include <io/io.h>
#include <drivers/keyboard/keyboard.h>
#include <drivers/vga/vga.h>
#include <timer/timer.h>

const uint8_t PIC1 = 0x20;
const uint8_t PIC2 = 0xA0;

const uint8_t PIC1_COMMAND = PIC1;
const uint8_t PIC1_DATA    = PIC1 + 1;

const uint8_t PIC2_COMMAND = PIC2;
const uint8_t PIC2_DATA    = PIC2 + 1;

const char keymap[128] = {
    0,
    27,                     // Esc
    '1','2','3','4','5','6','7','8','9','0',
    '\'',0,
    '\b',
    '\t',
    'q','w','e','r','t','y','u','i','o','p',
    '`','+',
    '\n',
    0,                      // Ctrl
    'a','s','d','f','g','h','j','k','l',
    0,0,0,
    0,                      // Left Shift
    0,
    'z','x','c','v','b','n','m',
    ',', '.', '-',
    0,                      // Right Shift
    '*',
    0,                      // Alt
    ' ',
    0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0
};

const char shiftKeymap[128] = {
    0,
    27,
    '!','"',0,'$','%','&','/','(',')','=',
    '?',0,
    '\b',
    '\t',
    'Q','W','E','R','T','Y','U','I','O','P',
    '^','*',
    '\n',
    0,
    'A','S','D','F','G','H','J','K','L',
    0,0,0,
    0,
    0,
    'Z','X','C','V','B','N','M',
    ';',':','_',
    0,
    '*',
    0,
    ' ',
    0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0
};

void pic_remap()
{
    uint8_t masterMask = inb(PIC1_DATA);
    uint8_t slaveMask  = inb(PIC2_DATA);

    outb(PIC1_COMMAND, 0x11);
    io_wait();

    outb(PIC2_COMMAND, 0x11);
    io_wait();

    outb(PIC1_DATA, 0x20);
    io_wait();

    outb(PIC2_DATA, 0x28);
    io_wait();

    outb(PIC1_DATA, 0x04);
    io_wait();

    outb(PIC2_DATA, 0x02);
    io_wait();

    outb(PIC1_DATA, 0x01);
    io_wait();

    outb(PIC2_DATA, 0x01);
    io_wait();

    outb(PIC1_DATA, masterMask);
    outb(PIC2_DATA, slaveMask);
}

void pic_sendEOI(uint8_t irq)
{
    if (irq >= 8)
        outb(PIC2_COMMAND, 0x20);

    outb(PIC1_COMMAND, 0x20);
}

volatile uint32_t irq0Count = 0;

void irq_handler(struct Registers* regs) {
    uint32_t irq = regs->int_no - 32;

    switch (irq)
    {
        case 0:
            millis();
            irq0Count++;
            break;

        case 1:
            readKey();
            break;
    }

    pic_sendEOI(irq);
}