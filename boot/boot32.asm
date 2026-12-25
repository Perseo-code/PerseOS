BITS 32
section .text
global start32
extern kernel_main
start32:
   push ebx
   push eax
   call kernel_main

.loop:
   hlt
   jmp .loop