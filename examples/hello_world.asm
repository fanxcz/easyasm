; Linux x86-64 hello world via write(1) and exit(60)
mov rax, 1
mov rdi, 1
lea rsi, [rel msg]
mov rdx, 20
syscall
mov rax, 60
mov rdi, 0
syscall
msg:
db "Hello from tinyasm!\n"
