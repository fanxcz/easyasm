#define _GNU_SOURCE
#define TASM_IMPLEMENTATION
#include "tinyasm.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>

typedef uint64_t (*jit_function)(void);
_Static_assert(sizeof(jit_function) == sizeof(void *),
               "x86-64 Linux function and data pointers must have equal size");

/* Generated machine code has no Clang function-type metadata. */
#if defined(__clang__)
__attribute__((no_sanitize("function")))
#endif
static uint64_t invoke_jit(jit_function function) {
    return function();
}

int main(void) {
    const char source[] = "mov rax, 42\nret\n";
    tasm_result result;
    void *memory;
    uint64_t value;
    jit_function function;
    if (!tasm_assemble(source, &result)) {
        fprintf(stderr, "assemble: %s\n", result.error);
        return 1;
    }
    memory = tasm_jit_alloc(&result);
    if (!memory) {
        perror("tasm_jit_alloc");
        tasm_result_free(&result);
        return 1;
    }
    memcpy(&function, &memory, sizeof function);
    value = invoke_jit(function);
    tasm_jit_free(memory, result.size);
    tasm_result_free(&result);
    if (value != 42) {
        fprintf(stderr, "JIT returned %llu, expected 42\n", (unsigned long long)value);
        return 1;
    }
    puts("W^X JIT execution passed");
    return 0;
}
