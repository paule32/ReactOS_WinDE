; Private, statically linked Win32-shaped stdcall subset for the demo EXE.
; Not a DLL, no loader imports, no Win32 last-error/overlapped support.
GetStdHandle:
 cmp dword [esp+4],-11
 jne .bad
 mov eax,1
 ret 4
.bad:
 mov eax,-1
 ret 4

GetTickCount:
 mov eax,2
 int 0x2e
 imul eax,eax,10
 ret

; BOOL WriteFile(HANDLE, buffer, length, bytesWritten, overlapped)
; stdout only, synchronous, bytesWritten required, read-only code-page source.
WriteFile:
 push ebp
 mov ebp,esp
 push ebx
 cmp dword [ebp+8],1
 jne .bad
 cmp dword [ebp+24],0
 jne .bad
 cmp dword [ebp+20],0
 je .bad
 mov ebx,[ebp+12]
 mov ecx,[ebp+16]
 mov eax,1
 int 0x2e
 test eax,eax
 js .failed_write
 mov edx,[ebp+20]
 mov [edx],eax
 mov eax,1
 jmp .done
.failed_write:
 mov edx,[ebp+20]
 mov dword [edx],0
.bad:
 xor eax,eax
.done:
 pop ebx
 pop ebp
 ret 20

ExitProcess:
 mov ebx,[esp+4]
 mov eax,3
 int 0x2e
 ud2
