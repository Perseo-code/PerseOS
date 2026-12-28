#include <drivers/keyboard/keyboard.h>
static bool shiftPressed = false;
static EnterCallback enterCallback = NULL;

void setEnterCallback(EnterCallback callback) {
    enterCallback = callback;
}

char inputBuffer[256];
uint32_t input_length = 0;

void readKey() {
    uint8_t scancode = inb(0x60);
    switch (scancode)
    {
        // Backspace
        case 14:
            if (input_length == 0)
                return;
            eraseLast();
            inputBuffer[input_length] = ' ';
            input_length--;
            return;
        // Enter pressed
        case 28:
            putchar('\n', default_fg_color);
            inputBuffer[input_length] = '\0';

            if (enterCallback)
                enterCallback(inputBuffer);
            
            input_length = 0;

            return;
        // Left shift pressed
        case 42:
            shiftPressed = true;
            return;
        // Right Shift pressed
        case 54:
            shiftPressed = true;
            return;

        // Left Shift released
        case 170:
            shiftPressed = false;
            return;
        // Right Shift released
        case 182:
            shiftPressed = false;
            return;
    }
    
    if (scancode & 0x80) return;
    char c;
    switch (shiftPressed) {
        case true:
            c = shiftKeymap[scancode];
            break;
        default:
            c = keymap[scancode];
            break;
    }
    if (c)
        inputBuffer[input_length++] = c;
        putchar(c, default_fg_color);
}