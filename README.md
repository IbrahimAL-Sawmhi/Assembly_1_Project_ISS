# Cortex-M0 Instruction Set Simulator (`iss`)

A C++17 Instruction Set Simulator (ISS) and Thumb disassembler for the **Arm Cortex-M0 (ARMv6-M)** processor, developed for **CSCE 2303**.

## Team Members
* **Ibrahim Nasser**
* **Youstina Abouelkher**
* **Anas Hussien**

---

## Building the Simulator

Compile `iss.cpp` with any C++17-compliant compiler (`g++` or `clang++`):

```bash
# Linux / macOS
g++ -std=c++17 -O2 -Wall -o iss iss.cpp

# Windows (MinGW / Git Bash)
g++ -std=c++17 -O2 -Wall -o iss.exe iss.cpp
```

---

## Usage & CLI Options

```bash
./iss [OPTIONS] PROGRAM
```

| Option | Description |
| :--- | :--- |
| `--disasm` | Disassemble the `.text` section of `PROGRAM` in `objdump`-compatible format and exit with status `0`. |
| `--trace FILE` | Record an instruction-by-instruction execution trace (`pc`, encoding, changed registers, memory writes, `NZCV` flags) to `FILE`. |
| `--max-instr N` | Stop execution after `N` instructions (default: `100000000`) and exit with status `254`. |
| `--seed N` | Set the PRNG seed for `SVC 0x32` (`RAND`, default: `2463534242`). |
| `--cpu m0\|m0plus` | Select target core variant for cycle counting (`m0` or `m0plus`, default: `m0`). |
| `PROGRAM` | Path to a `readelf -x` hex dump file (or raw `.bin`) containing `.vectors`, `.text`, and optional `.data`/`.rodata` sections. |

### Examples
```bash
# Disassemble a program dump
./iss --disasm prog.dump

# Execute a program normally
./iss prog.dump

# Execute with instruction trace logging and a custom instruction limit
./iss --trace trace.log --max-instr 500000 prog.dump
```

---

## Architecture & Memory Map

* **Registers:** 16 32-bit registers (`r0`–`r12`, `r13`/`sp`, `r14`/`lr`, `r15`/`pc`) plus APSR flags (`N`, `Z`, `C`, `V`). Reading `pc` yields `current_pc + 4`; indirect branch targets (`reset`, `BX`, `BLX`, `POP {pc}`) enforce bit `0 == 1` for Thumb state.
* **Endianness:** Little-endian byte ordering across all instruction fetches and data accesses.
* **Memory Regions:**
  * **Flash / ROM:** `0x00000000` – `0x000FFFFF` (1 MB, read/execute only; writes trigger `FAULT BUS`).
  * **SRAM:** `0x20000000` – `0x2003FFFF` (256 KB, read/write/execute).
  * **Unmapped Regions:** Any access outside ROM/RAM triggers `FAULT BUS`.
* **Alignment:** Word (`4`-byte) and halfword (`2`-byte) accesses require natural alignment; misaligned accesses trigger `FAULT UNALIGNED`.

---

## Supported Instruction Set (43 Instructions)

* **Move, Arithmetic & Compare:** `MOV`, `MOVS`, `MVNS`, `ADD`, `ADDS`, `ADR`, `ADCS`, `SUB`, `SUBS`, `SBCS`, `RSBS` (`NEGS`), `MULS`, `CMP`, `CMN`
* **Bitwise Logic & Shifts:** `ANDS`, `ORRS`, `EORS`, `BICS`, `TST`, `LSLS`, `LSRS`, `ASRS`, `RORS`
* **Sign/Zero Extension & Byte Reversal:** `SXTB`, `SXTH`, `UXTB`, `UXTH`, `REV`
* **Load & Store (Single & Multiple):** `LDR`, `LDRB`, `LDRH`, `LDRSB`, `LDRSH`, `STR`, `STRB`, `STRH`, `LDMIA`, `STMIA`, `PUSH`, `POP`
* **Branches & System:** `B<cond>`, `B`, `BL`, `BX`, `BLX`, `SVC`, `NOP`

---

## Supported SVC System Calls (`SVC #imm8`)

| Code | Name | Description |
| :--- | :--- | :--- |
| `0x00` | `EXIT` | Terminate simulation with exit status `r0 & 0xFF`. |
| `0x10` | `PUTCHAR` | Write character `r0 & 0xFF` to `stdout`. |
| `0x11` | `PUTS` | Write NUL-terminated string starting at address `r0` to `stdout`. |
| `0x12` | `PUTINT` | Print signed 32-bit decimal integer `r0` to `stdout`. |
| `0x13` | `PUTHEX` | Print `r0` as `0x%08X` to `stdout`. |
| `0x14` | `GETCHAR` | Read one byte from `stdin` into `r0` (`-1` on `EOF`). |
| `0x15` | `GETINT` | Parse signed decimal integer from `stdin` into `r0`. |
| `0x22` | `READ` | Read up to `r2` bytes from `fd = r0` (`0` = `stdin`) into RAM at `r1`. |
| `0x23` | `WRITE` | Write `r2` bytes from memory at `r1` to `fd = r0` (`1` = `stdout`, `2` = `stderr`). |
| `0x30` | `INSTRET` | Return 64-bit retired instruction count in `r0` (low) and `r1` (high). |
| `0x31` | `CYCLES` | Return 64-bit simulated cycle count in `r0` (low) and `r1` (high). |
| `0x32` | `RAND` | Return next 32-bit xorshift32 pseudo-random number in `r0`. |
| `0x40` | `DUMP_REGS` | Print `r0`–`r12`, `sp`, `lr`, `pc`, and `NZCV` flags to `stderr`. |
| `0x41` | `DUMP_MEM` | Dump `r1` bytes starting at address `r0` in hex rows to `stderr`. |
| `0x42` | `TRACE_ON` | Enable dynamic instruction trace logging at runtime. |
| `0x43` | `TRACE_OFF` | Disable dynamic instruction trace logging at runtime. |

---

## Exit Status Codes

| Exit Code | Meaning |
| :--- | :--- |
| `0` – `252` | Normal program termination via `SVC #0x00` (`r0 & 0xFF`), or `--disasm` completion (`0`). |
| `253` | Load error (missing/unreadable input file or out-of-range section address). |
| `254` | Instruction limit reached (`LIMIT at pc=0x...` printed to `stderr`). |
| `255` | Architectural fault (`UNDEFINED`, `UNALIGNED`, `BUS`, or `INVSTATE` printed to `stderr`). |

---

## Running Tests

### 1. Run the Full Automated Test Suite
Verify all public test cases using the Python test runner:

python3 public-tests/run_tests.py --iss "./iss"
2. Core CLI Modes (run, --disasm, --trace, and options)
Run individual .dump programs from tests/, benchmarks/, or Bonus/Team_C_Program_Bonus/:

# 1. Normal execution (bonus bare-metal C program or unit test)
./iss Bonus/Team_C_Program_Bonus/Large_C_Program.dump
./iss tests/A_LDMIA/prog.dump

# 2. Disassemble the .text section
./iss --disasm Bonus/Team_C_Program_Bonus/Large_C_Program.dump

# 3. Generate an instruction-by-instruction execution trace
./iss --trace Bonus/Team_C_Program_Bonus/iss.trace Bonus/Team_C_Program_Bonus/Large_C_Program.dump

# 4. Run with custom limits / timing options (--max-instr, --seed, --cpu)
./iss --max-instr 500000 --seed 12345 --cpu m0plus Bonus/Team_C_Program_Bonus/Large_C_Program.dump