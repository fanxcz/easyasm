#include "tinyasm.h"

#include <stdio.h>
#include <string.h>

int main(void) {
    static const unsigned char expected[] = {
        0x88, 0x16,       /* movb byte [rsi], dl */
        0x49, 0xf7, 0xf2, /* div r10 */
        0x48, 0x0f, 0xb6, 0x04, 0x16 /* movzx rax, byte [rsi + rdx] */
    };
    tasm_result result;
    memset(&result, 0, sizeof result);
    if (!tasm_assemble("movb byte [rsi], dl\ndiv r10\nmovzx rax, byte [rsi + rdx]\n", &result)) {
        fprintf(stderr, "EasyASM encoding failed: %s\n", result.error);
        return 1;
    }
    const int ok = result.size == sizeof expected &&
        memcmp(result.data, expected, sizeof expected) == 0;
    if (!ok) {
        fprintf(stderr, "unexpected encoding size: %zu\n", result.size);
        for (size_t i = 0; i < result.size; ++i)
            fprintf(stderr, "%02x ", result.data[i]);
        fputc('\n', stderr);
    }
    tasm_result_free(&result);
    if (!ok)
        return 1;
    puts("EasyASM DIV and byte-memory encoding test passed");
    return 0;
}
