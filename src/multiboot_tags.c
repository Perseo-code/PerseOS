/*#include <multiboot_tags.h>
#include <stddef.h>
struct mb2_all multiboot_get_tag(uint32_t magic, uintptr_t mbi_addr) {
    struct mb2_all result = {
        .string_tag = NULL,
        .fb_tag     = NULL,
        .map_tag    = NULL
    };

    if (mbi_addr == 0) {
        return result;
    }

    // Skip the 8-byte MBI header (total_size + reserved)
    struct mb2_tag *tag = (struct mb2_tag *)(mbi_addr + 8);

    while (tag->type != MB2_TAG_TYPE_END) {
        switch (tag->type) {
            case MB2_TAG_TYPE_CMDLINE:
                result.string_tag = (struct mb2_tag_string *)tag;
                break;

            case MB2_TAG_TYPE_FRAMEBUFFER:
                result.fb_tag = (struct mb2_tag_framebuffer *)tag;
                break;

            case MB2_TAG_TYPE_MMAP:
                result.map_tag = (struct mb2_tag_mmap *)tag;
                break;
        }

        // Advance to next 8-byte aligned tag
        tag = (struct mb2_tag *)((uintptr_t)tag + ((tag->size + 7) & ~7));
    }

    return result;
}*/