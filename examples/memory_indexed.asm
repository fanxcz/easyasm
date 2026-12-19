; SIB: base + index * scale + signed displacement.
mov rax, [rbx + rcx*4 - 16]
mov [r12 + r9*8 + 127], r10
lea r11, [rax + rdx*2 + 32]
ret
