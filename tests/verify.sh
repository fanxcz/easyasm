#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
command -v nasm >/dev/null 2>&1 || { echo "nasm required"; exit 77; }
make tasm
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

cat >"$tmp/t.asm" <<'ASM'
mov rax, 0x1122334455667788
mov r9, rax
add r9, rax
add r9, 7
sub r9, -9
xor r9, 0x1234
and r9, 255
or r9, 1
cmp r9, 42
imul r9, 3
mov rax, [rbx + 8]
mov [rbx + 8], rax
mov r10, [r12]
mov r11, [r13]
mov rax, [rbp]
mov rax, [rsp + 8]
mov rax, [rbx + r12*2]
mov rax, [rbx + rcx*1]
mov rax, [rbx - 128]
mov rax, [rbx + 127]
mov rax, [rbx + 128]
mov rax, [rbx - 129]
mov rax, [rbx + rcx*4 - 16]
mov rax, [rcx*4 + 0x1000]
mov rax, [r12 + r9*8 + 127]
mov [r12 + r9*8 + 127], r10
lea r10, [rax + rdx*2 + 32]
mov rax, [rel message]
mov [rel message], rax
push r12
pop r12
ret
message:
db 0
ASM

cat >"$tmp/dump.c" <<'C'
#define TASM_IMPLEMENTATION
#include "tinyasm.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    FILE *file;
    long length;
    char *source;
    tasm_result result;
    if (argc != 2) return 2;
    file = fopen(argv[1], "rb");
    if (!file) return 2;
    if (fseek(file, 0, SEEK_END) != 0 || (length = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET) != 0) return 2;
    source = (char *)malloc((size_t)length + 1);
    if (!source) return 2;
    if (fread(source, 1, (size_t)length, file) != (size_t)length) return 2;
    source[length] = 0;
    fclose(file);
    if (!tasm_assemble(source, &result)) {
        fprintf(stderr, "%u: %s\n", result.error_line, result.error);
        free(source);
        return 1;
    }
    if (fwrite(result.data, 1, result.size, stdout) != result.size) return 2;
    tasm_result_free(&result);
    free(source);
    return 0;
}
C

${CC:-cc} -D_GNU_SOURCE -O2 -Wall -Wextra -std=c17 -I. "$tmp/dump.c" -o "$tmp/dump"
"$tmp/dump" "$tmp/t.asm" >"$tmp/easyasm.bin"
printf "bits 64\n" >"$tmp/nasm.asm"
cat "$tmp/t.asm" >>"$tmp/nasm.asm"
nasm -f bin "$tmp/nasm.asm" -o "$tmp/nasm.bin"
cmp "$tmp/easyasm.bin" "$tmp/nasm.bin"
echo "NASM byte-equivalence tests passed"

./tasm examples/hello_world.asm "$tmp/hello"
actual="$("$tmp/hello")"
[ "$actual" = "Hello from tinyasm!" ] || {
    echo "ELF hello-world execution failed: $actual" >&2
    exit 1
}
echo "ELF hello-world execution passed"
