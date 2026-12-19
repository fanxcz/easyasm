#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
command -v nasm >/dev/null 2>&1 || { echo "nasm required"; exit 77; }
make tasm
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
cat >"$tmp/t.asm" <<'ASM'
mov rax, 0x1122334455667788
mov r9, rax
add r9, rax
sub r9, rax
xor r9, rax
push r12
pop r12
ret
ASM
cat >"$tmp/dump.c" <<'C'
#define TASM_IMPLEMENTATION
#include "tinyasm.h"
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){FILE*f;long n;char*s;tasm_result r;if(c!=2)return 2;f=fopen(v[1],"rb");if(!f)return 2;fseek(f,0,2);n=ftell(f);rewind(f);s=malloc((size_t)n+1);fread(s,1,(size_t)n,f);s[n]=0;fclose(f);if(!tasm_assemble(s,&r)){fprintf(stderr,"%u: %s\n",r.error_line,r.error);return 1;}fwrite(r.data,1,r.size,stdout);tasm_result_free(&r);free(s);return 0;}
C
gcc -D_GNU_SOURCE -O2 -Wall -Wextra -std=c17 -I. "$tmp/dump.c" -o "$tmp/dump"
"$tmp/dump" "$tmp/t.asm" >"$tmp/a.bin"
printf "bits 64\n" >"$tmp/nasm.asm"
cat "$tmp/t.asm" >>"$tmp/nasm.asm"
nasm -f bin "$tmp/nasm.asm" -o "$tmp/b.bin"
cmp "$tmp/a.bin" "$tmp/b.bin"
echo "register-instruction byte verification passed"
./tasm examples/hello_world.asm "$tmp/hello"
actual="$("$tmp/hello")"
[ "$actual" = "Hello from tinyasm!" ] || { echo "hello-world execution failed: $actual" >&2; exit 1; }
echo "ELF hello-world execution passed"
