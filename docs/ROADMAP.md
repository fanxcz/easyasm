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
- [x] Focused byte-equivalence tests for `div r10`, `movb [rsi], dl`, and `movzx rax, byte [rsi + rdx]`.
- [ ] NASM byte matrix for all legal edge cases and negative tests for invalid operands (broader CI parity still pending).

## 0.3 — Parser, object model, and ELF validation

- [ ] Lexer and typed operand AST separated from encoding.
- [ ] Bounded dynamic vectors for labels and fixups.
- [ ] Structured diagnostics with source spans and stable error codes.
- [x] Overflow-safe minimal ELF layout and EINTR-safe complete file writes.
- [x] Independent `readelf` validation of ELF64 header, single RX load segment, entry point, executable mode and runtime output.
- [ ] General ELF header/program-header validation and multi-segment layout.
- [ ] Separate code/data segments and read-only data support.
- [x] ELF64 `ET_REL` writer with `.text`, `.rela.text`, string tables, `.symtab`, and section symbol.
- [x] `.global` / `.extern` declarations, exported labels, and external `R_X86_64_PC32` fixups.
- [x] CLI `--object` mode plus `readelf`, system-linker, and execution tests.
- [ ] Source-level `.data` and arbitrary section switching; additional relocation kinds and symbol types.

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

 
## Approved multi-target product direction

The approved architecture is recorded in [ARCHITECTURE.md](ARCHITECTURE.md):
- CPU roadmap: x86-64 and ARM64/AArch64.
- Syntax: hybrid Intel default plus explicit AT&T mode; NASM compatibility is tested feature-by-feature, not assumed.
- Product UI: native desktop IDE and browser IDE.
- Implementation: C17 assembler core and stable C ABI; C++20 desktop/tooling layer; N++ integrations and examples.
- N++ integration: optional backend adapter; the existing N++ native emitter remains the default until ABI, relocation, PE and ELF parity passes.

### Release sequence and acceptance gates

| Release | Scope | Exit criteria |
|---|---|---|
| 0.1.x | Linux x86-64 baseline | Exact-tag CI, ELF smoke test, checksums, published limitations |
| 0.2 | x86-64 parser/encoder hardening | Complete supported-form NASM matrix, negative tests, sanitizers and fuzzing |
| 0.3 | Sections, symbols and relocations | ELF inspection, relocatable object and linker tests |
| 0.4 | Versioned SDK and tooling | ABI compatibility, library packaging, disassembly interface, reproducible benchmarks |
| 0.5 | N++ x86-64 adapter | Opt-in pinned API, System V ABI and differential execution tests |
| 0.6 | ARM64 | AArch64 encoder, ELF relocations and native/QEMU execution |
| 0.7 | Native and web IDE | Shared language service, diagnostics, completion and safe browser build model |
| 1.0 | Stable platform | Supported targets pass end-to-end CI and reproducible release checks |

Do not mark a release or target complete from documentation alone. Each feature needs code, focused tests and CI evidence.
