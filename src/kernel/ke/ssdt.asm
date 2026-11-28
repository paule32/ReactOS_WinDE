; Private NT-shaped ABI: EAX service, EBX/ECX/EDX arguments.
; All services run on the TSS stack with IF=0. EBP is not a user pointer.
ssdt_dispatch:
 cmp eax,ssdt_count
 jae .unknown
 call [ssdt_table+eax*4]
 jmp user_syscall.result
.unknown:
 inc dword [ssdt_bad_service]
 mov eax,0xc000001c ; STATUS_INVALID_SYSTEM_SERVICE
 jmp user_syscall.result

; Validate a complete range in the known private stack page.
; EDI pointer, ECX length; no wraparound or guard-page access.
ssdt_stack_range:
 cmp edi,U_STACK
 jb .bad
 cmp edi,U_TOP
 jae .bad
 mov eax,U_TOP
 sub eax,edi
 cmp ecx,eax
 ja .bad
 clc
 ret
.bad:
 stc
 ret

; NtWriteFile: private stdout-only subset (buffer,length,bytesWritten).
ssdt_write:
 mov edi,[esp+24] ; saved EDX (call return + PUSHAD frame)
 mov ecx,4
 call ssdt_stack_range
 jc .invalid
 mov esi,[esp+20] ; saved EBX
 mov ecx,[esp+28] ; saved ECX
 cmp esi,U_CODE
 jb .invalid
 cmp esi,U_CODE+4096
 jae .invalid
 mov eax,U_CODE+4096
 sub eax,esi
 cmp ecx,eax
 ja .invalid
 cmp ecx,128
 ja .invalid
 mov [edi],ecx
 mov edi,0xb8000+9*160
.loop:
 test ecx,ecx
 jz .done
 lodsb
 out 0xe9,al
 cmp dword [BI+BI_VIDEO],1
 je .next
 cmp al,10
 je .next
 mov ah,0x0f
 stosw
.next:
 dec ecx
 jmp .loop
.done:
 inc dword [user_writes]
 xor eax,eax
 ret
.invalid:
 inc dword [user_rejected]
 mov eax,0xc000000d
 ret

; NtQueryInformationProcess: current PID/TID into an 8-byte user buffer.
ssdt_query_process:
 mov edi,[esp+20]
 mov ecx,8
 call ssdt_stack_range
 jc .invalid
 mov eax,[ps_current]
 test eax,eax
 jz .invalid
 mov edx,[eax+P_PID]
 mov [edi],edx
 mov edx,[eax+P_TID]
 mov [edi+4],edx
 inc dword [ssdt_process_queries]
 xor eax,eax
 ret
.invalid:
 inc dword [ssdt_bad_pointer]
 mov eax,0xc000000d
 ret

; NtClose: no user handle table yet; never close kernel-global handles.
ssdt_close:
 inc dword [ssdt_close_calls]
 mov eax,0xc0000008
 ret

; NtQueryTickCount: private service returning ticks via writable pointer.
ssdt_ticks:
 mov edi,[esp+20]
 mov ecx,4
 call ssdt_stack_range
 jc .invalid
 mov eax,[timer_ticks]
 mov [edi],eax
 inc dword [user_queries]
 xor eax,eax
 ret
.invalid:
 inc dword [ssdt_bad_pointer]
 mov eax,0xc000000d
 ret

ssdt_exit:
 mov eax,[esp+20]
 mov [user_exit_code],eax
 jmp user_return

align 4
ssdt_table: dd ssdt_write,ssdt_ticks,ssdt_exit,ssdt_query_process,ssdt_close
ssdt_count equ ($-ssdt_table)/4
ssdt_bad_service dd 0
ssdt_bad_pointer dd 0
ssdt_process_queries dd 0
ssdt_close_calls dd 0
ssdt_ok db 'SSDT SELFTEST OK',10,0
