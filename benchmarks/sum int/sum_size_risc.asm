        .text
        .globl sum64

sum64:
        li      a2, 0
        li      a3, 0
        beqz    a1, sum_done

sum_loop:
        lw      a4, 0(a0)
        lw      a5, 4(a0)
        add     a2, a2, a4
        sltu    a6, a2, a4
        add     a3, a3, a5
        add     a3, a3, a6
        addi    a0, a0, 8
        addi    a1, a1, -1
        bnez    a1, sum_loop

sum_done:
        mv      a0, a2
        mv      a1, a3
        ret