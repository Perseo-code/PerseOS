#include <debugger/debugger.h>
#include <drivers/vga/vga.h>
#include <timer/timer.h>

void debug_checkpoint(const char* msg) {
    print(msg);
    asm volatile ("cli; hlt");
}

void debug_timed_checkpoint(const char* msg) {
    print(msg);
    asm volatile ("sti");
    resetTimer();
    while (getTimer() < CHECKPOINT_TIME);
}