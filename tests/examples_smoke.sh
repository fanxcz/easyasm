#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
count=0
for source in examples/*.asm; do
    [ -f "$source" ] || continue
    output="$tmp/$(basename "$source" .asm)"
    ./tasm "$source" "$output"
    test -s "$output"
    count=$((count + 1))
done
[ "$count" -ge 8 ]
echo "Assembled $count example programs"
