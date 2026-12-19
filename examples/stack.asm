; Save and restore callee-saved registers in a small leaf routine.
; Demonstrates the instruction encodings only; ABI policy is the caller's job.
mov rax, 42
push rbx
mov rbx, rax
mov rax, 0
mov rax, rbx
pop rbx
ret
