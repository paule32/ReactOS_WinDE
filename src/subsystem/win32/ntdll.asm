; Private NTDLL-shaped stdcall stubs, statically linked, not XP service IDs.
NtWriteFile:
 push ebx
 mov ebx,[esp+8]
 mov ecx,[esp+12]
 mov edx,[esp+16]
 xor eax,eax
 int 0x2e
 pop ebx
 ret 12

NtQueryTickCount:
 push ebx
 mov ebx,[esp+8]
 mov eax,1
 int 0x2e
 pop ebx
 ret 4

NtTerminateProcess:
 mov ebx,[esp+4]
 mov eax,2
 int 0x2e
 ud2

NtQueryInformationProcess:
 push ebx
 mov ebx,[esp+8]
 mov eax,3
 int 0x2e
 pop ebx
 ret 4

NtClose:
 push ebx
 mov ebx,[esp+8]
 mov eax,4
 int 0x2e
 pop ebx
 ret 4
