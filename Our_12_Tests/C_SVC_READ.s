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

@ Expected stdout: 300 ABC\n
@ Expected exit code: 0
@ AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBCCCCCCCCCCCCC
_start:
        movs    r0, #0            @ fd = 0 
        ldr     r1, =0x20000000   @ dst = RAM_BASE
        ldr     r2, =300          @ count = 300 (> 256-byte buffer)
        svc     #0x22             @ READ -> r0 = 300

        svc     #0x12             @ PUTINT(r0) -> prints "300"

        movs    r0, #32           @ ' '
        svc     #0x10             @ PUTCHAR

        ldr     r4, =0x20000000
        ldrb    r0, [r4, #0]      @ byte[0] (start of chunk 1)
        svc     #0x10             @ PUTCHAR -> 'A'

        ldr     r4, =0x20000100
        ldrb    r0, [r4, #0]      @ byte[256] (start of chunk 2)
        svc     #0x10             @ PUTCHAR -> 'B'

        ldrb    r0, [r4, #31]     @ byte[287] (inside chunk 2)
        svc     #0x10             @ PUTCHAR -> 'C'

        movs    r0, #10           @ '\n'
        svc     #0x10             @ PUTCHAR

        movs    r0, #0
        svc     #0x00             @ EXIT with status 0

        .ltorg                    @ literal pool for the ldr rX, =value constants