bits 32
org 0x60001000
 ; Same exact protection probes as earlier stages.
 db 0xa1,0x00,0x00,0x01,0x00
 db 0xc6,0x05,0x00,0x10,0x00,0x60,0x00
 sub esp,8
 mov edi,esp
 push edi
 call [dword 0x600012a0] ; NtQueryInformationProcess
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
 call [dword 0x600012a0]
 cmp eax,0xc000000d
 jne bad
 push byte -1
 call [dword 0x600012a4] ; NtClose
 cmp eax,0xc0000008
 jne bad
 mov eax,99
 int 0x2e
 cmp eax,0xc000001c
 jne bad
 call [dword 0x60001288] ; GetTickCount
 push edi
 push byte 4
 push dword 0x10000
 call [dword 0x600012a8] ; NtWriteFile, negative pointer test
 cmp eax,0xc000000d
 jne bad
 push byte -11
 call [dword 0x60001280] ; GetStdHandle
 cmp eax,1
 jne bad
 push byte 0
 push edi
 push byte message_end-message
 push dword message
 push eax
 call [dword 0x60001284] ; WriteFile
 cmp eax,1
 jne bad
 cmp dword [edi],message_end-message
 jne bad
 add esp,8
 push byte 42
 call [dword 0x6000128c] ; ExitProcess

bad:
 push byte 1
 call [dword 0x6000128c]
 ud2
message db 'Hello from Ring 3!',10

message_end:
