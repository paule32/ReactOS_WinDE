/* Standalone PE32 fixture, no imports, no CRT. Assembled on the host. */
.intel_syntax noprefix
.code32
.text
.globl _dos_entry
_dos_entry:
#ifdef DOS_TSR288
    mov eax,0x2560
    lea edx,[handler]
    int 0x21
    jc fail
    mov eax,0x3560
    int 0x21
    jc fail
    lea eax,[handler]
    cmp ebx,eax
    jne fail
    mov eax,0x0900
    lea edx,[resident_message]
    int 0x21
    jc fail
    mov eax,0x3100
    xor edx,edx
    int 0x21
    jmp fail
handler:
    /* stdcall, first argument EAX from the interrupt caller. */
    mov eax,[esp+4]
    add eax,42
    clc
    ret 28
#else
    mov eax,0x0900
    lea edx,[hello]
    int 0x21
    jc fail
    mov eax,0x4800
    mov ebx,256
    int 0x21
    jc fail
    mov edi,eax
    mov dword ptr [edi],0x12345678
    mov ebx,edi
    mov eax,0x4900
    int 0x21
    jc fail
    mov eax,0x2561
    lea edx,[local_handler]
    int 0x21
    jc fail
    mov eax,0x3561
    int 0x21
    jc fail
    lea eax,[local_handler]
    cmp ebx,eax
    jne fail
    mov eax,7
    int 0x61
    jc fail
    cmp eax,49
    jne fail
    mov eax,0x2561
    xor edx,edx
    int 0x21
    jc fail
    mov eax,0x3c00
    xor ecx,ecx
    lea edx,[filename]
    int 0x21
    jc diskfail
    mov ebx,eax
    mov eax,0x4000
    mov ecx,4
    lea edx,[content]
    int 0x21
    jc closefail
    cmp eax,4
    jne closefail
    mov eax,0x3e00
    int 0x21
    jc fail
    mov eax,0x3d00
    lea edx,[filename]
    int 0x21
    jc fail
    mov ebx,eax
    mov eax,0x3f00
    mov ecx,4
    lea edx,[readback]
    int 0x21
    jc closefail
    cmp eax,4
    jne closefail
    cmp dword ptr [readback],0x45444552
    jne closefail
    mov eax,0x3e00
    int 0x21
    jc fail
    mov eax,0x0900
    lea edx,[passed]
    int 0x21
    xor eax,eax
    ret
closefail:
    mov eax,0x3e00
    int 0x21
    jmp fail
diskfail:
    mov eax,0x0900
    lea edx,[disk_message]
    int 0x21
    mov eax,2
    ret
local_handler:
    mov eax,[esp+4]
    add eax,42
    clc
    ret 28
#endif
fail:
    mov eax,0x0900
    lea edx,[failed]
    int 0x21
    mov eax,1
    ret
.data
#ifdef DOS_TSR288
resident_message: .asciz "TSR21 installed on INT 60h.\r\n$"
#else
hello: .asciz "DOS21: memory, local vector and file test.\r\n$"
filename: .asciz "C:\\DOS21TST.TXT"
content: .ascii "REDE"
readback: .long 0
passed: .asciz "DOS21 tests OK.\r\n$"
disk_message: .asciz "DOS21: C: must contain a writable FAT32 volume.\r\n$"
#endif
failed: .asciz "DOS21 test failed.\r\n$"
