; Stage 22: private, synchronous stdcall driver bridge. Not NT object layouts.
; All arguments are trusted kernel pointers. Never call from Ring 3.
; RedeIoCreateDriver(name, stdcall_callback(Device,Irp)) -> opaque pointer/NULL.
RedeIoCreateDriver:
 pushfd
 cli
 pushad
 cmp dword [esp+44],0
 je .bad
 mov esi,[esp+40]
 test esi,esi
 jz .bad
 mov edx,abi22_dispatch
 call io_create_driver
 jc .bad
 mov ebx,eax
 mov edi,io_drivers
 mov ecx,IO_MAX
 mov edx,D_SIZE
 call io_find
 jc .bad
 sub edi,io_drivers
 shr edi,3
 mov eax,[esp+44]
 mov [abi22_callbacks+edi*4],eax
 mov [esp+28],ebx
 jmp .done
.bad:
 mov dword [esp+28],0
.done:
 popad
 popfd
 ret 8
; Remove callback only after object deletion succeeds.
RedeIoDeleteDriver:
 pushfd
 cli
 pushad
 mov eax,[esp+40]
 mov edi,io_drivers
 mov ecx,IO_MAX
 mov edx,D_SIZE
 call io_find
 jc .bad
 sub edi,io_drivers
 shr edi,3
 cmp dword [abi22_callbacks+edi*4],0
 je .bad
 call io_delete_driver
 jc .bad
 mov dword [abi22_callbacks+edi*4],0
 mov dword [esp+28],0
 jmp .done
.bad:
 mov dword [esp+28],STATUS_INVALID_PARAMETER
.done:
 popad
 popfd
 ret 4
; EAX=device, EDX=IRP. Existing manager holds IRQ exclusion.
abi22_dispatch:
 push ebx
 push edi
 push esi
 mov ebx,eax
 mov esi,edx
 mov edi,io_devices
 mov ecx,IO_MAX
 mov edx,V_SIZE
 call io_find
 jc .done
 mov eax,[edi+V_DRIVER]
 mov edi,io_drivers
 mov ecx,IO_MAX
 mov edx,D_SIZE
 call io_find
 jc .done
 sub edi,io_drivers
 shr edi,3
 mov eax,[abi22_callbacks+edi*4]
 test eax,eax
 jz .done
 push esi
 push ebx
 call eax
.done:
 pop esi
 pop edi
 pop ebx
 ret

RedeIoCreateDevice:
 push esi
 mov eax,[esp+8]
 mov esi,[esp+12]
 test esi,esi
 jz .bad
 call io_create_device
 pop esi
 ret 8
.bad:
 xor eax,eax
 pop esi
 ret 8

RedeIoDeleteDevice:
 mov eax,[esp+4]
 call io_delete_device
 jc .bad
 ret 4
.bad:
 mov eax,STATUS_INVALID_PARAMETER
 ret 4

RedeIoAllocateIrp:
 push edi
 mov eax,[esp+8]
 mov edi,[esp+12]
 mov ecx,[esp+16]
 call io_allocate_irp
 pop edi
 ret 12

RedeIoFreeIrp:
 mov eax,[esp+4]
 call io_free_irp
 jc .bad
 ret 4
.bad:
 mov eax,STATUS_INVALID_PARAMETER
 ret 4

RedeIoCallDriver:
 mov eax,[esp+4]
 mov edx,[esp+8]
 call io_call_driver
 jc .bad
 ret 8
.bad:
 mov eax,STATUS_INVALID_PARAMETER
 ret 8
; Copy a private request view: Major, Buffer, Length (3 DWORDs).
; Only valid during the synchronous callback; no writable internal IRP exposed.
RedeIoGetRequest:
 pushfd
 cli
 pushad
 mov eax,[esp+40]
 call io_irp_check
 jc .bad
 cmp dword [edi+I_STATE],I_ACTIVE
 jne .bad
 cmp eax,[io_busy]
 jne .bad
 mov edx,[esp+44]
 test edx,edx
 jz .bad
 mov eax,[edi+I_MAJOR]
 mov [edx],eax
 mov eax,[edi+I_BUFFER]
 mov [edx+4],eax
 mov eax,[edi+I_LENGTH]
 mov [edx+8],eax
 mov dword [esp+28],0
 jmp .done
.bad:
 mov dword [esp+28],STATUS_INVALID_PARAMETER
.done:
 popad
 popfd
 ret 8

RedeIoCompleteRequest:
 push ebx
 mov eax,[esp+8]
 mov edx,[esp+12]
 mov ebx,[esp+16]
 call io_complete_request
 jc .bad
 pop ebx
 ret 12
.bad:
 mov eax,STATUS_INVALID_PARAMETER
 pop ebx
 ret 12
align 4
abi22_callbacks: times IO_MAX dd 0
