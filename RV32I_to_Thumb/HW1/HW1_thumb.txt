@ main(void) is not used: this image enters at _start.
@ CSCE 2303 assembly template. Keep the vector table; write your program after _start.
        .syntax unified
        .cpu    cortex-m0
        .thumb

        .section .vectors, "a"
        .word   0x20040000        @ initial sp: top of RAM
        .word   _start            @ reset vector


        .data

        .align 2
        user_arr: .space 2048

        firstInput: .asciz "\nEnter number of elements: 0 to 512 "
        secondInput: .asciz "\nEnter element: "
        overflow_msg: .asciz "\nNumber of elements out of range."

        .text
        .thumb_func
        .global _start



_start:


    ldr r0, =firstInput
    svc #0x11
    
    svc #0x15

    movs r1, r0     @ r1 has N

    cmp r1, #0
    blt _exit

    ldr r2, =512
    cmp r1, r2 
    bgt _exit

    movs r2, #0     @ i = 0
    bl _read_arr

    bl _sum_even

    svc #0x12

    movs r0, #0         @ this sets the exit status
    svc #0x00



_sum_even:

    ldr r2, =user_arr
    movs r4, #0

_sum_even_loop:


    cmp r1, #0
    beq _end_sum_even

    ldr r3, [r2]


    @ now r3 has user_arr[i]

    movs r5, #1
    ands r5, r3
    
    cmp r5, #1
    beq _skip      @ check if r5 = 1, meaning the number is odd


    adds r4, r4, r3         @ sum += even element
    
    adds r2, r2, #4
    subs r1, r1, #1
    b _sum_even_loop

_skip:

    adds r2, r2, #4
    subs r1, r1, #1
    b _sum_even_loop

_end_sum_even:

    movs r0, r4
    bx lr

    

_read_arr:


    cmp r2, r1
    bge _end_read

    ldr r0, =secondInput
    svc #0x11

    svc #0x15

    movs r4, r0     @ reserve user input

    ldr r0, =user_arr

    lsls r3, r2, #2
    adds r3, r0, r3
    str r4, [r3]


    adds r2, r2, #1
    b _read_arr

_exit:
    ldr r0, =overflow_msg
    svc #0x11

    movs r0, #0
    svc #0x00

_end_read:
    bx lr


    



    



    