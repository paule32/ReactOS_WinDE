bits 32
org 0x60011000
; Fixed export slots; private Stage 19 syscall ABI.
NtWriteFile:
 push ebx
 mov ebx,[esp+8]
 mov ecx,[esp+12]
 mov edx,[esp+16]
 xor eax,eax
 int 0x2e
 pop ebx
 ret 12
 times 0x20-($-$$) db 0x90

NtQueryTickCount:
 push ebx
 mov ebx,[esp+8]
 mov eax,1
 int 0x2e
 pop ebx
 ret 4
 times 0x40-($-$$) db 0x90

NtTerminateProcess:
 mov ebx,[esp+4]
 mov eax,2
 int 0x2e
 ud2
 times 0x60-($-$$) db 0x90

NtQueryInformationProcess:
 push ebx
 mov ebx,[esp+8]
 mov eax,3
 int 0x2e
 pop ebx
 ret 4
 times 0x80-($-$$) db 0x90

NtClose:
 push ebx
 mov ebx,[esp+8]
 mov eax,4
 int 0x2e
 pop ebx
 ret 4
 times 0x100-($-$$) db 0x90
