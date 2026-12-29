#include "kernel.h"
void init() {
    idt_init();
    pic_remap();
    timer_init(1193);
    outb(PIC1_DATA, 0xFC);
    outb(PIC2_DATA, 0xFF);
    struct mb2_all mb_tags = multiboot_get_tag(mb_magic, mb_mbi);
    //if (mb_tags.map_tag == NULL) {
    //    panic("MAP TAG IS NULL. PANIC");
    //}
    pmm_init(mb_tags.map_tag);
    paging_init();
    bool test = vmm_test();
    heap_init();
    asm volatile ("sti"); //Enable interruptions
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
    drawLine(max_width / 2, max_height / 2, max_width - 1, max_height - 1, FB_BLACK);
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