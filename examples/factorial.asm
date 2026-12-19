; Iterative factorial: 5! = 120 in RBX.
mov rax, 5
mov rbx, 1
loop:
cmp rax, 1
jle done
imul rbx, rax
sub rax, 1
jmp loop
done:
mov rax, rbx
ret
