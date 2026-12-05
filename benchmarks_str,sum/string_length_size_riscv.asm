        .text
        .globl my_strlen

my_strlen:
        mv      a1, a0
loop:
        lbu     a2, 0(a1)
        addi    a1, a1, 1
        bnez    a2, loop
        sub     a0, a1, a0
        addi    a0, a0, -1
        ret