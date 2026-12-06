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
adr  r1, return_42     @ Put the function's address in r1.
adds r1, #1           @ Set bit 0 to indicate Thumb state.
blx  r1               @ Call through r1 and save the return address in LR.

cmp  r0, #42          @ BX LR should return to this instruction.
bne  fail

movs r0, #0           @ Pass
svc #0x00

fail:
    movs r0, #1
svc #0x00

.balign 4             @ Align the target for ADR.
return_42:
movs r0, #42
bx   lr                @ Return to the instruction after BLX.

@ 14 cycles