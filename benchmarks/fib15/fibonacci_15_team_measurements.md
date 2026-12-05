# Team Measurements: Recursive Fibonacci (`n = 15`)

* **Input:** `n = 15`
* **Expected Output:** `fib(15) = 610`
* **Compiler Flags (C versions):** `-O2 -ffreestanding -fno-builtin`

## 1. Summary Table

| Version | `.text` Size (Hex) | `.text` Size (Bytes) | Instructions Executed | Cycles (Cortex-M0) | CPI (Cortex-M0) | Cycles (Cortex-M0+) | CPI (Cortex-M0+) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Thumb (Compiled C)** | `0x0001a8` | 424 | `15,653` | `31,492` | `2.01` | `28,274` | `1.81` |
| **Thumb (Hand-Written)** | `0x00001e` | 30 | `15,781` | `38,473` | `2.44` | `33,540` | `2.13` |
| **RV32I (Compiled C)** | `0x000260` | 608 | `10,780` | N/A | N/A | N/A | N/A |
| **RV32I (Hand-Written)** | `0x000048` | 72 | `28,605` | N/A | N/A | N/A | N/A |

## 2. Measurement Methodology & Overhead

### Code Size (`.text`)

* **Hand-written Thumb:**
  ```bash
  arm-none-eabi-gcc -mcpu=cortex-m0 -mthumb -x assembler -c fib_thumb.s -o fib_thumb.o
  arm-none-eabi-readelf -SW fib_thumb.o
  ```

* **Hand-written RV32I:**
  ```bash
  riscv64-unknown-elf-gcc -march=rv32i -mabi=ilp32 -x assembler -c fib_rv32i.s -o fib_rv32i.o
  riscv64-unknown-elf-readelf -SW fib_rv32i.o
  ```

* **Compiled C (Thumb & RV32I):** Built using the Compiler Explorer comparison template (Section 7) with only the `fib` function in the C pane, recording `.text` size from each architecture's pane.

### Instructions & Cycles Overhead Breakdown

* **RARS Harness Exclusion (RV32I):** To isolate only the `fib` function and its recursive calls, we subtracted `2` harness instructions (`li a0, 15` and `jal ra, fib`) from the total RARS instruction count.

| Version | Measurement Method | Raw Count | Subtracted Overhead | Corrected Count |
| :--- | :--- | :--- | :--- | :--- |
| **Thumb C (Insts)** | `INSTRET` delta / Trace | `15,658` | `5` | `15,653` |
| **Thumb C (Cycles, M0)** | `CYCLES` delta (`--cpu m0`) | `31,502` | `10` | `31,492` |
| **Thumb C (Cycles, M0+)** | `CYCLES` delta (`--cpu m0plus`) | `28,284` | `10` | `28,274` |
| **Thumb Hand-Written (Insts)** | Trace (`TRACE_ON` / `TRACE_OFF`) | `15,782` | `1` *(TRACE_ON line)* | `15,781` |
| **Thumb Hand-Written (Cycles, M0)** | `CYCLES` delta (`--cpu m0`) | `38,486` | `13` | `38,473` |
| **Thumb Hand-Written (Cycles, M0+)** | `CYCLES` delta (`--cpu m0plus`) | `33,553` | `13` | `33,540` |
| **RV32I C (Insts)** | RARS instruction statistics | `10,782` | `2` (`li`, `jal`) | `10,780` |
| **RV32I Hand-Written (Insts)** | RARS instruction statistics | `28,607` | `2` (`li`, `jal`) | `28,605` |