#include "tinyasm.h"

#include <stdio.h>
#include <string.h>

int main(void) {
    static const unsigned char expected[] = {
        0x48, 0xB8, 42, 0, 0, 0, 0, 0, 0, 0, 0xC3
    };
    const char source[] = "mov rax, 42\nret\n";
    tasm_result result = {0};

    if (tasm_api_version() != TASM_API_VERSION) {
        fprintf(stderr, "API version mismatch: got %u, expected %u\n",
                tasm_api_version(), TASM_API_VERSION);
        return 1;
    }

    if (!tasm_assemble(source, &result)) {
        fprintf(stderr, "API assembly failed on line %u: %s\n",
                result.error_line, result.error);
        tasm_result_free(&result);
        return 1;
    }

    if (result.size != sizeof expected ||
        memcmp(result.data, expected, sizeof expected) != 0) {
        fprintf(stderr, "API output mismatch: got %zu bytes, expected %zu\n",
                result.size, sizeof expected);
        tasm_result_free(&result);
        return 1;
    }

    tasm_result_free(&result);
    puts("EasyASM C API version and assembly verified");
    return 0;
}
