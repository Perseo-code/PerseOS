#include "kernel.h"
void init() {
    clean_screen();
    print("Booting up PerseOS...\n");
    idt_init();
    print("Successfully initialized IDT\n");
    pic_remap();
    print("Successfully remapped PIC\n");
    timer_init(1193);
    print("Successfully set up timer\n");
    outb(PIC1_DATA, 0xFC);
    outb(PIC2_DATA, 0xFF);
    print("Set PIC DATA output\n");
    paging_init();
    print("Paging initialized successfully\n");
    pmm_init();
    print("PMM initialized successfully\n");
    bool test = vmm_test();
    print(test ? "Virtual memory manager doesn't work." : "Virtual memory manager works");
    heap_init();
    print("Heap initialized successfully\n");
    asm volatile ("sti"); // Enable interruptions
    print("Interruptions enabled successfully.\n");
    ramfs_init(ramfs);
    clean_screen();
    //is_ramfs = true;
    //ATA* disk = (ATA*)kmalloc(sizeof(ATA));

    //disk->init();
    //persistent_filesystem.init(disk);
}

void kernel_main() {
    init();
    printColor("Welcome to PerseOS!\n", VGA_GREEN, VGA_BLACK);
    printColor("Write 'help' to see every command for now\n", VGA_BLACK, VGA_CYAN);
    shell_init();
    while (true) {}
}

/*
Hello. You've made it here.
Congratulations.
*/

/*
R.I.P
Pinky
2014 - 2026
*/