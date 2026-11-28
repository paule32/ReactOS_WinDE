; Fixed-base, import-free PE32 console fixture. Existing validator checks all
; section/file ranges; additional profile checks prevent mapping writable code.
user_selftest:
 cli
%if STAGE >= 18
 mov dword [user_pf_count],0
 mov dword [user_exit_code],0
 mov dword [user_writes],0
 mov dword [user_rejected],0
 mov dword [user_queries],0
%endif
%if STAGE >= 19
 mov dword [ssdt_bad_service],0
 mov dword [ssdt_bad_pointer],0
 mov dword [ssdt_process_queries],0
 mov dword [ssdt_close_calls],0
%endif
 mov eax,[pmm_free]
 mov [user_before],eax
%if STAGE >= 20
 call u20_load_all
 jc .bad
%else
 mov esi,user_filename
 call vfs_open
 jc .bad
 mov edi,PE_FILE
 mov ecx,PE_MAX_FILE
 call vfs_read
 jc .close_bad
 mov [user_length],eax
 call vfs_close
 mov esi,PE_FILE
 mov ecx,[user_length]
 call pe_validate
 jc .bad
 cmp dword [pe_preferred],U_BASE
 jne .bad
 cmp dword [pe_size],8192
 jne .bad
 cmp dword [pe_count],1
 jne .bad
 cmp dword [pe_entry_rva],4096
 jne .bad
 mov esi,[pe_sections]
 cmp dword [esi+12],4096
 jne .bad
 cmp dword [esi+36],0x60000020
 jne .bad
 mov esi,[pe_opt]
 cmp word [esi+68],3
 jne .bad
 add esi,96
 mov ecx,32
 xor eax,eax
.loop:
 cmp [esi],eax
 jne .bad
 add esi,4
 loop .loop
 call user_map
 jc .bad
 ; Copy via supervisor identity aliases, never through read-only user PTEs.
 mov esi,PE_FILE
 mov edi,[user_pages+4]
 mov ecx,[pe_headers]
 rep movsb
 mov ebx,[pe_sections]
 mov esi,PE_FILE
 add esi,[ebx+20]
 mov edi,[user_pages+8]
 mov ecx,[ebx+16]
 rep movsb
%endif
 call user_setup
 jc .bad
 call user_enter
 cmp dword [user_pf_count],2
 jne .bad
 cmp dword [user_exit_code],42
 jne .bad
 cmp dword [user_writes],1
 jne .bad
 cmp dword [user_rejected],1
 jne .bad
 cmp dword [user_queries],1
 jne .bad
%if STAGE >= 19
 cmp dword [ssdt_bad_service],1
 jne .bad
 cmp dword [ssdt_bad_pointer],1
 jne .bad
 cmp dword [ssdt_process_queries],1
 jne .bad
 cmp dword [ssdt_close_calls],1
 jne .bad
 mov esi,ssdt_ok
 call debug_string
%endif
 call user_unmap
 jc .bad
 mov eax,[pmm_free]
 cmp eax,[user_before]
 jne .bad
%if STAGE >= 20
 mov esi,u20_ok
 call debug_string
%endif
 mov esi,user_ok
 call debug_string
 clc
 ret
.close_bad:
 call vfs_close
.bad:
 call user_unmap
 mov esi,user_error
 call debug_string
 stc
 ret
user_filename db 'HELLO   EXE'
user_ok db 'USER SELFTEST OK',10,0
user_error db 'USER SELFTEST ERROR',10,0
align 4
user_before dd 0
user_length dd 0
