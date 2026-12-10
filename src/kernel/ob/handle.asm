; Handle: high 24 bits generation, low byte slot+1. Retire on wrap.
; EAX object -> handle, owns independent reference.
ob_insert:
 OB_ENTER
 mov ebx,eax
 call ob_check
 jc .bad
 xor ecx,ecx
.scan:
 cmp dword [ob_handles+ecx*8+OH_PTR],0
 jne .next
 cmp dword [ob_handles+ecx*8+OH_GEN],0xffffff
 jb .found
.next:
 inc ecx
 cmp ecx,OH_MAX
 jb .scan
 jmp .bad
.found:
 call ob_reference
 jc .bad
 inc dword [ebx+OB_HANDLES]
 mov [ob_handles+ecx*8+OH_PTR],ebx
 inc dword [ob_handles+ecx*8+OH_GEN]
 mov eax,[ob_handles+ecx*8+OH_GEN]
 shl eax,8
 inc ecx
 or eax,ecx
 OB_OK
.bad:
 OB_BAD
; EAX handle -> EBX object, EDI slot (internal, IRQs excluded).
ob_decode:
 movzx ecx,al
 dec ecx
 cmp ecx,OH_MAX
 jae .bad
 lea edi,[ob_handles+ecx*8]
 shr eax,8
 cmp eax,[edi+OH_GEN]
 jne .bad
 mov ebx,[edi+OH_PTR]
 test ebx,ebx
 jz .bad
 clc
 ret
.bad:
 stc
 ret
; EAX handle, EDX expected type (0=any) -> owned reference.
ob_reference_handle:
 OB_ENTER
 call ob_decode
 jc .bad
 test edx,edx
 jz .type_ok
 cmp [ebx+OB_TYPE],edx
 jne .bad
.type_ok:
 mov eax,ebx
 call ob_reference
 jc .bad
 OB_OK
.bad:
 OB_BAD

ob_close:
 OB_ENTER
 call ob_decode
 jc .bad
 dec dword [ebx+OB_HANDLES]
 mov eax,ebx
 call ob_dereference
 jc .restore
 mov dword [edi+OH_PTR],0
 xor eax,eax
 OB_OK
.restore:
 inc dword [ebx+OB_HANDLES]
.bad:
 OB_BAD
align 4
ob_handles: times OH_MAX*OH_SIZE db 0
