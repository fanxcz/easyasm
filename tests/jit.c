#define _GNU_SOURCE
#define TASM_IMPLEMENTATION
#include "tinyasm.h"
#include <stdio.h>
#include <stdint.h>

typedef uint64_t (*jit_function)(void);

int main(void) {
    const char source[] = "mov rax, 42\nret\n";
    tasm_result result;
    void *memory;
    uint64_t value;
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
    value = ((jit_function)memory)();
    tasm_jit_free(memory, result.size);
    tasm_result_free(&result);
    if (value != 42) {
        fprintf(stderr, "JIT returned %llu, expected 42\n", (unsigned long long)value);
        return 1;
    }
    puts("W^X JIT execution passed");
    return 0;
}
