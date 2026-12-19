; Register arithmetic and immediate operands.
; Expected final value in RAX: 42.
mov rax, 20
mov rbx, 22
add rax, rbx
sub rax, 1
add rax, 1
ret
