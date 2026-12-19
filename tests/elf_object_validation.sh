#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
cd "$ROOT"
command -v readelf >/dev/null 2>&1 || { echo "readelf required" >&2; exit 77; }
command -v ld >/dev/null 2>&1 || { echo "ld required" >&2; exit 77; }
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT HUP INT TERM

./tasm --object examples/hello_world.asm "$tmp/hello.o"
readelf -hW "$tmp/hello.o" >"$tmp/header.txt"
readelf -SW "$tmp/hello.o" >"$tmp/sections.txt"
readelf -sW "$tmp/hello.o" >"$tmp/symbols.txt"
grep -Eq 'Type:[[:space:]]+REL \(Relocatable file\)' "$tmp/header.txt"
grep -Eq 'Machine:[[:space:]]+Advanced Micro Devices X86-64' "$tmp/header.txt"
grep -Eq '\.text[[:space:]]+PROGBITS' "$tmp/sections.txt"
grep -Eq '\.symtab[[:space:]]+SYMTAB' "$tmp/sections.txt"
grep -Eq '\.strtab[[:space:]]+STRTAB' "$tmp/sections.txt"
grep -Eq '[[:space:]]_start$' "$tmp/symbols.txt"

ld -o "$tmp/hello" "$tmp/hello.o"
"$tmp/hello" >"$tmp/output.txt"
printf 'Hello from tinyasm!\n' >"$tmp/expected.txt"
cmp "$tmp/expected.txt" "$tmp/output.txt"

echo "ELF64 ET_REL sections, _start symbol, linker and execution verified"
