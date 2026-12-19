; Exercise sign-extended imm8 and imm32 encodings.
mov rax, 1
add rax, 127
sub rax, -128
xor rax, 256
and rax, 0x7FFFFFFF
cmp rax, 42
ret
