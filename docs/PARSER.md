# Parser and Diagnostics

## Current parser

The current parser is a compact line-oriented parser in `tinyasm.h`. It reads one instruction or label per source line, skips spaces and tabs, accepts `;` and `#` comments, and resolves relative label fixups after parsing.

Diagnostics include a source line and a short error message. The implementation is intentionally small, but its parser is not yet a complete token-stream parser or stable public AST.

## Source rules

- UTF-8 input is accepted as bytes; identifiers are ASCII.
- Mnemonics and register names are currently expected in lowercase.
- Labels are case-sensitive and use letters, digits, underscore, and dot.
- One instruction or label is expected per line.
- Commas separate operands.
- Numeric literals use C-style base prefixes accepted by `strtoll(..., 0)`.
- `;` and `#` start comments outside quoted data strings.

## Fixups

Branch instructions emit a 32-bit placeholder and record a symbol reference. After parsing, the assembler searches the label table and writes a signed relative displacement from the end of the displacement field.

A robust future parser should replace fixed-size tables with bounded dynamic vectors, separate lexing from parsing, build typed operands, and perform explicit validation before encoding.

## Error handling requirements

- Do not silently reinterpret unknown registers or mnemonics.
- Report the original source line for unresolved labels.
- Reject out-of-range immediates and displacements.
- Reject duplicate labels.
- Reject malformed brackets, missing commas, extra tokens, and unsupported operand combinations.
- Keep output empty or discard it after a failed assembly operation.
