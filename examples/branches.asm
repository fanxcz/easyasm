; Conditional branches and rel32 label fixups.
; Returns 1 when the input is equal to 42, otherwise 0.
mov rax, 42
cmp rax, 42
jne not_equal
mov rax, 1
jmp finished
not_equal:
mov rax, 0
finished:
ret
