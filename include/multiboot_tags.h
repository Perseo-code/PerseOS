#ifndef PERSEOS_MULTIBOOT_TAGS
#define PERSEOS_MULTIBOOT_TAGS

#include <stdint.h>

extern uint32_t mb_magic;
extern uintptr_t mb_mbi;

#define MULTIBOOT2_BOOTLOADER_MAGIC 0x36D76289

// Common header at the start of every tag
struct mb2_tag {
    uint32_t type;
    uint32_t size;
};

// Example: Tag Type 1 (Boot command line)
struct mb2_tag_string {
    uint32_t type;
    uint32_t size;
    char string[];
};

#define MB2_TAG_TYPE_BASIC_MEMINFO 4
#define MB2_TAG_TYPE_MMAP          6
#define MB2_TAG_TYPE_END         0
#define MB2_TAG_TYPE_CMDLINE     1
#define MB2_TAG_TYPE_FRAMEBUFFER 8


// Memory entry types inside Tag Type 6
#define MB2_MEMORY_AVAILABLE        1
#define MB2_MEMORY_RESERVED         2
#define MB2_MEMORY_ACPI_RECLAIMABLE 3
#define MB2_MEMORY_NVS              4
#define MB2_MEMORY_BADRAM           5

// Tag Type 4: Basic memory info (in KiB, capped at 640 KiB / ~4 GiB)
struct mb2_tag_basic_meminfo {
    uint32_t type;        // 4
    uint32_t size;        // 16
    uint32_t mem_lower;   // Lower memory in KiB (starts at 0)
    uint32_t mem_upper;   // Upper memory in KiB (starts at 1 MiB)
};

// Individual entry inside Tag Type 6
struct mb2_mmap_entry {
    uint64_t addr;        // Starting physical address
    uint64_t len;         // Length of the region in bytes
    uint32_t type;        // 1 = available RAM, anything else = reserved/unusable
    uint32_t zero;        // Reserved (0)
} __attribute__((packed));

// Tag Type 6: Full memory map
struct mb2_tag_mmap {
    uint32_t type;          // 6
    uint32_t size;          // Total tag size in bytes
    uint32_t entry_size;    // Size of each entry (usually 24, always use this to iterate)
    uint32_t entry_version; // Currently 0
    struct mb2_mmap_entry entries[];
};

// Example: Tag Type 8 (Framebuffer info)
struct mb2_tag_framebuffer {
    uint32_t type;
    uint32_t size;
    uint64_t addr;
    uint32_t pitch;
    uint32_t width;
    uint32_t height;
    uint8_t  bpp;
    uint8_t  fb_type;
    uint16_t reserved;

    uint8_t red_field_position;
    uint8_t red_mask_size;
    uint8_t green_field_position;
    uint8_t green_mask_size;
    uint8_t blue_field_position;
    uint8_t blue_mask_size;
};

struct mb2_all {
    struct mb2_tag_string* string_tag;
    struct mb2_tag_framebuffer* fb_tag;
    struct mb2_tag_mmap* map_tag;
};

struct mb2_all multiboot_get_tag(uint32_t magic, uintptr_t mbi_addr);

#endif