pe_selftest:
 mov eax,pe_stats_before
 call heap_stats
 jc .bad
 mov esi,pe_filename
 call vfs_open
 jc .bad
 mov edi,PE_FILE
 mov ecx,PE_MAX_FILE
 call vfs_read
 jc .close_bad
 mov [pe_test_len],eax
 call vfs_close
 ; Reject a truncated header and wrong magic without allocation.
 mov esi,PE_FILE
 mov ecx,32
 call pe_load
 jnc .unload_bad
 mov byte [PE_FILE],0
 mov esi,PE_FILE
 mov ecx,[pe_test_len]
 call pe_load
 mov byte [PE_FILE],'M'
 jnc .unload_bad
 ; Corrupt one import-name byte, then one relocation type. Both must fail
 ; after allocation, with the heap restored by pe_load's cleanup.
 mov byte [PE_FILE+0x472],'X'
 mov esi,PE_FILE
 mov ecx,[pe_test_len]
 call pe_load
 mov byte [PE_FILE+0x472],'D'
 jnc .unload_bad
 cmp dword [pe_base],0
 jne .bad
 mov word [PE_FILE+0x508],0x7001
 mov esi,PE_FILE
 mov ecx,[pe_test_len]
 call pe_load
 mov word [PE_FILE+0x508],0x3001
 jnc .unload_bad
 cmp dword [pe_base],0
 jne .bad
 mov esi,PE_FILE
 mov ecx,[pe_test_len]
 call pe_load
 jc .bad
 mov [pe_test_entry],eax
 mov esi,pe_missing_export
 call pe_find_export
 jnc .unload_bad
 mov esi,pe_export_name
 call pe_find_export
 jc .unload_bad
 cmp eax,[pe_test_entry]
 jne .unload_bad
 ; Trusted fixture only. Call a private no-argument entry, not DllMain.
 call eax
 cmp eax,42
 jne .unload_bad
 call pe_unload
 jc .bad
 call heap_validate
 jc .bad
 mov eax,pe_stats_after
 call heap_stats
 jc .bad
 mov esi,pe_stats_before
 mov edi,pe_stats_after
 mov ecx,4
 cld
 repe cmpsd
 jne .bad
 mov esi,pe_ok_msg
 call debug_string
 clc
 ret
.close_bad:
 call vfs_close
 jmp .bad
.unload_bad:
 call pe_unload
.bad:
 mov esi,pe_error_msg
 call debug_string
 stc
 ret
pe_filename db 'DEMO    DLL'
pe_export_name db 'TestEntry',0
pe_missing_export db 'Missing',0
pe_ok_msg db 'PE SELFTEST OK',10,0
pe_error_msg db 'PE SELFTEST ERROR',10,0
pe_test_len dd 0
pe_test_entry dd 0
pe_stats_before times 4 dd 0
pe_stats_after times 4 dd 0
