; Private fixture ABI, not Windows DRIVER_OBJECT or IRP layout.
; stdcall bridge to Stage 12 completion (IRP, status, bytes).
RedeCompleteIrp:
 push ebx
 mov eax,[esp+8]
 mov edx,[esp+12]
 mov ebx,[esp+16]
 call io_complete_request
 pop ebx
 ret 12

wdm_dispatch:
 push edx
 push eax
 call [wdm_context]
 ret

wdm_selftest:
 mov eax,wdm_before
 call heap_stats
 jc .bad
 mov eax,[ob_count]
 mov [wdm_objects],eax
 mov esi,wdm_filename
 call vfs_open
 jc .bad
 mov edi,PE_FILE
 mov ecx,PE_MAX_FILE
 call vfs_read
 jc .close_bad
 mov [wdm_length],eax
 call vfs_close
 mov esi,PE_FILE
 mov ecx,[wdm_length]
 call pe_load
 jc .bad
 push dword wdm_registry
 push dword wdm_context
 call eax
 test eax,eax
 jnz .bad
 ; Fixture callbacks must be relocated into the expected text section.
 mov eax,[pe_base]
 add eax,0x1040
 cmp [wdm_context],eax
 jne .bad
 add eax,0x40
 cmp [wdm_context+4],eax
 jne .bad
 mov esi,wdm_driver_name
 mov edx,wdm_dispatch
 call io_create_driver
 jc .bad
 mov [wdm_driver],eax
 mov esi,wdm_device_name
 call io_create_device
 jc .bad
 mov [wdm_device],eax
 mov eax,IRP_MJ_READ
 mov edi,wdm_buffer
 mov ecx,4
 call io_allocate_irp
 jc .bad
 mov [wdm_irp],eax
 mov edx,eax
 mov eax,[wdm_device]
 call io_call_driver
 jc .bad
 test eax,eax
 jnz .bad
 cmp dword [wdm_buffer],0x57444d31
 jne .bad
 mov eax,[wdm_irp]
 cmp dword [eax+I_INFO],4
 jne .bad
 call io_free_irp
 jc .bad
 mov eax,[wdm_device]
 call io_delete_device
 jc .bad
 mov eax,[wdm_driver]
 call io_delete_driver
 jc .bad
 push dword wdm_context
 call [wdm_context+4]
 cmp dword [wdm_context+8],1
 jne .bad
 call pe_unload
 jc .bad
 mov eax,[ob_count]
 cmp eax,[wdm_objects]
 jne .bad
 call heap_validate
 jc .bad
 mov eax,wdm_after
 call heap_stats
 jc .bad
 mov esi,wdm_before
 mov edi,wdm_after
 mov ecx,4
 cld
 repe cmpsd
 jne .bad
 mov esi,wdm_ok
 call debug_string
 clc
 ret
.close_bad:
 call vfs_close
.bad:
 ; Fatal boot failure: do not unload while callbacks may still be registered.
 mov esi,wdm_error
 call debug_string
 stc
 ret
wdm_filename db 'DEMO    SYS'
wdm_driver_name db 'WdmDemo',0
wdm_device_name db 'WdmDemo0',0
wdm_registry dq 0
wdm_context times 3 dd 0
wdm_length dd 0
wdm_objects dd 0
wdm_driver dd 0
wdm_device dd 0
wdm_irp dd 0
wdm_buffer dd 0
wdm_before times 4 dd 0
wdm_after times 4 dd 0
wdm_ok db 'WDM SELFTEST OK',10,0
wdm_error db 'WDM SELFTEST ERROR',10,0
