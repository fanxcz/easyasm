#define _GNU_SOURCE
#define TASM_IMPLEMENTATION
#include "tinyasm.h"
#include <stdio.h>

int main(void) {
    static const char *const invalid[] = {
        "mov rax, [rsp*2]\n",
        "mov rax, [rbx + rcx*3]\n",
        "mov rax, [rbx + rcx + rdx]\n",
        "mov rax, [rbx + 0x100000000]\n",
        "mov rax, [unknown]\n",
        "mov rax, [rel label + 4]\n"
    };
    size_t i;
    for (i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
        tasm_result result;
        if (tasm_assemble(invalid[i], &result)) {
            fprintf(stderr, "invalid operand accepted: %s", invalid[i]);
            tasm_result_free(&result);
            return 1;
        }
    }
    puts("Invalid memory operand tests passed");
    return 0;
}
