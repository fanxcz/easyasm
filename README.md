# tinyasm

C17 Linux x86-64 assembler prototype. Build with `make`; the source is in `tinyasm.h` and `main.c`.

## Build

    make
    ./tasm input.asm output
    ./tasm --bench

## Current implementation status

Implemented: 64-bit register names, register-register MOV/ALU operations, MOV imm64, PUSH/POP, rel32 branches and calls, RET, SYSCALL, NOP, DB/DQ, labels, a basic ELF64 ET_EXEC writer, and an RWX mmap JIT allocator.

Not yet implemented: general memory operands and SIB/disp addressing, RIP-relative LEA, immediate ALU/CMP, complete requested NASM syntax, and compile-time precomputed FNV constants. The hello-world sample is a target specification and must not be considered verified until those missing features are completed. The current byte test is a limited register-instruction comparison only.

This is an incomplete v0.1 scaffold, not the full v0.2 feature set. Do not run untrusted assembly through the RWX JIT.
