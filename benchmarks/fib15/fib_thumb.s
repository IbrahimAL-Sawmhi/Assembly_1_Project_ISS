.syntax unified
.cpu cortex-m0
.thumb
.text
.thumb_func
.global fib

fib: 

    push {r4, r5, lr}

    cmp r0, #1
    bls base

    movs r4, r0
    subs r0, #1
    bl fib            @ r0 = fib n-1

    movs r5, r0         @ r2 = fib(n-1)

    movs r0, r4
    subs r0, #2
    bl fib            @ r0 = fib n-2

    adds r0, r5

    pop {r4, r5, pc}

base:
    pop {r4, r5, pc}
