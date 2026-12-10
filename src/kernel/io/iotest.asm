; Synchronous virtual device: READ returns a four-byte constant.
io_demo_dispatch:
 mov eax,edx
 xor ebx,ebx
 mov edx,STATUS_SUCCESS
 cmp dword [eax+I_MAJOR],IRP_MJ_READ
 je .read
 cmp dword [eax+I_MAJOR],IRP_MJ_CREATE
 je .complete
 cmp dword [eax+I_MAJOR],IRP_MJ_CLOSE
 je .complete
 cmp dword [eax+I_MAJOR],IRP_MJ_CLEANUP
 je .complete
 mov edx,STATUS_INVALID_DEVICE_REQUEST
 jmp .complete
.read:
 mov edx,STATUS_BUFFER_TOO_SMALL
 cmp dword [eax+I_LENGTH],4
 jb .complete
 mov edi,[eax+I_BUFFER]
 mov dword [edi],0x12345678
 mov ebx,4
 xor edx,edx
.complete:
 call io_complete_request
 ret

io_selftest:
 pushad
 mov eax,[ob_count]
 mov [io_test_count],eax
 mov esi,io_test_driver_name
 mov edx,io_demo_dispatch
 call io_create_driver
 jc .bad
 mov [io_test_driver],eax
 mov esi,io_test_device_name
 call io_create_device
 jc .bad
 mov [io_test_device],eax
 mov esi,io_test_path
 call ob_lookup_name
 jc .bad
 cmp eax,[io_test_device]
 jne .bad
 call ob_dereference
 jc .bad
 mov eax,[io_test_driver]
 call io_delete_driver
 jnc .bad
 mov eax,IRP_MJ_READ
 mov edi,io_test_buffer
 mov ecx,4
 call io_allocate_irp
 jc .bad
 mov ebp,eax
 mov edx,eax
 mov eax,[io_test_device]
 call io_call_driver
 jc .bad
 test eax,eax
 jnz .bad
 cmp dword [ebp+I_INFO],4
 jne .bad
 cmp dword [io_test_buffer],0x12345678
 jne .bad
 mov eax,ebp
 xor edx,edx
 xor ebx,ebx
 call io_complete_request
 jnc .bad
 mov eax,ebp
 call io_free_irp
 jc .bad
 mov eax,ebp
 call io_free_irp
 jnc .bad
 mov eax,IRP_MJ_READ
 mov edi,io_test_buffer
 mov ecx,1
 call io_allocate_irp
 jc .bad
 mov ebp,eax
 mov edx,eax
 mov eax,[io_test_device]
 call io_call_driver
 jc .bad
 cmp eax,STATUS_BUFFER_TOO_SMALL
 jne .bad
 mov eax,ebp
 call io_free_irp
 jc .bad
 mov eax,IRP_MJ_WRITE
 xor ecx,ecx
 xor edi,edi
 call io_allocate_irp
 jc .bad
 mov ebp,eax
 mov edx,eax
 mov eax,[io_test_device]
 call io_call_driver
 jc .bad
 cmp eax,STATUS_INVALID_DEVICE_REQUEST
 jne .bad
 mov eax,ebp
 call io_free_irp
 jc .bad
 mov eax,[io_test_device]
 call io_delete_device
 jc .bad
 mov eax,[io_test_driver]
 call io_delete_driver
 jc .bad
 mov eax,[ob_count]
 cmp eax,[io_test_count]
 jne .bad
 call heap_validate
 jc .bad
 mov esi,io_test_ok
 call debug_string
 popad
 clc
 ret
.bad:
 mov esi,io_test_error
 call debug_string
 popad
 stc
 ret
io_test_driver_name db 'DemoDriver',0
io_test_device_name db 'DemoDevice',0
io_test_path db 92,'Device',92,'DemoDevice',0
io_test_ok db 'IO SELFTEST OK',10,0
io_test_error db 'IO SELFTEST ERROR',10,0
align 4
io_test_count dd 0
io_test_driver dd 0
io_test_device dd 0
io_test_buffer dd 0
