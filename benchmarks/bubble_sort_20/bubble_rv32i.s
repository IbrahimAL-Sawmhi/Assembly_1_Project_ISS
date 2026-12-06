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

# Measurement boundary (not part of the function)
bubble_sort_end:
    nop