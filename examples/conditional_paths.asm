; Compare two values and branch to a result block.
mov rax, 12
cmp rax, 7
jg greater
mov rax, 0
jmp finish
greater:
mov rax, 1
finish:
ret
