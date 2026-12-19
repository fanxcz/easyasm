# EasyASM language reference

EasyASM is a deliberately small x86-64 assembly language. It is not intended to reproduce every NASM directive. Its grammar is designed to be easy to parse, predictable to embed, and stable for tools such as N++.

## Source format

A source file is UTF-8 text. Newlines separate statements. `;` and `#` start comments. Identifiers are case-sensitive in labels. Mnemonics and register names are currently lowercase; uppercase spellings are not guaranteed to work.

The current implementation accepts the instruction-oriented syntax shown in the README and examples. The block syntax below is the proposed high-level surface for the next language version; do not assume every form is implemented by the current parser yet.

```asm
fn main
    mov rax, 40
    add rax, 2
    ret
end
```

## Design goals

- One instruction per line; no mandatory punctuation between statements.
- Familiar x86-64 register and memory notation.
- Explicit widths when ambiguity exists: `byte [rax]`, `word [rax]`, `dword [rax]`, `qword [rax]`.
- Labels and relative branches are resolved by the assembler.
- No macros, implicit code execution, shell escapes, or build-system magic in source files.
- Errors include a source line and a concise explanation.

## Object declarations

Object-mode source accepts `.global name` (or `.globl name`) to export a label and `.extern name` to declare an external symbol. An external symbol must be declared before or after its use. Local labels are resolved directly by the assembler; declared external references are emitted as `R_X86_64_PC32` relocations in `.rela.text` when using `tasm_assemble_object` / `tasm --object`. A declared global must have a matching label definition. The current relocatable object model has one `.text` section; `.data` and section switching are not implemented yet.

Example:

```asm
.global _start
.extern exit_now
_start:
    call exit_now
```

## Registers

The first stable target is x86-64 long mode. The general-purpose 64-bit registers are `rax` through `r15`. The byte-memory subset currently supports `al`, `cl`, `dl`, and `bl` as store sources; `movzx` loads a byte into a 64-bit GPR. General 8-/16-/32-bit register aliases remain planned.

## Memory operands

The implemented 64-bit memory grammar is `[base]`, `[base + displacement]`, `[base + index]`, `[base + index * scale]`, `[base + index * scale + displacement]`, index-only `[index * scale + displacement]`, absolute `[disp32]`, and `[rel symbol]`. Scale is restricted by x86-64 to 1, 2, 4, or 8. RSP cannot be used as an index. R12 is valid as an index with the REX.X bit. RIP-relative addressing uses a signed rel32 displacement. Memory forms are currently supported by MOV loads/stores, MOVZX byte loads and LEA; other instruction families do not yet accept memory operands. `movb byte [mem], al|cl|dl|bl` stores one byte.

## Instruction coverage policy

The encoder will expose documented instruction families rather than claim arbitrary x86 support. Each accepted encoding must have a NASM byte-equivalence test and an execution test where safe. Unsupported instructions must produce an error, never silently emit guessed bytes.

## Compatibility

- `.asm`: EasyASM source.
- `.npp`: N++ source; it is compiled by the N++ compiler, not by EasyASM.
- ELF64: Linux x86-64 executable output.
- JIT: in-process x86-64 code memory with W^X page permissions.

See [N++ integration](NPP_INTEGRATION.md) for the interoperability boundary.
