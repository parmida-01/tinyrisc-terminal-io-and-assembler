# TinyRISC: Terminal I/O and Assembler Extensions

A cycle-accurate **TinyRISC CPU simulator** written in **SystemC / C++**, extended with peripheral support for text output through a simulated terminal, plus a matching assembler toolchain.

This was a team project for the *Grundlagenpraktikum Rechnerarchitektur* (GRA) lab course at the Technical University of Munich (TUM), summer semester 2025.

## Features

- **Memory-mapped terminal.** Writes to address `0xFFFFFFFF` are read as characters and printed, either to `stdout` or to a file.
- **Configurable terminal latency.** The terminal stalls the CPU for a set number of cycles per character (`--latency`).
- **`jal` instruction.** Supported in both the assembler and the CPU.
- **Labels.** The assembler resolves labels in two passes.
- **Simple linking.** Extra `.S` library files are appended to the main program and assembled together.
- **Standard library.** `libs/` contains a `print` function and helpers, with a small custom calling convention.

## Project structure

```
include/assembler/   Assembler headers
include/risc/        SystemC modules: ALU, control unit, PC, register file, memory, terminal, ...
src/assembler/       Assembler (C)
src/risc/            CLI front end (project.c) and simulation driver (run_simulation.cpp)
libs/                Assembly standard library (stdio.S, ...)
test/                Assembly test programs and analysis script
slides.pdf           Final presentation
```

## Building

Requirements: a C/C++ compiler (gcc or clang) and [SystemC](https://systemc.org/), with `SYSTEMC_HOME` pointing to its install directory.

```sh
export SYSTEMC_HOME=/path/to/systemc
make            # debug build (assembler + project)
make release    # optimized build
```

## Usage

**1. Assemble** a program together with any libraries (writes `a.out` by default):

```sh
./assembler test/print_hello_world.S libs/stdio.S libs/store_upper_letter.S libs/store_lower_letter.S
```

| Option | Description |
| --- | --- |
| `-o, --output <file>` | Output file (default `a.out`) |
| `[library ...]` | Additional `.S` library files to link |

**2. Simulate** the assembled binary:

```sh
./project --cycles 100000 --latency 100 a.out
```

| Option | Description |
| --- | --- |
| `--cycles <n>` | Number of cycles to simulate |
| `--latency <n>` | Cycles needed to write one character to the terminal |
| `--terminal-file <file>` | Write terminal output to a file instead of the console |
| `--tf <file>` | Write a VCD trace file |
| `-h, --help` | Show help |

`build.sh` builds the project and runs the hello-world example.

## Implementation

### Terminal module (Tabitha)
The terminal is a memory-mapped I/O component that catches writes to `0xFFFFFFFF`. Only the low 8 bits of the write data are used (little-endian). Output goes straight to `std::cout` or is buffered for file output, depending on `terminalToStdout`. On each write, the `ready` signal stays low for `--latency` cycles to keep the CPU in sync with the terminal. When a null terminator arrives, the `end` signal goes high for one cycle and `std::cout` is flushed.

### Labels and `jal` (Parmida)
- **Assembler:** a first pass scans the whole program and stores the address of every label. The second pass resolves labels while translating instructions.
- **`jal` in the assembler:** the jump target is turned into a relative offset and encoded in the instruction format.
- **`jal` in the CPU:** the ALU computes `PC + 4`, which is written to register `x3` as the return address. The PC is then set to the jump target.

### Linking, CLI and simulation driver (Agata)
The CLI parses flags, checks the input files and sets the simulation parameters. The main program is loaded into a buffer and an `ebreak` is appended. Each library's contents are then appended, giving one combined assembly source. The binary instructions are loaded into a `uint32_t` buffer and passed to `run_simulation`. It fills the instruction memory, sets up the RISC module with the chosen latency and runs the simulation. Afterwards it reports the cycle count, the terminal output and other results.

## Background

### Memory-mapped I/O
With memory-mapped I/O there are no dedicated I/O instructions. Each device gets a fixed address in the normal address space, and the CPU talks to it with ordinary load and store instructions. The alternative is port-mapped I/O, which uses a separate address space and special instructions (`IN`, `OUT`). That keeps memory and I/O strictly apart but is less flexible, and it is rare in modern architectures.

### Linking
A linker combines code modules into one executable by resolving symbolic references. Linking in TinyAssembler is simplified: several `.S` files are joined and assembled together, with no module boundaries, relocation or symbol separation. Labels are resolved, but unused functions are not dropped. Real linkers work on object files with symbol tables. Static libraries are copied in at link time, while dynamic libraries are loaded at run time.

### Calling convention
The standard RISC-V convention passes arguments and return values in `a0`–`a7`, treats `t0`–`t6` as caller-saved and `s0`–`s11` as callee-saved, keeps the return address in `ra` (`x1`), and manages a stack through `sp` (`x2`).

Our minimal convention:

| Registers | Role |
| --- | --- |
| `x1`–`x5` | Arguments / return values (caller-saved) |
| `x6`–`x19` | Callee-saved |
| `x20`–`x30` | Temporaries (caller-saved) |
| `x31` | Return address |

There is no frame pointer and no stack management. This keeps things simple, but it rules out safe recursion and variadic functions, and registers are not saved automatically.

## Performance analysis

We measured total cycles, memory and terminal wait cycles, and CPI. Including terminal latency, the CPU reached about **118 CPI**, and memory accesses blocked it heavily. The main reasons are that there is no pipelining, no cache simulation and execution is strictly in-order, so it is much slower than real RISC-V cores.

## References

1. GeeksforGeeks. *Memory Mapped I/O and Isolated I/O.* https://www.geeksforgeeks.org/computer-organization-architecture/memory-mapped-i-o-and-isolated-i-o/
2. Bogotobogo. *Memory Mapped I/O vs Port Mapped (Isolated) I/O.* https://www.bogotobogo.com/Embedded/memory_mapped_io_vs_port_mapped_isolated_io.php
3. Zhang, X. *Linking Notes.* https://people.cs.pitt.edu/~xianeizhang/notes/Linking.html
4. Kwok, D. *The Linking Process Exposed: Static vs Dynamic Libraries.* Medium. https://medium.com/@dkwok94/the-linking-process-exposed-static-vs-dynamic-libraries-977e92139b5f
5. LibreTexts. *Linking and Libraries.* https://eng.libretexts.org/Courses/Delta_College/C___Programming_I_(McClanahan)/01%3A_Building_and_Running_C_Code/1.07%3A_Linking_and_Libraries
6. *RISC-V User-Level ISA V2.1draft, Chapter 18: Calling Convention.* https://riscv.org/wp-content/uploads/2024/12/riscv-calling.pdf
7. Djupdal et al. *Optimizing Energy Efficiency in Subthreshold RISC-V Cores.* NTNU. https://arxiv.org/abs/2502.06588v1
