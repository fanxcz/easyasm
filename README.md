# EasyASM

A small C17 assembler for Linux x86-64, designed as a readable systems-programming project. The public API is declared in `tinyasm.h`, implemented in `tinyasm_impl.c`, and exposed through static/shared libraries; `main.c` provides the command-line driver.

> **Status: early development / not yet v0.2-complete.** The current code is a working foundation, not a production-ready NASM replacement. See the feature matrix below before relying on it.

## Documentation and examples

[Changelog](CHANGELOG.md) · [Releases](https://github.com/fanxcz/easyasm/releases)

- [Approved architecture and target roadmap](docs/ARCHITECTURE.md)

- [Examples catalog](examples/README.md)
- [Installation and build guide](docs/INSTALL.md)
- [Language reference](docs/LANGUAGE.md)
- [Parser and diagnostics](docs/PARSER.md)
- [x86-64 encoding notes](docs/ENCODING.md)
- [ELF64 and JIT model](docs/ELF64.md)
- [Testing and benchmarks](docs/TESTING.md)
- [N++ integration contract](docs/NPP_INTEGRATION.md)
- [C API reference](docs/API.md)
- [Development roadmap](docs/ROADMAP.md)

## Build and run

Requirements: Linux x86-64 or WSL2, GCC or Clang, GNU Make. NASM is needed only for the independent byte-comparison test.

```sh
make all
./tasm examples/hello_world.asm hello
./hello
./tasm --object examples/hello_world.asm hello.o
ld -o hello-from-object hello.o
./hello-from-object
make test
make bench
```

The assembler itself does not invoke NASM, `ld`, or libc to create the output executable. The CLI and library use the C runtime for file I/O and memory management. The generated ELF is a static `ET_EXEC` with a single load segment and Linux syscalls in user code.

## Implemented today

- Static (`libtinyasm.a`) and shared (`libtinyasm.so`) C17 libraries built from `tinyasm_impl.c`.
- C17 library API: `tasm_api_version`, `tasm_assemble`, `tasm_result_free`, `tasm_jit_alloc`, `tasm_jit_free`, `tasm_write_elf64`.
- 16 64-bit general-purpose register names.
- Register-register `mov`, `add`, `sub`, `xor`, `and`, `or`, `cmp`, and two-operand `imul` encodings.
- `mov r64, imm64`; immediate `add`, `sub`, `xor`, `and`, `or`, `cmp`, and `imul`; `push` / `pop`; `ret`; `syscall`; `nop`.
- `div r64` for unsigned division, `movb byte [mem], al|cl|dl|bl`, and `movzx r64, byte [mem]` for zero-extending byte loads.
- `jmp`, `call`, `je`, `jne`, `jg`, `jl`, `jge`, `jle` with rel32 fixups.
- `db` byte/string data and `dq` integer data.
- Labels, duplicate-label detection, unresolved-label diagnostics, and line numbers.
- `mov` register/memory loads and stores for supported 64-bit addressing forms.
- `lea` with base/index/scale/displacement and RIP-relative labels.
- ModR/M + SIB encoding, disp8/disp32, extended REX.X/REX.B registers.
- Precomputed FNV-1a mnemonic constants with a separate mathematical verification test.
- W^X JIT allocation: map writable, copy bytes, then switch to read/execute; never map pages RWX.
- Basic Linux ELF64 executable writer.

## Remaining work (v0.2 and later)

- `.rodata`/section model and data relocation support beyond inline labels.
- A complete multi-pass parser with a stable AST and structured diagnostics; the current parser is still a compact single-pass implementation.
- Full parser validation for every malformed operand form and a comprehensive NASM-compatible test matrix.
- Source-level section switching, exported source labels, undefined symbols and relocation records remain future work; the current relocatable writer exports only `_start` and `.text`.

## Security notes

Do not assemble or JIT untrusted source. `tasm_jit_alloc` creates executable memory with W^X permissions. The generated ELF runs with the invoking user's permissions and can execute arbitrary syscalls. The CLI does not sandbox generated programs.

## Project layout

- `tinyasm.h` — public declarations and optional implementation (`#define TASM_IMPLEMENTATION` in one translation unit).
- `main.c` — CLI and throughput benchmark.
- `examples/` — assembly examples.
- `tests/` — NASM byte comparison tests.

## License

MIT. See `LICENSE`.
