; EAX major, EDI buffer, ECX capacity -> EAX IRP pointer.
io_allocate_irp:
 IO_ENTER
 cmp eax,27
 ja .bad
 test ecx,ecx
 jz .buffer_ok
 test edi,edi
 jz .bad
.buffer_ok:
 mov ebx,eax
 mov esi,edi
 mov ebp,ecx
 mov edi,io_irps
 mov ecx,IRP_MAX
 mov edx,I_SIZE
 call io_slot
 jc .bad
 mov dword [edi+I_STATE],I_NEW
 mov [edi+I_MAJOR],ebx
 mov [edi+I_BUFFER],esi
 mov [edi+I_LENGTH],ebp
 mov dword [edi+I_STATUS],STATUS_PENDING
 mov dword [edi+I_INFO],0
 mov eax,edi
 IO_OK
.bad:
 IO_BAD
; Exact table entry validation; EAX preserved.
io_irp_check:
 mov edi,io_irps
 mov ecx,IRP_MAX
.loop:
 cmp eax,edi
 je .found
 add edi,I_SIZE
 loop .loop
 stc
 ret
.found:
 cmp dword [edi+I_STATE],0
 je .bad
 clc
 ret
.bad:
 stc
 ret

io_free_irp:
 IO_ENTER
 call io_irp_check
 jc .bad
 cmp dword [edi+I_STATE],I_ACTIVE
 je .bad
 mov dword [edi+I_STATE],0
 xor eax,eax
 IO_OK
.bad:
 IO_BAD
; EAX IRP, EDX final NTSTATUS, EBX bytes transferred.
io_complete_request:
 IO_ENTER
 call io_irp_check
 jc .bad
 cmp dword [edi+I_STATE],I_ACTIVE
 jne .bad
 cmp edx,STATUS_PENDING
 je .bad
 cmp ebx,[edi+I_LENGTH]
 ja .bad
 mov [edi+I_STATUS],edx
 mov [edi+I_INFO],ebx
 mov dword [edi+I_STATE],I_DONE
 xor eax,eax
 IO_OK
.bad:
 IO_BAD
