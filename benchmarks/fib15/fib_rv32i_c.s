
	.text
	.align	2
	.globl	fib
	.type	fib, @function
fib:
	addi	sp,sp,-96
	sw	s6,64(sp)
	sw	ra,92(sp)
	mv	s6,a0
	beq	a0,zero,.L2
	sw	s7,60(sp)
	sw	s10,48(sp)
	li	s7,1
	mv	s10,a0
	li	s6,0
	beq	s10,s7,.L60
.L3:
	sw	s11,44(sp)
	sw	s0,88(sp)
	sw	s1,84(sp)
	sw	s2,80(sp)
	sw	s3,76(sp)
	sw	s4,72(sp)
	sw	s5,68(sp)
	sw	s8,56(sp)
	sw	s9,52(sp)
	addi	a5,s10,-1
	li	s11,0
.L27:
	beq	a5,s7,.L4
	addi	a3,a5,-1
	li	a4,0
.L25:
	beq	a3,s7,.L5
	addi	a1,a3,-1
	li	a2,0
.L23:
	beq	a1,s7,.L6
	addi	a7,a1,-1
	li	a6,0
.L21:
	beq	a7,s7,.L7
	addi	s1,a7,-1
	li	s4,0
.L19:
	beq	s1,s7,.L8
	addi	s0,s1,-1
	li	s2,0
.L17:
	beq	s0,s7,.L9
	addi	s9,s0,-1
	li	s3,0
.L15:
	beq	s9,s7,.L10
	addi	s8,s9,-1
	li	s5,0
.L13:
	addi	a0,s8,-1
	beq	s8,s7,.L11
	sw	a6,28(sp)
	sw	a2,24(sp)
	sw	a1,20(sp)
	sw	a7,16(sp)
	sw	a4,12(sp)
	sw	a3,8(sp)
	sw	a5,4(sp)
	addi	s8,s8,-2
	call	fib
	lw	a5,4(sp)
	lw	a3,8(sp)
	lw	a4,12(sp)
	lw	a7,16(sp)
	lw	a1,20(sp)
	lw	a2,24(sp)
	lw	a6,28(sp)
	add	s5,s5,a0
	bne	s8,zero,.L13
	addi	s9,s9,-2
	add	s3,s3,s5
	bne	s9,zero,.L15
.L14:
	addi	s0,s0,-2
	add	s2,s2,s3
	bne	s0,zero,.L17
.L16:
	addi	s1,s1,-2
	add	s4,s4,s2
	bne	s1,zero,.L19
.L18:
	addi	a7,a7,-2
	add	a6,a6,s4
	bne	a7,zero,.L21
.L20:
	addi	a1,a1,-2
	add	a2,a2,a6
	bne	a1,zero,.L23
.L22:
	addi	a3,a3,-2
	add	a4,a4,a2
	bne	a3,zero,.L25
.L24:
	addi	a5,a5,-2
	add	s11,s11,a4
	bne	a5,zero,.L27
.L26:
	addi	s10,s10,-2
	lw	s0,88(sp)
	lw	s1,84(sp)
	lw	s2,80(sp)
	lw	s3,76(sp)
	lw	s4,72(sp)
	lw	s5,68(sp)
	add	s6,s6,s11
	beq	s10,zero,.L61
	lw	s8,56(sp)
	lw	s9,52(sp)
	lw	s11,44(sp)
	bne	s10,s7,.L3
.L60:
	lw	s7,60(sp)
	lw	s10,48(sp)
	addi	s6,s6,1
.L2:
	lw	ra,92(sp)
	mv	a0,s6
	lw	s6,64(sp)
	addi	sp,sp,96
	jr	ra
.L11:
	addi	s5,s5,1
	addi	s9,s9,-2
	add	s3,s3,s5
	bne	s9,zero,.L15
	j	.L14
.L10:
	addi	s3,s3,1
	addi	s0,s0,-2
	add	s2,s2,s3
	bne	s0,zero,.L17
	j	.L16
.L8:
	addi	s4,s4,1
	addi	a7,a7,-2
	add	a6,a6,s4
	bne	a7,zero,.L21
	j	.L20
.L9:
	addi	s2,s2,1
	addi	s1,s1,-2
	add	s4,s4,s2
	bne	s1,zero,.L19
	j	.L18
.L7:
	addi	a6,a6,1
	addi	a1,a1,-2
	add	a2,a2,a6
	bne	a1,zero,.L23
	j	.L22
.L6:
	addi	a2,a2,1
	addi	a3,a3,-2
	add	a4,a4,a2
	bne	a3,zero,.L25
	j	.L24
.L5:
	addi	a4,a4,1
	addi	a5,a5,-2
	add	s11,s11,a4
	bne	a5,zero,.L27
	j	.L26
.L4:
	addi	s11,s11,1
	j	.L26
.L61:
	lw	ra,92(sp)
	lw	s7,60(sp)
	lw	s8,56(sp)
	lw	s9,52(sp)
	lw	s10,48(sp)
	lw	s11,44(sp)
	mv	a0,s6
	lw	s6,64(sp)
	addi	sp,sp,96
	jr	ra
