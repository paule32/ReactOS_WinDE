bits 32
org 0x60021000
; Imports from NTDLL.DLL, fixed IAT slots (make_user20.py).
GetStdHandle:
 cmp dword [esp+4],-11
 jne .bad
 mov eax,1
 ret 4
.bad:
 mov eax,-1
 ret 4
 times 0x40-($-$$) db 0x90

WriteFile:
 push ebp
 mov ebp,esp
 cmp dword [ebp+8],1
 jne .bad
 cmp dword [ebp+24],0
 jne .bad
 push dword [ebp+20]
 push dword [ebp+16]
 push dword [ebp+12]
 call [dword 0x60021280]
 test eax,eax
 setz al
 movzx eax,al
 pop ebp
 ret 20
.bad:
 xor eax,eax
 pop ebp
 ret 20
 times 0x80-($-$$) db 0x90

GetTickCount:
 push byte 0
 mov eax,esp
 push eax
 call [dword 0x60021284]
 test eax,eax
 jnz .bad
 pop eax
 imul eax,eax,10
 ret
.bad:
 add esp,4
 xor eax,eax
 ret
 times 0xc0-($-$$) db 0x90

ExitProcess:
 push dword [esp+4]
 call [dword 0x60021288]
 ud2
 times 0x100-($-$$) db 0x90
