; A local call with a relative fixup.
mov rdi, 40
mov rsi, 2
call add_two
ret
add_two:
mov rax, rdi
add rax, rsi
ret
