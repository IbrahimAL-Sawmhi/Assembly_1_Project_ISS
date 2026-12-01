## Member A - Ibrahim Nasser (Branch: CPA)
-**Tumb Assembly Program: ** Wrote the 'gcd' program in ARM COrtex-M0 Thumb assembly and created its '.dump' file ('gcd.dump').
-**Disassembler (`disasm()`):** Implemented the instruction decoder and disassembler to decode and print all 43 Thumb instructions (including 32-bit `BL`) from the `.text` section.
- **Instruction Execution (`step()`):** Implemented the execution logic for all memory and stack instructions:
  - Loads and stores (`LDR`, `LDRB`, `LDRH`, `LDRSB`, `LDRSH`, `STR`, `STRB`, `STRH`)
  - Multiple-register and stack operations (`PUSH`, `POP`, `STMIA`, `LDMIA`).
  - 
### Youstina Saleh — Member B

- **CP1:** I converted my Count and Sum program from RARS to Thumb assembly and added the dump file.
- **CP2:** I added the code for arithmetic, logic, shifts, comparisons, and branches, including `BL`, `BX`, and `BLX`. I also wrote helper functions to update the flags and check the branch conditions. I put my instruction code in `execute_member_b()` and called it from `step()`.

### Anas Babutain - Member C

CP1: 
- I wrote the sum_even howework function in Thumb Assembly, modified it so it can read an array and print the sum of even numbers.
- I implemented the parsing options function, which assigns values to the options (disasm, trace, max_instr, etc.) based on the arguments passed in the command line

CP2:
- I added the code for the trace functionality, used MemWrite struct to store and record memory writes per instruction and trace them correctly throughout the program, also used bubble sort to sort the addresses of memory write in ascending order. 
- I implemented SVC PUTHEX, GETCHAR and GETINT, and managed their edge cases.
- Initialized the stack pointer to have its least two significant bits to be set to 0
- 

CP3: 
- I added the code for four SVC's: READ, WRITE, INSTRET, DUMP_REGS.
- I added 4 tests that test edge cases for the following SVC's: GETINT, GETCHAR, PUTINT, PUTHEX, EXIT, READ, WRITE.

