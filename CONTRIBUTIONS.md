## Ibrahim Nasser — Member A

## CP1
- Authored the assigned Thumb assembly program and generated its readelf -x section dump.
- Tracked .text section boundaries (text_start, text_end) in load_dump() and implemented the full 43-instruction Thumb decoder and --disasm disassembler matching objdump.

## CP2
- Implemented single-register loads (LDR, LDRB, LDRH, LDRSB, LDRSH) and stores (STR, STRB, STRH) in step().
- Implemented stack PUSH and POP execution, including the INVSTATE check when popping pc.

## CP3
- Implemented block memory transfers (LDMIA with writeback suppression and STMIA) in step().
- Integrated memory operations with the team's execution logic in step() and wrote edge-case assembly tests (A_LDMIA, A_LDRSB_LDRSH).

## Final & Bonus Contributions
- Implemented dump_mem() (SVC #0x41) to format and print 16-byte hex memory rows to stderr.
- Implemented cycle counting in step() (step_mem_accesses for data-memory transfers and CPU-specific branch penalties for m0 vs. m0plus).
- Organized and verified four custom edge-case tests (A_LDMIA, A_LDR_PC_Align, A_LDRSB_LDRSH, A_POP_INVSTATE) in tests/ with expected outputs and exit statuses.
- Extracted and compared Bubble Sort benchmark metrics (.text code size, retired instruction count, cycles, and CPI) across C and handwritten implementations on Thumb (m0/m0plus) and RV32I.
- Completed Reflection questions Q4–Q7 and documented two handout,, (specification discrepancy reports, old bonus).
- Bonus — 300+ Line Bare-Metal C Program: Contributed to writing, debugging, and verifying the standalone 300+ line bare-metal integer & bitwise calculator (Bonus/Team_C_Program_Bonus/Large_C_Program.c and Large_C_Program.dump) across all 30 test cases.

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
- I did some clean up for unnecessary parts of the code

Final:
- Added the rest of the Extended SVC's: TRACE_ON, TRACE_OFF, RAND, DUMP_MEM, DUMP_REGS, CYCLES.

- Added the Member_C reflection

- Merged team members work

- Added measurements for a fibonacci function in four versions of assembly: Thumb compiled in C, Hand Written Thumb, RV32I compiled in C, and Hand Written RV32I.

- Added test files for the FAULTS: UNDEFINED, UNALIGNED, BUS and INVSTATE, with their expected out, errors, and exit status.


- I added 4 tests that test edge cases for the following SVC's: GETINT, GETCHAR, PUTINT, PUTHEX, EXIT, READ, WRITE.

