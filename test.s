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
    
    svc #0x43       @ turn off trace
    movs r0, #15
    svc #0x42       @ turn on trace
    bl fib
    svc #0x43       @ turn off trace

    svc     #0x12

    movs r0, #0
    svc #0
fib: 

    push {r4, r5, lr}

    cmp r0, #1
    bls base

    movs r4, r0
    subs r0, 1
    bl fib            @ r0 = fib n-1

    movs r5, r0         @ r2 = fib(n-1)

    movs r0, r4
    subs r0, 2
    bl fib            @ r0 = fib n-2

    adds r0, r5

    pop {r4, r5, pc}

base:
    pop {r4, r5, pc}




        .ltorg                    @ literal pool for the ldr rX, =value constants