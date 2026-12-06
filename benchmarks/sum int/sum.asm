        .data
        .align 2
numbers:
        # Each pair is one 64-bit number, low word first.
        .word   1, 0,  2, 0,  3, 0,  4, 0
        .word   5, 0,  6, 0,  7, 0,  8, 0
        .word   9, 0, 10, 0, 11, 0, 12, 0
        .word  13, 0, 14, 0, 15, 0, 0xFFFFFFFF, 0

        .text
        .globl main
main:
        la      a0, numbers
        li      a1, 16
        jal     ra, sum64

        mv      s0, a0          # Save the low word while printing the high word.
        mv      a0, a1
        li      a7, 34          # Print hex.
        ecall
        li      a0, 32
        li      a7, 11          # Print a space.
        ecall
        mv      a0, s0
        li      a7, 34
        ecall

        li      a7, 10          # Exit.
        ecall

sum64:
        li      a2, 0           # Low word of the sum.
        li      a3, 0           # High word of the sum.
        beqz    a1, sum_done

sum_loop:
        lw      a4, 0(a0)       # Low word of the current number.
        lw      a5, 4(a0)       # High word of the current number.
        add     a2, a2, a4
        sltu    a6, a2, a4      # Carry = 1 if the low sum wrapped around.
        add     a3, a3, a5
        add     a3, a3, a6
        addi    a0, a0, 8
        addi    a1, a1, -1
        bnez    a1, sum_loop

sum_done:
        mv      a0, a2
        mv      a1, a3
        ret