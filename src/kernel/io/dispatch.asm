; EAX device, EDX IRP. Callback receives EAX device, EDX IRP.
; CF=0 means dispatched; EAX final NTSTATUS. No pending/nested requests.
io_call_driver:
 IO_ENTER
 cmp dword [io_busy],0
 jne .bad
 mov ebx,eax
 mov ebp,edx
 mov edi,io_devices
 mov ecx,IO_MAX
 mov edx,V_SIZE
 call io_find
 jc .bad
 mov eax,[edi+V_DRIVER]
 mov edi,io_drivers
 mov ecx,IO_MAX
 mov edx,D_SIZE
 call io_find
 jc .bad
 mov esi,[edi+D_DISPATCH]
 mov eax,ebp
 call io_irp_check
 jc .bad
 cmp dword [edi+I_STATE],I_NEW
 jne .bad
 mov dword [edi+I_STATE],I_ACTIVE
 mov [io_busy],ebp
 mov eax,ebx
 mov edx,ebp
 call esi
 mov edi,[io_busy]
 mov dword [io_busy],0
 cmp dword [edi+I_STATE],I_DONE
 je .done
 ; A callback that fails to complete is a contract violation.
 mov dword [edi+I_STATE],I_DONE
 mov dword [edi+I_STATUS],STATUS_INVALID_DEVICE_REQUEST
 mov dword [edi+I_INFO],0
.done:
 mov eax,[edi+I_STATUS]
 IO_OK
.bad:
 IO_BAD
