; Opt-in only. C module is linked at the aligned end of the raw NASM image.
; All work serialized with the existing kernel scheduler disabled.
%ifdef SHELL54
; C boot API v5: one persistent process, serialized calls from input_idle.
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

 ; Both desktop entry paths call this once the real framebuffer is bound.
ul_video_restore394:
 pushad
 mov eax,44
 mov edx,394
 call ul_shell_call54
 cmp byte [comp_relayout392],0
 je .done
 mov byte [comp_dirty],0
 call wm_paint
.done:
 popad
 ret

ul_video_tick351:
 pushad
 cmp byte [ul_boot_active50],0
 jne .done
 mov eax,[timer_ticks]
 cmp eax,[ul_video_last351]
 je .done
 mov [ul_video_last351],eax
 mov eax,44
 mov edx,351
 call ul_shell_call54
.done:
 popad
 ret
align 4
ul_video_last351 dd -1

ul_graph_tick160:
 mov eax,44
 xor edx,edx
 ; Dispatch the real graph tick; never fall through into video present.
 jmp ul_shell_call54

; Called from IRQ-enabled kernel idle after input, drawing and network.
; A pending ATA command gets another slice without waiting for IRQ0.
ul_ftp_idle370:
 pushad
 mov eax,44
 mov edx,370
 call ul_shell_call54
 cmp eax,1
 sete byte [ul_disk_pending370]
 popad
 ret
ul_disk_pending370 db 0

; The raw legacy ATA reader normally runs at boot only. If it is used while
; an FTP worker owns the primary channel, finish that transaction first.
ul_ftp_disk_fence370:
 cmp byte [ul_disk_pending370],0
 je .done
 pushad
 mov eax,44
 mov edx,371
 call ul_shell_call54
 popad
.done:
 ret

; Skip nested supervisor calls and non-kernel address spaces.
ul_video_present280:
 pushfd
 cli
 cmp byte [ul_boot_active50],0
 jne .skip
 mov eax,cr3
 cmp eax,[page_directory]
 jne .skip
 mov eax,64
 call ul_shell_call54
.skip:
 popfd
 ret

ul_shell_call54:
 pushfd
 cli
 pushad
 cmp dword [ul_boot_module50],0x35424c55
 jne .bad
 cmp dword [ul_boot_module50+4],5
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
 dd wm_messagebox193,ul_poll_break263
 dd ul_video_map275,ul_video_unmap275
 dd ul_pci_claim278,ul_pci_release278,ul_pci_size278,ul_video_stats296,ul_video_catalog351,input_cursor_yield357,cm_next,ul_video_prepare391,ul_video_bind391,BI_EDID,amiga_irq_callback
%else
 dd 0,0,0,0,0,0,0,0,0,0,0,0,0,0
%endif
%ifdef SHELL54
ul_video_stats296:
 push edi
 mov edi,[esp+8]
 call video292_snapshot
 pop edi
 ret
 ; cdecl int catalog(video351_catalog *out). Caller zeroes output.
; Only the BIOS LFB bound to the current compositor is verified.
ul_video_catalog351:
 cmp dword [BI+BI_VIDEO],1
 jne .bad
 cmp byte [comp_ready],1
 jne .bad
 call video258_get_mode
 jc .bad
 mov ecx,[esp+4]
 mov dword [ecx],432
 mov dword [ecx+4],2
 mov dword [ecx+8],1 ; BIOS
 mov dword [ecx+12],0 ; no live switch
 mov dword [ecx+16],1
 mov dword [ecx+20],0
 mov dword [ecx+24],-1 ; no verified PCI identity
 mov dword [ecx+28],0 ; boot scanout
 mov dword [ecx+32],1 ; mode ID
 mov edx,[comp_width259]
 mov [ecx+36],edx
 mov edx,[comp_height259]
 mov [ecx+40],edx
 mov edx,[eax+24]
 mov [ecx+44],edx
 mov edx,[comp_hw_pitch]
 mov [ecx+48],edx
 mov edx,[eax+28]
 mov [ecx+52],edx
 xor eax,eax
 ret
.bad:
 or eax,-1
 ret
; cdecl callbacks, kernel CR3 only, owner reserved for VMware.
ul_pci_claim278:
 push ebx
 mov eax,[esp+8]
 mov ebx,12
 call pci277_claim
 sbb eax,eax
 pop ebx
 ret
ul_pci_release278:
 push ebx
 mov eax,[esp+8]
 mov ebx,12
 call pci277_release
 sbb eax,eax
 pop ebx
 ret
ul_pci_size278:
 push ebx
 mov eax,[esp+8]
 mov ecx,2
 mov ebx,12
 call pci_size_bar272
 jc .fail
 mov ecx,[esp+12]
 mov [ecx],eax
 mov [ecx+4],edx
 xor eax,eax
 pop ebx
 ret
.fail:
 mov eax,-1
 pop ebx
 ret
ul_video_map275:
 push ebx
 mov edx,[esp+8]
 mov ecx,[esp+12]
 mov ebx,12
 call video273_claim_map
 jnc .done
 xor eax,eax
.done:
 pop ebx
 ret
ul_video_unmap275:
 push ebx
 mov ebx,12
 call video273_unmap_release
 sbb eax,eax
 pop ebx
 ret
; Called only on the supervisor stack, after switching back to kernel CR3.
; Allow pending device/timer IRQs with scheduling still suspended. Do not
; re-enter the desktop or switch to the already active native stack.
ul_poll_break263:
 pushfd
 pushad
 mov ebp,esp
 and esp,-16
 sub esp,16
 sti
 nop
 cli
 call ps2_poll200
 cmp byte [usb30_enabled],1
 jne .take
 mov esi,8
.usb:
 mov eax,[timer_ticks]
 mov [esp],eax
 mov dword [esp+4],usb30_event
 call [NATIVE_BASE+0x64]
 cmp eax,1
 jne .take
 mov eax,[usb30_event]
 mov ebx,[usb30_event+4]
 mov ecx,[usb30_event+8]
 mov edx,[usb30_event+12]
 call input_push
 dec esi
 jnz .usb
.take:
 call input_take_break263
 mov esp,ebp
 mov [esp+28],eax
 popad
 popfd
 ret
%endif
ul_boot_active50 db 0
ul_boot_saved_scheduler50 db 0
ul_boot_error50 db 'UL50 BOOT TEST ERROR',10,0
