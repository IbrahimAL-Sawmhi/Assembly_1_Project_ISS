
	.text
	.align	2
	.globl	fib

.text
.globl main

main:
    li   a0, 15          # Input n = 15
    #jal  ra, fib         # Call fib(15)

    # Print result (should be 610)

    li   a7, 1
    ecall

    li   a7, 10          # RARS ecall 10 = exit
    ecall

fib:
    addi sp, sp, -16
    sw   ra, 12(sp)
    sw   s0, 8(sp)
    sw   s1, 4(sp)

    li   t0, 1
    ble  a0, t0, fib_base

    mv   s0, a0         
    addi a0, s0, -1
    jal  fib            
    mv   s1, a0         

    addi a0, s0, -2
    jal  fib             

    add  a0, a0, s1      

fib_base:
    lw   s1, 4(sp)
    lw   s0, 8(sp)
    lw   ra, 12(sp)
    addi sp, sp, 16
    ret