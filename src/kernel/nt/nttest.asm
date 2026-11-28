; Direct ABI checks and actual PE IAT resolution of a HAL export.
nt_selftest:
 push dword nt_ascii
 push dword nt_string
 call RtlInitAnsiString
 cmp dword [nt_string],0x00040003
 jne .bad
 cmp dword [nt_string+4],nt_ascii
 jne .bad
 push dword nt_wide
 push dword nt_string
 call RtlInitUnicodeString
 cmp dword [nt_string],0x00060004
 jne .bad
 push dword 4
 push dword nt_other
 push dword nt_ascii
 call RtlCompareMemory
 cmp eax,2
 jne .bad
 push dword 0
 call ZwClose
 cmp eax,0xc0000008
 jne .bad
 push dword 0x54534554
 push dword 32
 push dword 0
 call ExAllocatePoolWithTag
 test eax,eax
 jz .bad
 push eax
 call ExFreePool
 jc .bad
 push dword nt_ticks
 call KeQueryTickCount
 mov eax,[nt_ticks]
 cmp eax,[timer_ticks]
 ja .bad
 ; Reuse fixture, replacing its single imported name and module in RAM.
 ; Existing code passes DWORD at file+400 to stdcall READ_PORT_UCHAR.
 mov dword [PE_FILE+0x400],0x21
 mov dword [PE_FILE+0x42c],0x2160
 mov dword [PE_FILE+0x448],0x2140
 mov dword [PE_FILE+0x450],0x2140
 mov edi,PE_FILE+0x540
 xor eax,eax
 stosw
 mov esi,nt_name_READ_PORT_UCHAR
.copy_name:
 lodsb
 stosb
 test al,al
 jnz .copy_name
 mov edi,PE_FILE+0x560
 mov esi,nt_hal_name
.copy_module:
 lodsb
 stosb
 test al,al
 jnz .copy_module
 mov esi,PE_FILE
 mov ecx,[pe_test_len]
 call pe_load
 jc .bad
 call eax
 mov ebx,eax
 push dword 0x21
 call READ_PORT_UCHAR
 cmp eax,ebx
 jne .unload_bad
 call pe_unload
 jc .bad
 call heap_validate
 jc .bad
 mov esi,nt_ok
 call debug_string
 clc
 ret
.unload_bad:
 call pe_unload
.bad:
 mov esi,nt_error
 call debug_string
 stc
 ret
nt_ascii db 'abc',0
nt_other db 'abx',0
nt_wide dw 'a','b',0
nt_string dq 0
nt_ticks dq 0
nt_ok db 'NT SELFTEST OK',10,0
nt_error db 'NT SELFTEST ERROR',10,0
