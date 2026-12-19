# EasyASM Architecture (Approved)

Status: approved product direction; implementation is incremental. This document records intended scope, not a claim that every target or tool exists today.

## Product decisions
| Area | Decision |
|---|---|
| CPU targets | x86-64 and ARM64 (AArch64) |
| Assembly syntax | Hybrid: Intel-style default plus documented AT&T-compatible mode |
| IDE | Native desktop application and browser-based editor |
| N++ integration | Separately selectable N++ compiler backend |
| Implementation | C17 core and stable C ABI; C++20 desktop/tooling layer; N++ integrations and examples |
| Host/release targets | Linux and Windows first; macOS after target-specific validation |

## Architectural layers
1. Frontend: source manager, lexer, parser, syntax mode, expressions, macros, symbols and diagnostics.
2. Target-neutral representation: typed operands, sections, symbols, fixups and source spans.
3. Target backends: x86-64 encoder and AArch64 encoder, each with independent legality and encoding tests.
4. Object writers: ELF64 first; PE/COFF next; Mach-O only after macOS-specific validation.
5. Linker: symbol resolution, relocation application, section layout and executable image generation.
6. Runtime: optional JIT with W^X transitions and platform-specific executable-memory implementations. W^X is not a sandbox.
7. Interfaces: stable C17 API, CLI, optional C++20 SDK/Studio services and language-server protocol.
8. Integrations: N++ backend adapter consumes a pinned EasyASM C ABI; it must not shell out to the CLI.

## Syntax policy
- Intel syntax is the default and uses destination, source ordering.
- AT&T syntax is opt-in and uses percent-prefixed registers, dollar-prefixed immediates and source-before-destination ordering.
- Both syntaxes normalize into the same typed operands.
- Directives and macros are documented EasyASM features; NASM compatibility is a goal, not a blanket claim.
- Syntax mode is explicit; it is never guessed from ambiguous source.

## Target status
| Target | Current baseline | Promotion gate |
|---|---|---|
| Linux x86-64 | Early assembler, minimal ELF writer and W^X JIT subset | Encoder parity, ELF/object validation and CI |
| Windows x86-64 | Not implemented as native output/JIT target | PE/COFF writer, Windows ABI tests and Windows CI |
| Linux ARM64 | Not implemented | AArch64 encoder, ELF64 AArch64 writer and execution tests |
| macOS ARM64 | Not implemented | Mach-O writer, Apple ABI and packaging validation |
| Browser IDE | Not implemented | Safe WASM frontend or isolated build service; no native JIT in browser |

## N++ integration contract
N++ owns language semantics, type checking, optimization, register allocation policy and program-level ABI decisions. EasyASM owns assembly parsing and target-specific encoding. The adapter receives validated assembly blocks or backend requests, not arbitrary N++ source.

Before enabling the backend by default, require a versioned API, typed requests, symbols and relocations, target triple and ABI selection, explicit clobber/input/output/stack constraints, ELF and PE/COFF integration, and differential tests against the existing N++ native emitter.

The current N++ x86-64 emitter remains the default until these gates pass.

## Release policy
Publish only from an immutable tag after CI for that exact commit is green. Every release includes supported-target declarations, test evidence, checksums and known limitations. Experimental targets remain labelled experimental.