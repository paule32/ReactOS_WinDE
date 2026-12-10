; Private INT 2Eh ABI, not Windows system service numbers.
bits 32
org 0x60001000
 ; Exact faulting instruction lengths checked by the kernel probe handler.
 db 0xa1,0x00,0x00,0x01,0x00
 db 0xc6,0x05,0x00,0x10,0x00,0x60,0x00
 push dword 0x13572468
 pop eax
 cmp eax,0x13572468
 jne bad
 mov eax,1
 mov ebx,0x10000
 mov ecx,4
 int 0x2e
 cmp eax,0xc000000d
 jne bad
 call GetTickCount
 push byte -11
 call GetStdHandle
 cmp eax,1
 jne bad
 push byte 0
 mov edx,esp
 push byte 0
 push edx
 push byte message_end-message
 push dword message
 push eax
 call WriteFile
 pop edx
 cmp eax,1
 jne bad
 cmp edx,message_end-message
 jne bad
 push byte 42
 call ExitProcess

bad:
 push byte 1
 call ExitProcess
%include "kernel32.asm"
message db 'Hello from Ring 3!',10

message_end:
