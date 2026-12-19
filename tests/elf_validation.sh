#!/bin/sh
set -eu

ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
cd "$ROOT"

command -v readelf >/dev/null 2>&1 || {
    echo "readelf required (install binutils)" >&2
    exit 77
}

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT HUP INT TERM

make tasm
./tasm examples/hello_world.asm "$tmp/hello"

header="$tmp/header.txt"
program_headers="$tmp/program-headers.txt"
readelf -hW "$tmp/hello" >"$header"
readelf -lW "$tmp/hello" >"$program_headers"

grep -Eq 'Class:[[:space:]]+ELF64' "$header"
grep -Eq 'Data:[[:space:]]+2.s complement, little endian' "$header"
grep -Eq 'Type:[[:space:]]+EXEC' "$header"
grep -Eq 'Machine:[[:space:]]+Advanced Micro Devices X86-64' "$header"
grep -Eq 'Entry point address:[[:space:]]+0x401000' "$header"

load_count="$(grep -Ec '^[[:space:]]*LOAD[[:space:]]' "$program_headers")"
[ "$load_count" -eq 1 ] || {
    echo "expected exactly one PT_LOAD segment, got $load_count" >&2
    cat "$program_headers" >&2
    exit 1
}
grep -Eq '^[[:space:]]*LOAD.*R E' "$program_headers"
[ "$(stat -c '%a' "$tmp/hello")" = "755" ]

"$tmp/hello" >"$tmp/stdout"
printf 'Hello from tinyasm!\n' >"$tmp/expected"
cmp "$tmp/expected" "$tmp/stdout"

: >"$tmp/empty.asm"
if ./tasm "$tmp/empty.asm" "$tmp/empty-elf" >/dev/null 2>&1; then
    echo "empty source unexpectedly produced an executable" >&2
    exit 1
fi
[ ! -e "$tmp/empty-elf" ]

echo "ELF64 header, PT_LOAD permissions, entry point, mode, empty-input rejection and execution verified"
