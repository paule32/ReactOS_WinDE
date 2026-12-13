; Opt-in only. C module is linked at the aligned end of the raw NASM image.
; All work serialized with the existing kernel scheduler disabled.
%ifdef SHELL54
; C boot API v3: one persistent process, serialized calls from input_idle.
ul_shell_start54:
 mov eax,8
 mov edx,ul_boot_env50
 jmp ul_shell_call54

ul_shell_event54:
 mov eax,16
 mov edx,edi
 jmp ul_shell_call54

ul_desktop_start153:
 mov eax,24
 mov edx,ul_boot_env50
 jmp ul_shell_call54

ul_desktop_event153:
 mov eax,28
 mov edx,edi
 jmp ul_shell_call54

ul_editor159:
 mov eax,32
 mov edx,edi
 jmp ul_shell_call54

ul_panel159:
 mov eax,36
 mov edx,edi
 jmp ul_shell_call54

ul_launch160:
 mov eax,40
 mov edx,edi
 jmp ul_shell_call54

ul_start_gui219:
 mov eax,56
 mov edx,ul_boot_env50
 jmp ul_shell_call54

ul_switch_environment221:
 mov edx,eax
 mov eax,60
 jmp ul_shell_call54

ul_amiga_start174:
 mov eax,48
 mov edx,ul_boot_env50
 jmp ul_shell_call54

ul_amiga_event174:
 mov eax,52
 mov edx,edi
 jmp ul_shell_call54

ul_graph_tick160:
 mov eax,44
 xor edx,edx

ul_shell_call54:
 pushfd
 cli
 pushad
 cmp dword [ul_boot_module50],0x35424c55
 jne .bad
 cmp dword [ul_boot_module50+4],3
 jne .bad
 mov ecx,[page_directory]
 mov [ul_boot_env50],ecx
 mov cl,[scheduler_active]
 mov [ul_boot_saved_scheduler50],cl
 mov byte [scheduler_active],0
 mov byte [ul_boot_active50],1
 mov ebp,esp
 mov esp,NATIVE_STACK_TOP
 sub esp,12
 push edx
 call [ul_boot_module50+eax]
 mov esp,ebp
 mov byte [ul_boot_active50],0
 mov dl,[ul_boot_saved_scheduler50]
 mov [scheduler_active],dl
 mov [esp+28],eax
 popad
 popfd
 ret
.bad:
 mov dword [esp+28],-1
 popad
 popfd
 ret
%else
ul_boot_test50:
 pushfd
 cli
 pushad
 cmp dword [ul_boot_module50],0x35424c55 ; ULB5
 jne .bad
 cmp dword [ul_boot_module50+4],1
 jne .bad
 mov eax,[page_directory]
 mov [ul_boot_env50],eax
 mov al,[scheduler_active]
 mov [ul_boot_saved_scheduler50],al
 mov byte [scheduler_active],0
 mov byte [ul_boot_active50],1
 mov ebp,esp
 mov esp,NATIVE_STACK_TOP ; native boot stack, 32 KiB below optional asset region
 sub esp,12
 push dword ul_boot_env50
 call [ul_boot_module50+8]
 mov esp,ebp
 mov byte [ul_boot_active50],0
 mov dl,[ul_boot_saved_scheduler50]
 mov [scheduler_active],dl
 cmp eax,1
 je .done
 cmp eax,2
 je .done
.bad:
 mov esi,ul_boot_error50
 call debug_string
.done:
 popad
 popfd
 ret

%endif

; cdecl callbacks for PMM. Existing routines preserve callee-saved GPRs.
ul_boot_pa50:
 call alloc_page
 ret

ul_boot_pf50:
 mov eax,[esp+8]
 call free_page
 ret
align 4

ul_boot_env50:
 dd 0,U_TSS+4,idt_table,ul_boot_pa50,ul_boot_pf50,pmm_free,pmm_total,timer_ticks,PMM_BITMAP_BASE
%ifdef SHELL54
 dd wm_messagebox193
%else
 dd 0
%endif
ul_boot_active50 db 0
ul_boot_saved_scheduler50 db 0
ul_boot_error50 db 'UL50 BOOT TEST ERROR',10,0
