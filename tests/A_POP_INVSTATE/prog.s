@ main(void) is not used: this image enters at _start.
@ CSCE 2303 test: POP {r0, pc} with even target address triggers FAULT INVSTATE.
        .syntax unified
        .cpu    cortex-m0
        .thumb

        .section .vectors, "a"
        .word   0x20040000        @ initial sp: top of RAM
        .word   _start            @ reset vector

        .text
        .thumb_func
        .global _start
_start:

	movs	r0, #12		@ Dummy value for r0
	ldr	r1, =0x00000100	@ even address ( bit 0 = 0 means invalid thumb state)
	
	push	{r0,r1}		@ push these into stack
	pop	{r0, pc}	@ will raise a FAULT INVSTATE and exsit 255, because pop will read val = 100 from teh stack and sees bit 0 = 0, so the fault must be raised.
	
	movs	 r0, #1	@ This should not be executed
	svc	#0x00
	
	.ltorg