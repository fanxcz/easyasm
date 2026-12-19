; Local rel32 CALL/JMP fixups and RIP-relative LEA.
call get_value
jmp finish
get_value:
mov rax, 1234
ret
finish:
lea rbx, [rel payload]
ret
payload:
db "relocation target", 0
