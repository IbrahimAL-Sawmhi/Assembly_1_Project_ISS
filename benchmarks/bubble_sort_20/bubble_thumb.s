.syntax unified
.cpu cortex-m0
.thumb

.text
.thumb_func
.global bubble_sort

@ r0 = array address
@ r1 = number of elements

bubble_sort:
    push    {r4,r5,r6,lr}
    subs    r1,r1,#1
    ble     done

outer_loop:
    movs    r2,#0
    lsls    r3,r1,#2

inner_loop:
    adds    r4,r2,#4
    ldr     r5,[r0,r2]
    ldr     r6,[r0,r4]
    cmp     r5,r6
    ble     no_swap

    str     r6,[r0,r2]
    str     r5,[r0,r4]

no_swap:
    adds    r2,r2,#4
    cmp     r2,r3
    blt     inner_loop

    subs    r1,r1,#1
    bgt     outer_loop

done:
    pop     {r4,r5,r6,pc}