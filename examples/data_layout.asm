; Inline byte and 64-bit data directives.
; This example assembles data bytes; it is not an ELF section declaration.
mov rax, 60
mov rdi, 0
syscall
payload:
db "DATA", 10, 0
values:
dq 1, 2, 3, 0x1122334455667788
