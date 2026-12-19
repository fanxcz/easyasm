; Sum integers 1 through 10. Result: 55 in RAX.
mov rax, 0
mov rbx, 1
again:
add rax, rbx
add rbx, 1
cmp rbx, 11
jl again
ret
