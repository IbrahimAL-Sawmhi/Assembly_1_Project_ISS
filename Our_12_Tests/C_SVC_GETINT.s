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

@ Stdin: -x\n

@ Expected stdout: 0-x\n

@ Expected exit code: 0

_start:
        svc     #0x15             @ GETINT on "-x\n" -> r0 = 0, '-' pushed back
        svc     #0x12             @ PUTINT(r0) -> prints "0"

        svc     #0x14             @ GETCHAR -> reads '-' (45)
        svc     #0x10             @ PUTCHAR -> prints "-"

        svc     #0x14             @ GETCHAR -> reads 'x' (120)
        svc     #0x10             @ PUTCHAR -> prints "x"

        movs    r0, #10           @ '\n'
        svc     #0x10             @ PUTCHAR

        movs    r0, #0
        svc     #0x00             @ EXIT with status 0

        .ltorg                    @ literal pool for the ldr rX, =value constants