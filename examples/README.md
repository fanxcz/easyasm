# EasyASM examples

These examples intentionally use only syntax currently implemented by the assembler. They are small teaching programs, not a claim of full NASM compatibility.

## Build

From the repository root on Linux x86-64 or WSL2:

```sh
make
./tasm examples/hello_world.asm /tmp/hello
/tmp/hello
```

The command-line tool writes a minimal Linux x86-64 ELF executable. It does not interpret source files or execute JIT code.

## Catalog

| File | Topic | Notes |
|---|---|---|
| `hello_world.asm` | Linux write syscall | Executable output |
| `syscall_write.asm` | write + exit | Executable output; verify string length |
| `syscall_exit.asm` | process exit | Minimal executable |
| `arithmetic.asm` | register ALU | Suitable for JIT/encoding tests |
| `branches.asm` | conditional branches | Demonstrates rel32 fixups |
| `factorial.asm` | loop and IMUL | Computes 5! in a register |
| `function_call.asm` | local CALL | Demonstrates labels and RET |
| `stack.asm` | PUSH/POP | Instruction demonstration, not an ABI template |
| `data_layout.asm` | DB/DQ | Inline bytes, not ELF sections |
| `bitwise.asm` | AND/OR/XOR | Register and immediate forms |
| `loop_sum.asm` | Loop and branches | Computes 1 through 10 |
| `immediate_ranges.asm` | Immediate boundaries | Exercises imm8 and imm32 choices |
| `conditional_paths.asm` | Conditional control flow | JG/JMP and labels |
| `relocations.asm` | Relative fixups | CALL/JMP and RIP-relative LEA |
| `memory_base.asm` | Base + displacement | MOV loads and stores |
| `memory_indexed.asm` | SIB addressing | Base + index × scale + displacement |
| `memory_no_base.asm` | No-base SIB | Index-only and absolute disp32 |
| `memory_rip_relative.asm` | RIP-relative data | MOV load/store and LEA |

## Supported syntax shown

- 64-bit GPRs: RAX–R15.
- Register-register MOV/ADD/SUB/XOR/AND/OR/CMP/IMUL.
- MOV r64, imm64 and immediate ALU/IMUL forms currently supported by the implementation.
- PUSH/POP, RET, SYSCALL, NOP.
- JMP/CALL/JE/JNE/JG/JL/JGE/JLE with rel32 labels.
- MOV r64, [memory] and MOV [memory], r64 for the supported 64-bit forms.
- LEA r64, [base + index * scale + displacement] and [rel label].
- DB strings/bytes and DQ integer data.

## Important limits

The parser is still line-oriented and the supported instruction subset is not full NASM compatibility. ELF sections and relocatable object files are not implemented. Run `make test` to check the documented forms against NASM. Consult [the feature matrix](../README.md#implemented-today) before using a form not shown here.
