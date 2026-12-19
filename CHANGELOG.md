# Changelog

## [0.1.0-dev.1] - 2026-12-19

### Added
- C17 assembler library with static and shared builds.
- x86-64 register, immediate, ModR/M and SIB encoders for the documented instruction subset.
- Local labels, rel32 branches/calls and relocatable ELF64 object output.
- Linux x86-64 ELF executable writer and W^X JIT allocation.
- Versioned C API and adapter tests.
- Unsigned div r64, byte stores through movb byte [mem], al|cl|dl|bl, and zero-extending movzx r64, byte [mem].
- Byte-level regression coverage for the new instruction forms.

### Scope
This is an early development release, not a NASM replacement. The documented instruction set and single .text section object model are intentionally limited. Consult docs/LANGUAGE.md, docs/ENCODING.md, and docs/ROADMAP.md before depending on an instruction or relocation form.
