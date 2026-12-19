#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t fnv1a(const char *text) {
    uint32_t hash = UINT32_C(2166136261);
    while (*text) {
        hash ^= (uint8_t)*text++;
        hash *= UINT32_C(16777619);
    }
    return hash;
}

#define CHECK(name, value) do { \
    uint32_t actual = fnv1a(name); \
    if (actual != UINT32_C(value)) { \
        fprintf(stderr, "FNV-1a mismatch for %s: %08x != %08x\\n", name, actual, UINT32_C(value)); \
        return 1; \
    } \
} while (0)

int main(void) {
    CHECK("mov", 0xD19E5C79);
    CHECK("add", 0x3B391274);
    CHECK("sub", 0xDC4E3915);
    CHECK("xor", 0xCC6BDB7E);
    CHECK("and", 0x0F29C2A6);
    CHECK("or", 0x5D342984);
    CHECK("cmp", 0x0A927767);
    CHECK("imul", 0xC40BA802);
    CHECK("lea", 0x3D6AE611);
    CHECK("ret", 0x30F467AC);
    CHECK("syscall", 0xF1D2C19A);
    CHECK("nop", 0x25B1963E);
    CHECK("push", 0x876FFFDD);
    CHECK("pop", 0x51335FD0);
    CHECK("jmp", 0xC3CF89C0);
    CHECK("call", 0xB3F184A9);
    CHECK("je", 0x683F73C8);
    CHECK("jne", 0xC8D64D64);
    CHECK("jg", 0x6A3F76EE);
    CHECK("jl", 0x613F68C3);
    CHECK("jge", 0xCCE79CD1);
    CHECK("jle", 0xBCD1BD52);
    CHECK("db", 0x571CC6C3);
    CHECK("dq", 0x481CAF26);
    CHECK("div", 0xE562AB48);
    CHECK("movb", 0x174AFE81);
    CHECK("movzx", 0xA3D337D3);
    puts("FNV-1a constants verified");
    return 0;
}
