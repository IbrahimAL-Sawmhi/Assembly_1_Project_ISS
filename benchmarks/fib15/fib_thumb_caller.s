@ main(void) is not used: this image enters at _start.
@ CSCE 2303 assembly template. Keep the vector table; write your program after _start.
        .syntax unified
        .cpu    cortex-m0
        .thumb
	.extern fib
        .section .vectors, "a"
        .word   0x20040000        @ initial sp: top of RAM
        .word   _start            @ reset vector

        .text
        .thumb_func
        .global _start
_start:
      LDR R0, =prompt	@get address of msg in R0
	  SVC #0x11
      @ Read num
      SVC  #0x15
      MOV R1, R0
      @check for negative num
	   CMP R1, #0
	   BLT exit
      MOV R4, R0
      SVC #0x31 	@read initial cycles
      MOV R5, R0 	@INTIAL SYCLE COUNT
      MOV R0, R4
      @call Fib function
      BL fib
      MOV R4, R0
      SVC #0x31 
      MOV R7, R0
      SUBS R7, R7, R5

      @print result
      LDR R0, =result
	  SVC #0x11 
      MOV R0, R4
	  SVC #0x12 

	@print cycles difference
	LDR R0,=cycles_msg
	SVC #0x11
	MOV R0, R7
	SVC #0x12  

     exit:						
        MOVS R0, #0                 @ Return 0 
        SVC  #0x00





    .section .rodata
prompt: .asciz "Enter  a postive number: \n"
result: .asciz "Fibonacci: "
cycles_msg: .asciz "\nCycles: "
