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