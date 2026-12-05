my_strlen:
   0:  00050593   mv    a1, a0
loop:
   4:  0005c603   lbu   a2, 0(a1)
   8:  00158593   addi  a1, a1, 1
   c:  fe061ce3   bnez  a2, 4 <loop>
  10:  40a58533   sub   a0, a1, a0
  14:  fff50513   addi  a0, a0, -1
  18:  00008067   ret

Instructions: 7 x 4 bytes
Total .text = 28 bytes