CC			:= clang
LD          := ld.lld
ASM         := nasm

CFLAGS := --target=i686-unknown-elf -ffreestanding -O2 -g -Wall -Wextra -fno-builtin -fno-stack-protector -Iinclude -Ishell -march=i386 -mno-sse -mno-sse2 -mno-mmx
LDFLAGS     := -T linker/linker.ld -Map=build/kernel.map
ASMFLAGS    := -Iboot/ -f elf32

BUILD_DIR   := build
ISO_DIR     := iso
DIST_DIR	:= dist
KERNEL_ELF  := $(BUILD_DIR)/kernel.elf
ISO_IMAGE   := $(DIST_DIR)/PerseOS.iso


C_SOURCES   := $(shell find kernel src shell test -name "*.c")
ASM_SOURCES := $(shell find boot src -name "*.asm")

OBJECTS := \
  $(C_SOURCES:%.c=$(BUILD_DIR)/%.o) \
  $(ASM_SOURCES:%.asm=$(BUILD_DIR)/%.o)


all: $(ISO_IMAGE)

$(BUILD_DIR)/%.o : %.c
	@mkdir -p $(dir $@)
	$(CC) -x c $(CFLAGS) -c $< -o $@


$(BUILD_DIR)/%.o: %.asm
	@mkdir -p $(dir $@)
	$(ASM) $(ASMFLAGS) $< -o $@

BOOT_OBJ := $(BUILD_DIR)/boot/multiboot.o

$(KERNEL_ELF): $(OBJECTS)
	$(LD) $(LDFLAGS) $(BOOT_OBJ) $(filter-out $(BOOT_OBJ), $(OBJECTS)) -o $@


$(ISO_IMAGE): $(KERNEL_ELF)
	mkdir -p $(DIST_DIR)
	mkdir -p $(ISO_DIR)/boot
	cp $(KERNEL_ELF) $(ISO_DIR)/boot/
	grub-mkrescue -o $@ $(ISO_DIR)


run: $(ISO_IMAGE)
	qemu-system-x86_64 -cdrom $(ISO_IMAGE) -hda disk.img -d int -no-reboot -no-shutdown


clean:
	rm -rf $(BUILD_DIR) $(ISO_DIR)/kernel.elf
	rm -rf $(ISO_IMAGE)
	rm -rf disk.img
	qemu-img create -f raw disk.img 128M

.PHONY: all run clean
