# N++ integration

EasyASM and N++ are separate projects with complementary roles.

- **N++** remains the high-level language and owns parsing, type checking, optimization, runtime semantics, and target selection.
- **EasyASM** is a small standalone x86-64 assembler and byte-code emission library for explicit low-level routines.
- N++'s current Native backend already has an x86-64 emitter in `src/compiler/backend/native/x64_emitter.hpp`. EasyASM must not silently replace it: the two emitters have different responsibilities and output models.

## Supported integration boundary

The stable integration point is the EasyASM C API:

```c
int tasm_assemble(const char *source, tasm_result *result);
void tasm_result_free(tasm_result *result);
void *tasm_jit_alloc(const tasm_result *result);
void tasm_jit_free(void *memory, size_t code_size);
int tasm_write_elf64(const char *path, const tasm_result *result);
```

An N++ host application can call this API through a C-compatible FFI wrapper when built with the LLVM backend and linked against the EasyASM library. The API returns raw machine-code bytes; it does not convert arbitrary N++ AST nodes into assembly and does not provide an N++ language intrinsic.

## Planned direct compiler integration

A future N++ adapter should implement a narrow interface:

1. N++ semantic analysis marks an explicitly unsafe assembly block.
2. The compiler passes the block's text and declared inputs/outputs to the adapter.
3. EasyASM parses and encodes the block.
4. The N++ backend validates ABI, register clobbers, stack alignment, and relocations.
5. The backend links the emitted bytes into the target image.

This requires an explicit N++ language/API design and tests for both Windows x64 and System V AMD64 calling conventions. Until that work lands, do not claim that `asm { ... }` is a supported N++ syntax.

## Why the native emitter is not replaced yet

N++ currently emits Windows PE and Linux ELF from a typed AST and has its own image/fixup model. EasyASM currently assembles explicit source text and writes Linux ELF64. Replacing the N++ emitter before matching its relocation, ABI, PE, and runtime requirements would regress working N++ targets.

## Build relationship

Build EasyASM independently with `make`. Build N++ using its own CMake presets and workflows. A future CI integration job can build both repositories and run an interoperability fixture; it must not make the N++ build depend on an unpinned external binary.

## Example workflow today

The supported N++ to EasyASM boundary is currently a host-side C API call. The N++ compiler's `extern "C"` declarations are LLVM-path-only; the built-in Native backend explicitly rejects `extern`. Therefore a program like `examples/ffi.npp` demonstrates ordinary C ABI FFI, not an EasyASM integration. Do not present it as an assembler feature.

A safe experimental host workflow is:

1. Assemble a trusted `.asm` file with the EasyASM CLI or call `tasm_assemble` from a C/C++ host.
2. Validate the output and decide whether it is an ELF executable or an in-process JIT routine.
3. If embedding in an N++ application, expose a narrow C ABI wrapper and call it through an N++ LLVM FFI declaration only after the wrapper's ABI and platform are tested.
4. Keep ownership, error propagation, register clobbers, stack alignment, and executable-memory lifetime explicit.

This is not a direct `.npp` assembler pipeline and does not permit `.asm` code to be imported by `npp build`.
