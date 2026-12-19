; hello world sample (RIP-relative LEA is planned, not yet implemented)
mov rax, 1
mov rdi, 1
mov rsi, msg
mov rdx, 20
syscall
mov rax, 60
mov rdi, 0
syscall
msg:
db "Hello from tinyasm!\n"
