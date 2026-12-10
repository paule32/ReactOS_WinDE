bits 32
org 0x60001000
 db 0xa1,0x00,0x00,0x01,0x00
 db 0xc6,0x05,0x00,0x10,0x00,0x60,0x00
 sub esp,8
 mov edi,esp
 push edi
 call NtQueryInformationProcess
 test eax,eax
 jnz bad
 mov eax,[edi]
 cmp eax,1
 jb bad
 cmp eax,2
 ja bad
 cmp eax,[edi+4]
 jne bad
 push dword 0x10000
 call NtQueryInformationProcess
 cmp eax,0xc000000d
 jne bad
 push byte -1
 call NtClose
 cmp eax,0xc0000008
 jne bad
 mov eax,99
 int 0x2e
 cmp eax,0xc000001c
 jne bad
 push edi
 call NtQueryTickCount
 test eax,eax
 jnz bad
 push edi
 push byte 4
 push dword 0x10000
 call NtWriteFile
 cmp eax,0xc000000d
 jne bad
 push edi
 push byte message_end-message
 push dword message
 call NtWriteFile
 test eax,eax
 jnz bad
 cmp dword [edi],message_end-message
 jne bad
 add esp,8
 push byte 42
 call NtTerminateProcess

bad:
 push byte 1
 call NtTerminateProcess
%include "ntdll.asm"
message db 'Hello from Ring 3!',10

message_end:
