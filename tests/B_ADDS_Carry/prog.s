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
movs r0, #0
mvns r0, r0      @ Flip every bit: r0 becomes 0xFFFFFFFF
adds r0, #1      @ r0 becomes 0, with carry

bcc fail         @ If C is 0, the simulator got carry wrong
bne fail         @ If Z is 0, the simulator got the zero flag wrong

movs r0, #0      @ Pass: exit status 0
svc #0x00

fail:
movs r0, #1      @ Fail: exit status 1
svc #0x00


@ 7 cycles 