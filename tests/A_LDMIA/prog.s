@ main(void) is not used: this image enters at _start.
@ CSCE 2303 test: LDMIA with base register in the register list.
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
        ldr     r0, =0x20000100   @ LDMIA needs a base pointer register Rn holding the starting RAM address (0x20000000-0x2003FFFF)
        ldr     r1, =0x11111111   @ first word to store (RAM starts empty, so we store known values first)
        ldr     r2, =0x22222222   @ second word to store
        str     r1, [r0, #0]      @ writes r1 to r0 + 0
        str     r2, [r0, #4]      @ writes r2 to r0 + 4

        movs    r1, #0            @ clear r1 before loading so we prove ldmia overwrites it
        .short  0xc803            @ raw encoding for ldmia r0!, {r0, r1}: loads [r0+0] into r0 and [r0+4] into r1
                                  @ emits 0xC803 directly to bypass assembler check and verify r0 writeback is suppressed

        adds    r0, r0, r1        @ gives 0x33333333 (if writeback is not suppressed, r0 becomes 0x20000108 and result fails)
        svc     #0x13             @ PUTHEX -> prints 0x33333333
        movs    r0, #10           @ '\n'
        svc     #0x10             @ PUTCHAR
        movs    r0, #0            @ exit status 0
        svc     #0x00             @ EXIT

        .ltorg                    @ literal pool for the ldr rX, =value constants