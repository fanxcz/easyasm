CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -std=c17
.PHONY: all test bench clean
all: tasm
tasm: main.c tinyasm.h
	$(CC) $(CFLAGS) -o $@ main.c
test: tasm
	sh tests/verify.sh
bench: tasm
	./tasm --bench
clean:
	rm -f tasm *.o
