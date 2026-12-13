; Private text-mode cdecl bridge. Embedded in the relocated kernel by build.py.
; All calls are boot/idle-only; NC_ENTER uses the existing native stack.
textui30_init:
 pushad
%ifdef SHELL54
 call ul_shell_start54
 cmp eax,1
 jne .bad
%else
 cmp dword [TEXTUI_BASE],0x31495554 ; TUI1
 jne .bad
 cmp dword [TEXTUI_BASE+4],4
 jne .bad
 call textui30_map_state
 jc .memory_bad
 NC_ENTER
 call [TEXTUI_BASE+8]
 NC_EXIT
%endif
 mov byte [textui30_ready],1
 mov dword [textui30_last_cursor],-2
 ; Disable attribute blink, enabling all 16 background colors. Preserve
 ; the remaining VGA attribute controller mode bits and re-enable display.
 mov dx,0x3da
 in al,dx
 mov dx,0x3c0
 mov al,0x30
 out dx,al
 inc dx
 in al,dx
 and al,0xf7
 dec dx
 out dx,al
 mov dx,0x3da
 in al,dx
 mov dx,0x3c0
 mov al,0x20
 out dx,al
 ; VGA mode 3: derive underline scan lines from the current character height.
 mov dx,0x3d4
 mov al,9
 out dx,al
 inc dx
 in al,dx
 and al,31
 mov [textui30_end],al
 cmp al,2
 jb .small
 sub al,2
.small:
 mov [textui30_start],al
 mov al,[textui30_end]
 mov ah,al
 dec dx
 mov al,0x0b
 out dx,al
 inc dx
 mov al,ah
 out dx,al
 call textui30_present
 mov esi,textui30_ok
 call debug_string
 popad
 clc
 ret
%ifndef SHELL54
.memory_bad:
 mov esi,textui30_mem_error
 call debug_string
 popad
 stc
 ret
%endif
.bad:
 mov esi,textui30_missing
 call debug_string
 popad
 stc
 ret

 ; Allocate/map the NOLOAD text UI state. Only the text boot target calls this.
 ; No conventional-memory staging or disk-image sector changes.
%ifndef SHELL54
textui30_map_state:
 pushfd
 cli
 pushad
 mov ebx,TEXTUI_STATE_BASE
.next:
 call alloc_page
 jc .rollback
 mov edx,eax
 mov eax,ebx
 call map_page
 jc .free_new
 add ebx,4096
 cmp ebx,TEXTUI_STATE_END
 jb .next
 popad
 popfd
 clc
 ret
.free_new:
 mov eax,edx
 call free_page
.rollback:
 cmp ebx,TEXTUI_STATE_BASE
 je .failed
 sub ebx,4096
 mov eax,ebx
 call unmap_page
 jc .rollback
 mov eax,edx
 call free_page
 jmp .rollback
.failed:
 popad
 popfd
 stc
 ret

%endif

; EDI points to a complete common input event. Preserve all registers.
textui30_event:
 pushad
 cmp byte [textui30_ready],1
 jne .done
%ifdef SHELL54
 call ul_shell_event54
 cmp eax,-1
 jne .event_ok
 mov byte [textui30_ready],0
 call textui_draw
 jmp .done
.event_ok:
 cmp eax,5
 jne .gui219
 mov dword [environment_pending221],5
 jmp .done
.gui219:
 cmp eax,4
 jne .normal219
 mov byte [textui30_gui_pending219],1
 jmp .done
.normal219:
%else
 NC_ENTER
 sub esp,12
 push edi
 call [TEXTUI_BASE+12]
 NC_EXIT
%endif
 test eax,eax
 jz .wheel
 mov esi,textui30_open_msg
 cmp eax,1
 je .log_event
 mov esi,textui30_help_msg
 cmp eax,2
 je .log_event
 mov esi,textui30_help_error
.log_event:
 call debug_string
.wheel:
 ; One diagnostic marker for a real wheel event delivered to the text UI.
 cmp byte [textui30_wheel_seen],0
 jne .done
 cmp dword [edi],2
 jne .done
 test dword [edi+12],0xff00
 jz .done
 mov byte [textui30_wheel_seen],1
 mov esi,textui30_wheel_msg
 call debug_string
.done:
 popad
 ret

%ifdef SHELL54
; Serialized cooperative application tick after the native NIC idle poll.
textui30_idle70:
 pushad
 cmp byte [textui30_ready],1
 jne .done
 mov edi,textui30_tick70
 call textui30_event
.done:
 popad
 ret
align 4
textui30_tick70 dd 3,0,0,0
%endif
textui30_present:
%ifdef SHELL54
 ; SHELL32 submits its private surface through KERNEL32.DLL.
 ret
%else
 pushad
 cmp byte [textui30_ready],1
 jne .done
 NC_ENTER
 sub esp,12
 push dword 0xb8000
 call [TEXTUI_BASE+16]
 NC_EXIT
 cmp eax,[textui30_last_cursor]
 je .done
 mov [textui30_last_cursor],eax
 mov ebx,eax
 mov dx,0x3d4
 mov al,0x0a
 out dx,al
 inc dx
 mov al,[textui30_start]
 cmp ebx,1999
 jbe .enable
 or al,0x20 ; off-screen caret only
 out dx,al
 jmp .done
.enable:
 out dx,al
 dec dx
 mov al,0x0e
 out dx,al
 inc dx
 mov al,bh
 out dx,al
 dec dx
 mov al,0x0f
 out dx,al
 inc dx
 mov al,bl
 out dx,al
.done:
 popad
 ret

%endif

align 4
textui30_last_cursor dd -2
textui30_ready db 0
textui30_wheel_seen db 0
textui30_start db 13
textui30_end db 15
textui30_ok db 'TEXTUI READY',10,0
textui30_open_msg db 'TEXTUI EDITOR OPEN',10,0
textui30_help_msg db 'TEXTUI HELP OPEN',10,0
textui30_help_error db 'TEXTUI HELP CATALOG ERROR',10,0
textui30_missing db 'TEXTUI MODULE MISSING',10,0
textui30_mem_error db 'TEXTUI STATE RAM UNAVAILABLE',10,0
textui30_wheel_msg db 'TEXTUI WHEEL EVENT OK',10,0
