; Linux write(1, message, length), then exit(0).
mov rax, 1
mov rdi, 1
lea rsi, [rel message]
mov rdx, 22
syscall
mov rax, 60
mov rdi, 0
syscall
message:
db "EasyASM says hello!
"
