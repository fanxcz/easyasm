#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
cd "$ROOT"
command -v readelf >/dev/null 2>&1 || { echo "readelf required" >&2; exit 77; }
command -v ld >/dev/null 2>&1 || { echo "ld required" >&2; exit 77; }
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT HUP INT TERM

cat >"$tmp/object_writer.c" <<'C'
#define TASM_IMPLEMENTATION
#include "tinyasm.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    FILE *input;
    long length;
    char *source;
    tasm_result result;
    int ok;
    if (argc != 3) return 2;
    input = fopen(argv[1], "rb");
    if (!input) return 2;
    if (fseek(input, 0, SEEK_END) != 0 ||
        (length = ftell(input)) < 0 ||
        fseek(input, 0, SEEK_SET) != 0) return 2;
    source = (char *)malloc((size_t)length + 1);
    if (!source) return 2;
    if (fread(source, 1, (size_t)length, input) != (size_t)length) return 2;
    source[length] = '\0';
    fclose(input);
    if (!tasm_assemble(source, &result)) {
        fprintf(stderr, "%u: %s\n", result.error_line, result.error);
        free(source);
        return 1;
    }
    ok = tasm_write_elf64_object(argv[2], &result);
    if (!ok) perror(argv[2]);
    tasm_result_free(&result);
    free(source);
    return ok ? 0 : 1;
}
C

\${CC:-cc} -O2 -Wall -Wextra -Wpedantic -std=c17 -I. \
    "$tmp/object_writer.c" -o "$tmp/object-writer"
"$tmp/object-writer" examples/hello_world.asm "$tmp/hello.o"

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
