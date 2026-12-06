.data
test_string: .asciz "Hello"

.text
main:
        la   a0, test_string
        jal  ra, my_strlen

        li   a7, 1              # Print the length returned in a0.
        ecall
        li   a0, 10
        li   a7, 11             # Print a newline.
        ecall
        li   a7, 10             # Exit.
        ecall

my_strlen:
        mv   a1, a0             # Keep the start in a0 and walk through the string with a1.

loop:
        lbu  a2, 0(a1)
        addi a1, a1, 1
        bnez a2, loop           # Keep going until we read the zero byte.

        sub  a0, a1, a0         # Count how many bytes we stepped over.
        addi a0, a0, -1         # Leave out the zero byte at the end.
        ret