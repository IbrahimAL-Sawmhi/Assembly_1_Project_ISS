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

@ Stdin: (empty)

@ Expected stdout: -2147483648 0x80000000\n

@ Expected exit code: 42

_start:
        movs    r0, #1
        lsls    r0, r0, #31       @ r0 = 0x80000000 (INT32_MIN)
        svc     #0x12             @ PUTINT -> prints "-2147483648"

        movs    r0, #32           @ ' '
        svc     #0x10             @ PUTCHAR

        movs    r0, #1
        lsls    r0, r0, #31       @ r0 = 0x80000000
        svc     #0x13             @ PUTHEX -> prints "0x80000000"

        movs    r0, #10           @ '\n'
        svc     #0x10             @ PUTCHAR

        ldr     r0, =0x12A        @ 298 -> masked to 0x2A (42)
        svc     #0x00             @ EXIT with status 42

        .ltorg                    @ literal pool for the ldr rX, =value constants