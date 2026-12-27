BITS 32
section .text
global start32
extern kernel_main
start32:
   and esp, -16      ; align to 16 bytes
   call kernel_main

.loop:
   hlt
   jmp .loop