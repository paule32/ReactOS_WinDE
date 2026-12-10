; Restricted NT ABI, trusted kernel pointers only. stdcall unless noted.
ExFreePool:
 mov eax,[esp+4]
 call kfree
 ret 4

ZwClose:
 mov eax,[esp+4]
 call ob_close
 jc .bad
 xor eax,eax
 ret 4
.bad:
 mov eax,0xc0000008 ; STATUS_INVALID_HANDLE
 ret 4

ObfDereferenceObject: ; x86 fastcall: ECX, not stack
 mov eax,ecx
 call ob_dereference
 ret
; RtlCompareMemory returns number of matching initial bytes.
RtlCompareMemory:
 push esi
 push edi
 mov esi,[esp+12]
 mov edi,[esp+16]
 mov ecx,[esp+20]
 xor eax,eax
 cld
.loop:
 test ecx,ecx
 jz .done
 cmpsb
 jne .done
 inc eax
 dec ecx
 jmp .loop
.done:
 pop edi
 pop esi
 ret 12
; ANSI_STRING / UNICODE_STRING: USHORT Length, MaximumLength; pointer +4.
RtlInitAnsiString:
 push ebx
 mov edx,[esp+8]
 mov eax,[esp+12]
 mov [edx+4],eax
 mov dword [edx],0
 test eax,eax
 jz .done
 xor ecx,ecx
.loop:
 cmp ecx,65534
 jae .end
 cmp byte [eax+ecx],0
 je .end
 inc ecx
 jmp .loop
.end:
 mov [edx],cx
 inc ecx
 mov [edx+2],cx
.done:
 pop ebx
 ret 8

RtlInitUnicodeString:
 mov edx,[esp+4]
 mov eax,[esp+8]
 mov [edx+4],eax
 mov dword [edx],0
 test eax,eax
 jz .done
 xor ecx,ecx
.loop:
 cmp ecx,65532
 jae .end
 cmp word [eax+ecx],0
 je .end
 add ecx,2
 jmp .loop
.end:
 mov [edx],cx
 add ecx,2
 mov [edx+2],cx
.done:
 ret 8

KeQueryTickCount:
 pushfd
 cli
 mov edx,[esp+8]
 mov eax,[timer_ticks]
 mov [edx],eax
 mov eax,[nt_tick_high]
 mov [edx+4],eax
 popfd
 ret 4
nt_tick_high dd 0
