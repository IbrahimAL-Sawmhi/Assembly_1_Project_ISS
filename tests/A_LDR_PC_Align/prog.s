@ main(void) is not used: this image enters at _start.
@ CSCE 2303 test: LDR Rt, [PC, #imm8] from a halfword-aligned PC (4n + 2).
        
.syntax unified
    .cpu cortex-m0
    .thumb

    .section .vectors, "a"
    .word   0x20040000          @ Initial SP (top of RAM)
    .word   _start + 1          @ Reset vector (Thumb bit = 1)

    .text
    .align  2
    .global _start
    .thumb_func

_start:
	
	nop			@ 0x100, so nop occupies two bytes. The address now is 0x102
	ldr	r0, =0x12345678	@ 0x102
	svc 	#0x13		@ PUTHEX: print 0x12345678
	
	movs r0, #0
	svc #0x000
	
	
	
	.ltorg