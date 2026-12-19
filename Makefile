CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -Wpedantic -std=c17
CLANG_FORMAT ?= clang-format

.PHONY: all test bench format clean

all: tasm

tasm: main.c tinyasm.h
	$(CC) $(CFLAGS) -o $@ main.c

test: tasm
	$(CC) $(CFLAGS) -o fnv1a-test tests/fnv1a.c
	./fnv1a-test
	$(CC) $(CFLAGS) -I. -o api-version-test tests/api_version.c
	./api-version-test
	$(CC) $(CFLAGS) -I. -o jit-test tests/jit.c
	./jit-test
	$(CC) $(CFLAGS) -I. -o invalid-operands-test tests/invalid_operands.c
	./invalid-operands-test
	sh tests/examples_smoke.sh
	sh tests/verify.sh

bench: tasm
	./tasm --bench

format:
	$(CLANG_FORMAT) -i main.c tinyasm.h

clean:
	rm -f tasm fnv1a-test api-version-test jit-test invalid-operands-test *.o *.elf
