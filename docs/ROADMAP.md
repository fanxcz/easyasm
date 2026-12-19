# EasyASM Roadmap

This roadmap separates working behavior from planned work. A milestone is complete only after implementation, negative tests, NASM parity where applicable, documentation, and CI evidence exist.

## Current baseline

- [x] C17 single-header API and command-line driver.
- [x] Basic x86-64 register operations and control-flow fixups.
- [x] MOV r64, imm64 and selected immediate ALU forms.
- [x] DB/DQ inline data.
- [x] Minimal Linux x86-64 ELF writer.
- [x] W^X JIT memory allocation.
- [x] FNV-1a mnemonic constants and mathematical checks.
- [x] Examples for arithmetic, branches, loops, calls, stack operations, syscalls, data, and relative fixups.
- [x] Documentation for language, parser, encoding, ELF/JIT, API, testing, and N++ integration.

## 0.2 — Memory operands and encoder correctness

- [x] Typed memory operand representation (internal encoder structure).
- [x] ModR/M and SIB emission for MOV memory forms and LEA.
- [x] Base-only, base+disp, base+index*scale+disp, index-only, and no-base disp32 forms.
- [x] REX.R/REX.X/REX.B edge cases, including R12 index and RSP rejection.
- [x] RBP/R13 zero-displacement special cases.
- [x] MOV register/memory load and store forms.
- [x] LEA for supported effective addresses.
- [ ] NASM byte matrix for all legal edge cases and negative tests for invalid operands (added; CI parity still pending).

## 0.3 — Parser, object model, and ELF validation

- [ ] Lexer and typed operand AST separated from encoding.
- [ ] Bounded dynamic vectors for labels and fixups.
- [ ] Structured diagnostics with source spans and stable error codes.
- [ ] ELF header/program-header validation and overflow-safe layout.
- [ ] Separate code/data segments and read-only data support.
- [ ] Relocatable object output only after symbol and relocation model is specified.
- [ ] ELF inspection tests with readelf/llvm-readobj.

## 0.4 — Tooling and integration

- [ ] Reproducible benchmark corpus and compiler/CPU metadata.
- [ ] NASM comparison matrix across all implemented instruction forms.
- [ ] Disassembly smoke checks.
- [ ] Versioned C ABI and stable library packaging.
- [ ] Optional N++ LLVM FFI adapter, pinned to a tested EasyASM version.
- [ ] Direct N++ Native integration only after PE/ELF image, relocation, and ABI parity is proven.

## Non-goals for the early releases

- Claiming full NASM compatibility.
- Executing untrusted code in a sandbox (W^X is not a sandbox).
- Replacing the N++ Native backend before parity exists.
- Advertising Windows/macOS JIT support while the implementation is Linux-only.
- Publishing speedup claims without reproducible measurements.
