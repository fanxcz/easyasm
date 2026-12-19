# x86-64 Encoding Notes

This document describes the encoder's supported 64-bit register and memory forms. It is not a replacement for the Intel or AMD architecture manuals. It is not a replacement for the Intel or AMD architecture manuals.

## Instruction layout

A legacy x86-64 instruction may contain prefixes, an opcode, a ModR/M byte, an optional SIB byte, displacement bytes, and immediate bytes. Not every instruction uses every field. The order matters: displacement bytes follow ModR/M/SIB, and immediate bytes follow the addressing bytes.

## REX prefix

The REX prefix has the bit layout `0100WRXB`:

| Bit | Meaning |
|---|---|
| W | Select 64-bit operand size for applicable instructions |
| R | Extends the ModR/M reg field |
| X | Extends the SIB index field |
| B | Extends the ModR/M r/m or SIB base field |

A REX prefix is not always needed. Emitting a redundant REX prefix is generally valid for many instructions, but byte-for-byte comparisons with NASM require matching the chosen canonical encoding.

## ModR/M

The byte is divided into `mod:2`, `reg:3`, and `r/m:3`. With `mod=11b`, the r/m field identifies a register. Other mod values encode memory forms and may require a displacement or SIB byte.

## SIB

The SIB byte is divided into `scale:2`, `index:3`, and `base:3`.

| Scale bits | Multiplier |
|---|---:|
| 00 | 1 |
| 01 | 2 |
| 10 | 4 |
| 11 | 8 |

The current encoder supports ModR/M + SIB for MOV loads/stores and LEA effective addresses. Special cases handled by the memory encoder include:
- An r/m low field of 100b in a memory form introduces SIB.
- RSP cannot be represented as an index with REX.X=0; R12 is valid with REX.X=1.
- RBP/R13 with no displacement require an encoded zero displacement.
- A SIB base field of 101b with mod=00b means no base and requires disp32.
- An r/m field of 101b with mod=00b is RIP-relative in 64-bit address mode.

## Displacements

For ordinary base addressing, the encoder should choose the shortest legal representation:
- no displacement when possible;
- signed disp8 when the value fits;
- signed disp32 otherwise.

The RBP/R13 special case must not be confused with a normal no-displacement base form.

## Immediate operands

Immediate widths are instruction-specific. For example, many 64-bit ALU operations use a sign-extended imm8 or imm32; they do not accept an arbitrary imm64. MOV r64, imm64 has a distinct encoding family.

## Testing strategy

Every encoder form should have:
1. a hand-checked expected-byte test for important edge cases;
2. a NASM comparison test where NASM is available;
3. a boundary test for displacement and immediate ranges;
4. an execution test only when the generated program is safe and deterministic.

The NASM comparison suite covers base+disp, extended base registers, base+index*scale+disp, index-only, no-base disp32, RBP/R13 zero displacement, RSP base, R12 index, RIP-relative MOV/LEA, and stores. The invalid-operand test covers RSP as index, invalid scales, excess registers, out-of-range displacements, unknown registers, and malformed RIP-relative forms. All four scale values and signed displacement boundaries should continue to be expanded in the test matrix.

## Authoritative references

- Intel 64 and IA-32 Architectures Software Developer's Manual, Volume 2, sections 2.1.3–2.1.5.
- AMD64 Architecture Programmer's Manual, Volume 3, instruction encoding and addressing sections.
- [OSDev x86-64 instruction encoding overview](https://wiki.osdev.org/X86_Instruction_Encoding).

Always use the instruction-specific opcode entry for the exact operand form; a valid ModR/M/SIB layout alone does not make an instruction encoding valid.


## Additional scalar forms (current development)

- `div r64`: unsigned RDX:RAX divided by the operand, quotient in RAX and remainder in RDX. The caller must initialize RDX as required by the dividend width.
- `movb byte [mem], al|cl|dl|bl`: byte store for the four legacy low-byte registers. Extended byte stores and high-byte registers are not implemented.
- `movzx r64, byte [mem]`: zero-extend a byte memory operand into a 64-bit GPR. The current implementation does not accept a RIP-relative MOVZX operand.

Each form has a hand-checked byte test. The complete NASM comparison matrix remains a release gate.
