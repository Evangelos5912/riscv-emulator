# RV32IM RISC-V Emulator & Assembler

A from-scratch 32-bit RISC-V (`RV32IM`) CPU emulator, memory bus, and two-pass assembler written in modern C++20. It reads raw RISC-V assembly from a source file, assembles it into 32-bit machine code, loads it into emulated RAM, executes the program, and dumps the final state of all 32 registers.

## What It Does

* **Full RV32I Base + M Extension:** Supports all six RISC-V instruction formats (`R`, `I`, `S`, `B`, `U`, `J`), including integer arithmetic, bit shifts, signed/unsigned comparisons, memory loads/stores (`LB`, `LH`, `LW`, `LBU`, `LHU`, `SB`, `SH`, `SW`), branches, jumps (`JAL`, `JALR`), and hardware multiplication/division (`MUL`, `MULH`, `MULHSU`, `MULHU`, `DIV`, `DIVU`, `REM`, `REMU`) with RISC-V division-by-zero and overflow edge-case handling.
* **Two-Pass Assembler:** Translates human-readable RISC-V assembly (with `#` comments and forward/backward labels) directly into a `std::vector<uint32_t>` of machine code words.
* **Memory Bus:** Emulates little-endian 8-bit, 16-bit, and 32-bit memory reads and writes.
* **Register Dump:** Prints `x00`–`x31` in both hexadecimal and signed decimal after execution completes.

## How It Works

1. **Assemble (`Assembler`):**
   * **Pass 1:** Strips `#` comments and whitespace, records label addresses (e.g., `loop:`), and collects clean instruction lines.
   * **Pass 2:** Tokenizes each instruction, resolves label offsets relative to the current `pc`, and bit-packs the operands into 32-bit RV32IM machine words.
2. **Load (`Bus`):**
   * `main.cpp` writes the assembled 32-bit instructions sequentially into the `Bus` starting at address `0x00000000`.
3. **Execute (`Cpu`):**
   * Runs a single-cycle fetch–decode–execute loop via `Cpu::step()` until `pc` reaches the end of the loaded program.
   * Uses a `nextPc` register initialized to `pc + 4` before execution; taken branches and jumps overwrite `nextPc` with the target address, preventing double-advancement.
   * Enforces the hardwired `x0 = 0` invariant after every instruction.

## Project Structure

```text
.
├── CMakeLists.txt
└── src/
    ├── main.cpp
    ├── source
    └── core/
        ├── Assembler/
        │   ├── Assembler.hpp
        │   └── Assembler.cpp
        ├── bus/
        │   ├── bus.hpp
        │   └── bus.cpp
        └── cpu/
            ├── cpu.hpp
            └── cpu.cpp
```

## Build & Run

Requires a C++20 compiler (`g++` or `clang++`), `CMake` (3.20+), and `Ninja`.

```bash
cmake -B build -G Ninja
cmake --build build
```

Run the emulator from the `src/` directory so it can locate the `source` assembly file:

```bash
cd src && ../build/emulator
```

## Example

Put the following assembly code in `src/source`:

```asm
# Sum integers 1..5 into x1, multiply by 2, round-trip through RAM, and call a subroutine
ADDI x1, x0, 0
ADDI x2, x0, 1
ADDI x3, x0, 6

loop:
ADD x1, x1, x2
ADDI x2, x2, 1
BNE x2, x3, loop

ADDI x4, x0, 2
MUL x5, x1, x4

ADDI x6, x0, 0x100
SW x5, 0(x6)
LW x7, 0(x6)

LUI x8, 0x12345000

JAL x10, add_ten
JAL x0, done

add_ten:
ADDI x7, x7, 10
JALR x0, 0(x10)

done:
```

### Output

```text
x00: 0x00000000 (0)
x01: 0x0000000f (15)
x02: 0x00000006 (6)
x03: 0x00000006 (6)
x04: 0x00000002 (2)
x05: 0x0000001e (30)
x06: 0x00000100 (256)
x07: 0x00000028 (40)
x08: 0x12345000 (305418240)
x09: 0x00000000 (0)
x10: 0x00000034 (52)
...
x31: 0x00000000 (0)
```