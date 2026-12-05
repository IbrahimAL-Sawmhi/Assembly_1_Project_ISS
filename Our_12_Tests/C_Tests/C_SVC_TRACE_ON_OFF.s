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
        
        svc     #0x42             @ TRACE_ON
        
        movs    r0, #0            @ fd = 0 (invalid for WRITE)
        ldr     r1, =0x20000000   @ valid RAM address
        movs    r2, #4            @ count = 4
        svc     #0x23             @ WRITE -> r0 = -9
        svc     #0x12             @ PUTINT -> prints "-9"

        movs    r0, #32           @ ' '
        svc     #0x10             @ PUTCHAR


        svc     #0x43             @ TRACE_OFF

        movs    r0, #1            @ fd = 1 (stdout)
        ldr     r1, =0xDEADBEEF   @ unmapped address (ignored when count == 0)
        movs    r2, #0            @ count = 0
        svc     #0x23             @ WRITE -> r0 = 0
        svc     #0x12             @ PUTINT -> prints "0"

        movs    r0, #32           @ ' '
        svc     #0x10             @ PUTCHAR

        svc     #0x14             @ GETCHAR on empty stdin -> r0 = -1
        svc     #0x12             @ PUTINT -> prints "-1"

        movs    r0, #10           @ '\n'
        svc     #0x10             @ PUTCHAR

        svc     #0x42             @ TRACE_ON

        movs    r0, #0
        svc     #0x00             @ EXIT with status 0

        .ltorg                    @ literal pool for the ldr rX, =value constants