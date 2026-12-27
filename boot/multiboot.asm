section .multiboot
align 8 ; We have to align the multiboot section exactly 8 bytes

; Create every constant
%define MAGIC 0xE85250D6
%define HEADER_LENGTH (header_end - header_start)
%define ARCH 0
%define CHECKSUM (-(MAGIC + ARCH + HEADER_LENGTH) & 0xFFFFFFFF)


; Write them inside the sector
header_start:
    dd MAGIC
    dd ARCH
    dd HEADER_LENGTH
    dd CHECKSUM
    align 8
    info_tag_start:
        dw 1 ; type: info request
        dw 0 ; flags = 0
        dd info_tag_end - info_tag_start ; size
        dd 1 ; request boot command line
        dd 2 ; request bootloader name
        dd 6 ; request memory map
    info_tag_end:
    %if 0
    align 8
    fb_tag_start:
        dw 5                                    ; type: framebuffer
        dw 1                                    ; flags: 1 = optional (won't fail if unavailable)
        dd fb_tag_end - fb_tag_start            ; size (20 bytes)
        dd 1024                                 ; width
        dd 768                                  ; height
        dd 32                                   ; depth (bpp)
    fb_tag_end:
    %endif
    align 8
    dw 0
    dw 0
    dd 8
header_end: