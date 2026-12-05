## Ibrahim Nasser - Member A
Member A — Ibrahim Nasser

CP1:
- I wrote my assigned Thumb Assembly program and generated its section dump.
- I tracked .text section boundaries (text_start, text_end) in load_dump() and implemented the full 43-instruction Thumb decoder and --disasm disassembler matching objdump.

CP2:
- Implemented single-register loads (LDR, LDRB, LDRH, LDRSB, LDRSH) and stores (STR, STRB, STRH) in step().
- Implemented stack PUSH and POP execution, including the INVSTATE check when popping pc.

CP3:
- mplemented block memory transfers (LDMIA with writeback suppression and STMIA) in step().
- Integrated memory operations with the team's code in step() and wrote edge-case assembly tests (A_LDMIA, A_LDRSB_LDRSH).

### Youstina Saleh — Member B

- **CP1:** I converted my Count and Sum program from RARS to Thumb assembly and added the dump file.
- **CP2:** I added the code for arithmetic, logic, shifts, comparisons, and branches, including `BL`, `BX`, and `BLX`. I also wrote helper functions to update the flags and check the branch conditions. I put my instruction code in `execute_member_b()` and called it from `step()`.
- CP3: Added SXTH, SXTB, UXTH, UXTB and REV to the execution path.
- Final: Worked on cycle counting, including data-memory charges and penalties for taken branches. Prepared the string-length and 64-bit-sum assembly comparisons and checked the Thumb function traces on the final simulator.
- Tests: Wrote four corner-case programs for carry and zero on 0xFFFFFFFF + 1, signed overflow on ADDS and SUBS, register LSRS counts of 0, 31, 32, 33 and 255, and calling through a function pointer with BLX and returning with BX LR.
All four uploaded test dumps expect empty stdout and exit status 0 on success. All four produced empty stdout and exited with status 0 on the final uploaded ISS. Reference-simulator results still need verification.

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
- I added 