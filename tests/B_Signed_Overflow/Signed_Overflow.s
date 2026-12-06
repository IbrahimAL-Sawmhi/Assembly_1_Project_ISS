@ main(void) is not used: this image enters at _start.
@ CSCE 2303 assembly template. Keep the vector table; write your program after _start.
        .syntax unified
        .cpu    cortex-m0
        .thumb

        .section .vectors, "a"
        .word   0x20040000        @ initial sp: top of RAM
        .word   _start            @ reset vector

        .text
        .thumb_func
        .global _start
_start:
@ Build 0x80000000 by moving a 1 into bit 31.
movs r0, #1
lsls r0, r0, #31

@ 0x80000000 - 1 wraps to 0x7FFFFFFF. V should be 1.
subs r0, #1
bvc fail              @ Branch to fail if V is clear.

@ 0x7FFFFFFF + 1 wraps to 0x80000000. V should be 1.
adds r0, #1
bvc fail

movs r0, #0           @ Pass
svc #0x00

fail:
movs r0, #1
svc #0x00


@ 8 cycles 
