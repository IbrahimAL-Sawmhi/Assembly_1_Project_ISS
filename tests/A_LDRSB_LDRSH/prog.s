@ main(void) is not used: this image enters at _start.
@ CSCE 2303 test: Signed vs. unsigned sub-word loads (LDRSB/LDRSH vs LDRB/LDRH).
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

	ldr r0, =0x20000100      @ RAM base address
	ldr r1, =0x00008080	@ halfword = 0x8080 (negative), low byte = 0x80 ,-128
	str r1, [r0,#0]		@ we store 0x00008080 at 0x20000100

	movs r1, #0 		@ we did this because ldrsb and ldrsh do not have immedaiate offset ecoding so we need to use a register
	ldrsb r2, [r0,r1]       @ signed byte load  -> 0xFFFFFF80
	ldrb r3, [r0,#0]	@ unsigned byte load -> 0x00000080
	subs r4, r2,r3		@ 0xFFFFFF80 - 0x00000080 = 0xFFFFFF00 (0 if ldrsb failed)
	
	ldrsh r2, [r0,r1]	@ signed halfword load  -> 0xFFFF8080
	ldrh  r3, [r0,#0]	@ unsigned halfword load -> 0x00008080
	subs  r5, r2, r3	@ 0xFFFF8080 - 0x00008080 = 0xFFFF0000 (0 if ldrsh failed)
	
	adds r0,r4,r5		@ 0xFFFFFF00 + 0xFFFF0000 = 0xFFFEFF00
	svc  #0x13	
	movs r0, #10
	svc  #0x10
	movs r0, #0
	svc #0x00
	
	.ltorg