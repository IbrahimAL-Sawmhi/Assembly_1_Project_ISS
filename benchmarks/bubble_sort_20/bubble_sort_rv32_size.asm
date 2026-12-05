
.text
.globl bubble_sort

# a0 = array address
# a1 = number of elements

bubble_sort:
    addi    a1, a1, -1
    blez    a1, done

outer_loop:
    mv      t0, a0
    slli    t1, a1, 2
    add     t1, a0, t1

inner_loop:
    lw      t2, 0(t0)
    lw      t3, 4(t0)
    ble     t2, t3, no_swap

    sw      t3, 0(t0)
    sw      t2, 4(t0)

no_swap:
    addi    t0, t0, 4
    blt     t0, t1, inner_loop

    addi    a1, a1, -1
    bgtz    a1, outer_loop

done:
    ret


.data
array:
    .word 42, -17, 99, 0, 15, -8, 73, 24, -50, 61
    .word 3, 88, -29, 12, 55, -1, 37, -44, 19, 6

.text
.globl main

main:
    la a0, array
    li a1, 20

    jal ra, bubble_sort

    # Stop here after the function returns
    nop

    li a7, 10
    ecall
