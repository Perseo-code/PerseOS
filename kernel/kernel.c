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
    struct mb2_all mb_tags = multiboot_get_tag(mb_magic, mb_mbi);
    print("Got multiboot info\n");
    if (mb_tags.map_tag == NULL) {
        panic("MAP TAG IS NULL. PANIC");
    }
    pmm_init(mb_tags.map_tag);
    print("PMM initialized successfully\n");
    paging_init();
    print("Paging initialized successfully\n");
    bool test = vmm_test();
    print(test ? "Virtual memory manager doesn't work." : "Virtual memory manager works");
    heap_init();
    print("Heap initialized successfully\n");
    asm volatile ("sti"); //Enable interruptions
    print("Interruptions enabled successfully.\n");
    FBinit(*(mb_tags.fb_tag));
    clear_bg(default_bg_color);
    print("Hello, World!\n");
    print("Hello, Friend!");
    ramfs = kmalloc(sizeof(struct RamFS));
    ramfs_init(ramfs);
    struct ATA* disk = kmalloc(sizeof(struct ATA));
    pfs = kmalloc(sizeof(struct PFS));
    ata_init(disk);
    pfs_init(disk, pfs);
    clean_screen();
}

void kernel_main() {
    init();
    print("Welcome to PerseOS!\n");
    print("Write 'help' to see every command for now\n");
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