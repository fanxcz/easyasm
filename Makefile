CC ?= gcc
AR ?= ar
CFLAGS ?= -O2 -Wall -Wextra -Wpedantic -std=c17
CLANG_FORMAT ?= clang-format

.PHONY: all lib test bench format clean

all: tasm libtinyasm.a libtinyasm.so

lib: libtinyasm.a libtinyasm.so

tasm: main.c tinyasm.h
	$(CC) $(CFLAGS) -o $@ main.c


tinyasm.o: tinyasm_impl.c tinyasm.h
	$(CC) $(CFLAGS) -c tinyasm_impl.c -o $@

tinyasm.pic.o: tinyasm_impl.c tinyasm.h
	$(CC) $(CFLAGS) -fPIC -fvisibility=hidden -DTASM_BUILD_SHARED -c tinyasm_impl.c -o $@

libtinyasm.a: tinyasm.o
	$(AR) rcs $@ $^

libtinyasm.so: tinyasm.pic.o
	$(CC) -shared -o $@ $^

test: tasm libtinyasm.a libtinyasm.so
	$(CC) $(CFLAGS) -o fnv1a-test tests/fnv1a.c
	./fnv1a-test
	$(CC) $(CFLAGS) -I. -o api-version-test tests/api_version.c libtinyasm.a
	./api-version-test
	$(CC) $(CFLAGS) -DTASM_USE_SHARED -I. -o api-version-shared-test tests/api_version.c -L. -ltinyasm -Wl,-rpath,'$$ORIGIN'
	./api-version-shared-test
	$(CC) $(CFLAGS) -I. -o jit-test tests/jit.c
	./jit-test
	$(CC) $(CFLAGS) -I. -o invalid-operands-test tests/invalid_operands.c
	./invalid-operands-test
	$(CC) $(CFLAGS) -I. -o div-byte-memory-test tests/div_byte_memory.c libtinyasm.a
	./div-byte-memory-test
	sh tests/examples_smoke.sh
	sh tests/verify.sh
	sh tests/elf_validation.sh
	sh tests/elf_object_validation.sh

bench: tasm
	./tasm --bench

format:
	$(CLANG_FORMAT) -i main.c tinyasm.h tinyasm_impl.c

clean:
	rm -f tasm libtinyasm.a libtinyasm.so fnv1a-test api-version-test api-version-shared-test jit-test invalid-operands-test div-byte-memory-test *.o *.elf
