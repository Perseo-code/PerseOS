BITS 32

section .bss
global stack_top
global mb_magic
global mb_mbi
stack_bottom: resb 16384
stack_top:
mb_magic: resd 1
mb_mbi: resd 1

section .text
%include "gdt.inc"
global _start
extern gdt_descriptor
extern start32
_start:
   cli
   mov esp, stack_top
   lgdt [gdt_descriptor]
   mov [mb_magic], eax
   mov [mb_mbi], ebx
   ; Reload data segments
   mov dx, DATA_SELECTOR
   mov ds, dx
   mov es, dx
   mov fs, dx
   mov gs, dx
   mov ss, dx

   ; Finally, we boot the kernel
   jmp CODE_SELECTOR:start32