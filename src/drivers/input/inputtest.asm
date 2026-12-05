input_selftest:
 pushfd
 cli
 mov al,0x15 ; German Z
 call input_key
 mov edi,input_test_event
 call input_pop
 jc .bad
 cmp dword [edi],1
 jne .bad
 cmp dword [edi+8],'z'
 jne .bad
 mov al,0x2a
 call input_key
 mov al,0x15
 call input_key
 mov al,0xaa
 call input_key
 mov edi,input_test_event
 call input_pop
 jc .bad
 call input_pop
 jc .bad
 cmp dword [edi+8],'Z'
 jne .bad
 call input_pop
 jc .bad
 mov al,0x29 ; Y sign, left button, sync
 call input_mouse
 mov al,5
 call input_mouse
 mov al,0xfd
 call input_mouse
 call input_pop
 jc .bad
 cmp dword [edi],2
 jne .bad
 cmp dword [edi+4],5
 jne .bad
 cmp dword [edi+8],3
 jne .bad
 cmp dword [edi+12],1
 jne .bad
 call input_pop
 jnc .bad
 mov esi,input_ok
 call debug_string
 popfd
 clc
 ret
.bad:
 mov esi,input_error
 call debug_string
 popfd
 stc
 ret
input_test_event times 16 db 0
input_ok db 'INPUT SELFTEST OK',10,0
input_error db 'INPUT SELFTEST ERROR',10,0
ps2_ok db 'PS2 INIT OK',10,0
ps2_error db 'PS2 INIT ERROR',10,0
; Drain queue in idle, show printable key presses in debug log.
input_idle:
 pushad
%if STAGE >= 28
 mov ebp,32
%endif
.loop:
%if STAGE >= 28
 test ebp,ebp
 jz .done
 dec ebp
%endif
 mov edi,input_test_event
 call input_pop
 jc .done
%if STAGE >= 30
%ifdef NATIVE28
 cmp dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI
 jne .normal_event
 cmp dword [BI+BI_VIDEO],0
 jne .normal_event
 call textui30_event
 cmp dword [edi],1
 je .key_log
 cmp dword [edi],2
 je .mouse_done
 jmp .loop
.normal_event:
%endif
%endif
 cmp dword [edi],1
 jne .mouse
%if STAGE >= 30
 ; Retro screens must never invoke Windows application handlers.
 cmp dword [BI+BI_TARGET],BOOT_TARGET_AMIGA
 je .key_log
 cmp dword [BI+BI_TARGET],BOOT_TARGET_C64
 je .key_log
%endif
%ifdef NATIVE28
%if STAGE >= 30
 call wm_switch_key154
 jc .key_log
 call sh_key155
 jc .key_log
 call wm_menu_key
 jc .key_log
 call console_key
 jc .key_log
 call sm_extra_key155
 jc .key_log
%endif
 call native_key
%endif
%if STAGE >= 26
 call wm_input
%endif
.key_log:
 mov eax,[edi+8]
 test eax,eax
 jz .loop
 out 0xe9,al
 cmp al,'z'
 jne .loop
 mov esi,input_key_marker
 call debug_string
 jmp .loop
.mouse:
%if STAGE >= 25
 cmp dword [edi],2
 jne .loop
%if STAGE >= 30
 ; Windows desktop receives the full common button/wheel ABI.
 cmp dword [BI+BI_TARGET],BOOT_TARGET_AMIGA
 je .amiga_mouse
 cmp dword [BI+BI_TARGET],BOOT_TARGET_C64
 je .loop
%endif
 call gfx_mouse_event
%if STAGE >= 26
 call wm_input
%endif
%if STAGE >= 30
 jmp .mouse_done
.amiga_mouse:
 and dword [edi+12],7 ; retro Workbench retains the legacy button ABI
%ifdef NATIVE28
 call retro_wb_event
%endif
.mouse_done:
%endif
%endif
 inc dword [input_mouse_events]
 cmp dword [input_mouse_events],1
 jne .loop
 mov esi,input_mouse_marker
 call debug_string
 jmp .loop
.done:
%if STAGE >= 28
%if STAGE >= 30
%ifdef NATIVE28
 cmp dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI
 jne .not_textui
 cmp dword [BI+BI_VIDEO],0
 jne .not_textui
 call textui30_present
 jmp .finish
.not_textui:
%endif
 cmp dword [BI+BI_TARGET],BOOT_TARGET_AMIGA
 jne .desktop_finish
 jmp .finish
.desktop_finish:
%endif
 cmp byte [comp_ready],1
 jne .finish
%if STAGE >= 30
 call wm_cursor_update
 call sh_clock_tick155
%endif
 cmp byte [comp_dirty],0
 je .cursor
%if STAGE >= 30
 cmp byte [comp_dirty],3
 jne .check_move152
 mov byte [comp_dirty],0
 call console_paint152
 jmp .painted
.check_move152:
 cmp byte [comp_dirty],2
 jne .full_paint
 mov byte [comp_dirty],0
 call comp_move_paint
 jmp .painted
.full_paint:
%endif
 mov byte [comp_dirty],0
 call wm_paint
%if STAGE >= 30
.painted:
%endif
 mov byte [comp_cursor_dirty],0
 jmp .finish
.cursor:
 cmp byte [comp_cursor_dirty],0
 je .finish
 mov byte [comp_cursor_dirty],0
 call comp_present_cursor
.finish:
%endif
 popad
 ret
input_mouse_events dd 0
input_key_marker db 'INPUT KEY Z OK',10,0
input_mouse_marker db 'INPUT MOUSE OK',10,0
