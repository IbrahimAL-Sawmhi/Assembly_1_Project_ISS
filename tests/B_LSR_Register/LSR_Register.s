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
movs r2, #1
lsls r2, r2, #31       @ r2 = 0x80000000

@ Shift by 0: the result stays the same and carry is preserved.
    movs r1, #0
    mov  r0, r2
    lsls r3, r2, #1        @ Set C to 1 by shifting out the top bit.
    lsrs r0, r1
    bcc fail              @ C should still be 1.
    cmp  r0, r2
    bne  fail

    @ Shift by 31: the top bit moves down to bit 0.
    movs r1, #31
    mov  r0, r2
    lsrs r0, r1
    cmp  r0, #1
    bne  fail

    @ Shift by 32: the top bit is the last bit shifted out.
    movs r1, #32
    mov  r0, r2
    lsrs r0, r1
    bcc  fail              @ C should be 1.
    cmp  r0, #0
    bne  fail

    @ Shift by 33: the result and carry should both be zero.
    movs r1, #33
    mov  r0, r2
    lsls r3, r2, #1        @ Start with C = 1 to check that LSRS clears it.
    lsrs r0, r1
    bcs  fail              @ Fail if C is still 1.
    cmp  r0, #0
    bne  fail

    @ Shift by 255: the result and carry should both be zero.
    movs r1,255
    mov  r0, r2
    lsls r3, r2, #1        @ Start with C = 1 again.
    lsrs r0, r1
    bcs  fail
    cmp  r0, #0
    bne  fail

    movs r0, #0            @ Pass
    svc #0x00

fail:
    movs r0, #1
    svc #0x00


@ 36 cycles