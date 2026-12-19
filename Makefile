CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -Wpedantic -std=c17
CLANG_FORMAT ?= clang-format

.PHONY: all test bench format clean

all: tasm

tasm: main.c tinyasm.h
	$(CC) $(CFLAGS) -o $@ main.c

test: tasm
	sh tests/verify.sh

bench: tasm
	./tasm --bench

format:
	$(CLANG_FORMAT) -i main.c tinyasm.h

clean:
	rm -f tasm *.o *.elf
