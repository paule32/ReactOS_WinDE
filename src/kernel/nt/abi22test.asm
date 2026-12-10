; Exercise stdcall wrappers, registry-driven start policy, memory overlap,
; callback request view, failure paths and object lifetime.
abi22_selftest:
 pushad
 mov eax,[ob_count]
 mov [abi22_before],eax
 push dword 8
 push dword abi22_mem
 call RtlZeroMemory
 cmp dword [abi22_mem],0
 jne .bad
 cmp dword [abi22_mem+4],0
 jne .bad
 push dword 0x41
 push dword 8
 push dword abi22_mem
 call RtlFillMemory
 cmp dword [abi22_mem+4],0x41414141
 jne .bad
 push dword 4
 push dword abi22_pattern
 push dword abi22_mem
 call RtlCopyMemory
 push dword 4
 push dword abi22_mem
 push dword abi22_mem+1
 call RtlMoveMemory
 cmp dword [abi22_mem+1],0x44332211
 jne .bad
 push dword 4
 push dword abi22_mem+1
 push dword abi22_mem
 call RtlMoveMemory
 cmp dword [abi22_mem],0x44332211
 jne .bad
 ; Create a service configuration; private CM API, no Zw registry handles.
 mov eax,8
 mov esi,abi22_name
 call cm_create_key
 jc .bad
 mov ebp,eax
 mov esi,abi22_start_name
 mov edx,CM_DWORD
 mov ecx,4
 mov edi,abi22_start
 call cm_set_value
 jc .bad
 mov eax,ebp
 mov edi,abi22_cfg
 mov ecx,12
 call cm_query_value
 jc .bad
 cmp eax,12
 jne .bad
 cmp dword [abi22_cfg],CM_DWORD
 jne .bad
 cmp dword [abi22_cfg+8],3
 jne .bad
 push dword abi22_callback
 push dword abi22_name
 call RedeIoCreateDriver
 test eax,eax
 jz .bad
 mov ebx,eax
 push dword abi22_devname
 push ebx
 call RedeIoCreateDevice
 test eax,eax
 jz .bad
 mov esi,eax
 push ebx
 call RedeIoDeleteDriver
 cmp eax,STATUS_INVALID_PARAMETER
 jne .bad
 push dword 4
 push dword abi22_data
 push dword IRP_MJ_READ
 call RedeIoAllocateIrp
 test eax,eax
 jz .bad
 mov edi,eax
 push dword abi22_view
 push edi
 call RedeIoGetRequest
 cmp eax,STATUS_INVALID_PARAMETER
 jne .bad
 push edi
 push esi
 call RedeIoCallDriver
 test eax,eax
 jnz .bad
 cmp dword [abi22_data],0x3232494f
 jne .bad
 push edi
 call RedeIoFreeIrp
 test eax,eax
 jnz .bad
 push edi
 call RedeIoFreeIrp
 cmp eax,STATUS_INVALID_PARAMETER
 jne .bad
 push esi
 call RedeIoDeleteDevice
 test eax,eax
 jnz .bad
 push ebx
 call RedeIoDeleteDriver
 test eax,eax
 jnz .bad
 mov eax,ebp
 mov esi,abi22_start_name
 call cm_delete_value
 jc .bad
 mov eax,ebp
 call cm_delete_key
 jc .bad
 mov eax,[ob_count]
 cmp eax,[abi22_before]
 jne .bad
 call heap_validate
 jc .bad
 call abi22_import_test
 jc .bad
 push dword abi22_ok
 call RedeDebugString
 cmp eax,abi22_ok_end-abi22_ok-1
 jne .bad
 popad
 clc
 ret
.bad:
 mov esi,abi22_error
 call debug_string
 popad
 stc
 ret
; stdcall callback(Device,Irp), nonblocking, private ABI.
abi22_callback:
 push ebx
 mov ebx,[esp+12]
 push dword abi22_view
 push ebx
 call RedeIoGetRequest
 test eax,eax
 jnz .done
 mov edx,STATUS_INVALID_DEVICE_REQUEST
 xor ecx,ecx
 cmp dword [abi22_view],IRP_MJ_READ
 jne .complete
 mov edx,STATUS_BUFFER_TOO_SMALL
 cmp dword [abi22_view+8],4
 jb .complete
 mov eax,[abi22_view+4]
 mov dword [eax],0x3232494f
 xor edx,edx
 mov ecx,4
.complete:
 push ecx
 push edx
 push ebx
 call RedeIoCompleteRequest
.done:
 pop ebx
 ret 8
; Read original DEMO.DLL again; retarget its single stdcall import in RAM.
; It passes integer 41, which must be rejected as an invalid IRP pointer.
abi22_import_test:
 mov esi,pe_filename
 call vfs_open
 jc .bad
 mov edi,PE_FILE
 mov ecx,PE_MAX_FILE
 call vfs_read
 jc .close_bad
 mov [abi22_pe_len],eax
 call vfs_close
 mov dword [PE_FILE+0x448],0x2140
 mov dword [PE_FILE+0x450],0x2140
 mov edi,PE_FILE+0x540
 xor eax,eax
 cld
 stosw
 mov esi,nt_name_RedeIoFreeIrp
.copy:
 lodsb
 stosb
 test al,al
 jnz .copy
 mov esi,PE_FILE
 mov ecx,[abi22_pe_len]
 call pe_load
 jc .bad
 call eax
 cmp eax,STATUS_INVALID_PARAMETER
 jne .unload_bad
 call pe_unload
 jc .bad
 call heap_validate
 ret
.close_bad:
 call vfs_close
 jmp .bad
.unload_bad:
 call pe_unload
.bad:
 stc
 ret
abi22_pe_len dd 0
abi22_name db 'Abi22Driver',0
abi22_devname db 'Abi22Device',0
abi22_start_name db 'Start',0
abi22_ok db 'ABI22 SELFTEST OK',10,0

abi22_ok_end:
abi22_error db 'ABI22 SELFTEST ERROR',10,0
align 4
abi22_start dd 3
abi22_before dd 0
abi22_data dd 0
abi22_view times 3 dd 0
abi22_cfg times 3 dd 0
abi22_mem times 8 db 0xff
abi22_pattern dd 0x44332211
