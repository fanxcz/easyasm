#define TASM_IMPLEMENTATION
#include "tinyasm.h"

#include <stdio.h>

int main(void) {
    const unsigned version = tasm_api_version();

    if (version != TASM_API_VERSION) {
        fprintf(stderr, "API version mismatch: got %u, expected %u\n",
                version, TASM_API_VERSION);
        return 1;
    }

    printf("EasyASM C API version %u verified\n", version);
    return 0;
}
