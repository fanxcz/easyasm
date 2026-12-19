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

    {
        const char object_source[] =
            ".global entry\n"
            ".extern external_fn\n"
            "entry:\n"
            "    call external_fn\n";
        tasm_result object_result = {0};
        if (!tasm_assemble_object(object_source, &object_result)) {
            fprintf(stderr, "API object assembly failed on line %u: %s\n",
                    object_result.error_line, object_result.error);
            tasm_result_free(&object_result);
            return 1;
        }
        if (!object_result.object ||
            object_result.object->symbol_count != 1 ||
            object_result.object->relocation_count != 1 ||
            strcmp(object_result.object->symbols[0].name, "entry") != 0 ||
            strcmp(object_result.object->relocations[0].name, "external_fn") != 0) {
            fprintf(stderr, "API v3 object metadata mismatch\n");
            tasm_result_free(&object_result);
            return 1;
        }
        tasm_result_free(&object_result);
    }

    puts("EasyASM C API v3, assembly and object metadata verified");
    return 0;
}
