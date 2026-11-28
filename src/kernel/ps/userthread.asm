; Exercise distinct physical pages at the same virtual address while both
; process directories exist. Then execute one user thread per process.
ps_selftest:
 cli
 cld
 mov eax,[page_directory]
 mov [ps_kernel_dir],eax
 mov eax,[pmm_free]
 mov [ps_before],eax
 mov edi,ps_a
 mov edx,1
 call ps_create
 jc .bad
 mov edi,ps_b
 mov edx,2
 call ps_create
 jc .bad
 ; A and B have independent page tables and physical stacks.
 mov eax,[ps_a+P_DIR]
 call ps_switch
 call user_map
 jc .bad
 mov esi,user_pages
 mov edi,ps_saved_a
 mov ecx,4
 rep movsd
 mov edi,user_pages
 xor eax,eax
 mov ecx,4
 rep stosd
 mov byte [user_mapped],0
 mov dword [U_STACK],0x1234abcd
 mov eax,[ps_b+P_DIR]
 call ps_switch
 call user_map
 jc .bad
 mov dword [U_STACK],0x5678abcd
 mov eax,[ps_saved_a+12]
 cmp eax,[user_pages+12]
 je .bad
 mov eax,[ps_a+P_DIR]
 call ps_switch
 cmp dword [U_STACK],0x1234abcd
 jne .bad
 mov eax,[ps_b+P_DIR]
 call ps_switch
 cmp dword [U_STACK],0x5678abcd
 jne .bad
 call user_unmap
 jc .bad
 mov eax,[ps_a+P_DIR]
 call ps_switch
 mov esi,ps_saved_a
 mov edi,user_pages
 mov ecx,4
 rep movsd
 mov byte [user_mapped],1
 call user_unmap
 jc .bad
 ; Each run reloads HELLO.EXE into the selected private address space.
 mov edi,ps_a
 call ps_run
 jc .bad
 mov edi,ps_b
 call ps_run
 jc .bad
 cmp dword [ps_a+P_EXIT],42
 jne .bad
 cmp dword [ps_b+P_EXIT],42
 jne .bad
 mov eax,[ps_kernel_dir]
 call ps_switch
 mov edi,ps_a
 call ps_destroy
 jc .bad
 mov edi,ps_b
 call ps_destroy
 jc .bad
 mov eax,[pmm_free]
 cmp eax,[ps_before]
 jne .bad
 mov esi,ps_ok
 call debug_string
 clc
 ret
.bad:
 ; Fatal boot-test failure: do not free live mappings or resume scheduling.
 mov eax,[ps_kernel_dir]
 call ps_switch
 mov esi,ps_error
 call debug_string
 stc
 ret

ps_run:
%if STAGE >= 19
 mov [ps_current],edi
%endif
 push edi
 mov dword [edi+P_STATE],P_RUNNING
 mov eax,[edi+P_DIR]
 call ps_switch
 call user_selftest
 pop edi
%if STAGE >= 19
 mov dword [ps_current],0
%endif
 jc .bad
 mov eax,[user_exit_code]
 mov [edi+P_EXIT],eax
 mov dword [edi+P_STATE],P_EXITED
 clc
 ret
.bad:
 stc
 ret
align 4
ps_saved_a: times 4 dd 0
ps_ok db 'PS SELFTEST OK',10,0
ps_error db 'PS SELFTEST ERROR',10,0

%if STAGE >= 19
ps_current dd 0
%endif
