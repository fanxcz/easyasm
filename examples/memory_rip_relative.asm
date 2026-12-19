; RIP-relative loads, stores, and LEA.
lea rsi, [rel message]
mov rax, [rel value]
mov [rel value], rax
ret
message:
db "RIP-relative data", 0
value:
dq 42
