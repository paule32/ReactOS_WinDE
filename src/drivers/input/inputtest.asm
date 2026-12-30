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
 ; Selftest must not leave the simulated Z key held.
 mov al,0x95
 call input_key
 call input_pop
 jc .bad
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
; Drain queue in idle. Never echo interactive shell input to debugcon.
input_idle:
 pushad
%ifdef SHELL54
 ; A cursor-only yield preserved the input order by consuming only the
 ; motion prefix. Notify the focused client once at the final position.
 cmp byte [input_replay357],0
 je .no_replay357
 mov byte [input_replay357],0
 cmp dword [BI+BI_TARGET],BOOT_TARGET_DESKTOP
 jne .no_replay357
 mov edi,input_replay_event357
 call wm_input
.no_replay357:
%endif
%if STAGE >= 28
 mov ebp,32
%endif
.loop:
%if STAGE >= 28
 test ebp,ebp
 jz .done
 dec ebp
%endif
%if STAGE >= 30
%ifdef SHELL54
 cmp dword [environment_pending221],0
 jne .done
%endif
%endif
 ; Refresh pending break events before dispatching older make/repeat events.
 call ps2_poll200
%if STAGE >= 30
%ifdef NATIVE28
 cmp dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI
 jne .poll_done200
 cmp dword [BI+BI_VIDEO],0
 jne .poll_done200
 call usb30_idle
.poll_done200:
%endif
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
%ifdef SHELL54
 cmp byte [textui30_gui_pending219],0
 jne .done
%endif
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
 je .retro_key173
 cmp dword [BI+BI_TARGET],BOOT_TARGET_C64
 jne .not_retro_key173
.retro_key173:
%ifdef NATIVE28
 call retro_wb_key173
%endif
 jmp .key_log
.not_retro_key173:
%endif
%ifdef NATIVE28
%if STAGE >= 30
%ifdef SHELL54
%ifdef RDP_TRAY280
 call rdp_key279
 jc .key_log
%endif
 call popup_key383
 jc .key_log
 call desk_key237
 jc .key_log
 ; A keyboard action can close/change a dialog or move focus.
 test dword [edi+12],1
 jnz .no_cancel167
 call btn_cancel167
 call dlg_button_cancel167
 call frame_cancel221
.no_cancel167:
%endif
%ifdef SHELL54
 cmp byte [wm_switch_active154],0
 jne .global_switch169
 call launch_message_key160
 jc .key_log
.global_switch169:
%endif
 call wm_switch_key154
 jc .key_log
 call ed_modal_key158
 jc .key_log
 call wm_alt_close164
 jc .key_log
 call ed_alt_close158
 jc .key_log
 call sh_key155
 jc .key_log
 call wm_menu_key
 jc .key_log
 call console_key
 jc .key_log
 call ed_key158
 jc .key_log
 call sm_extra_key155
 jnc .not_extra169
%ifdef SHELL54
 mov eax,[wm_focus]
 cmp eax,4
 jb .key_log
 cmp eax,WM_MAX155
 ja .key_log
 cmp byte [sm_window_kind155+eax-1],7
 je .loop
%endif
 jmp .key_log
.not_extra169:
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
%ifndef SHELL54
 out 0xe9,al
%endif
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
 je .amiga_mouse
%endif
 call gfx_mouse_event
%if STAGE >= 26
 call wm_input
%endif
%if STAGE >= 30
 jmp .mouse_done
.amiga_mouse:
 ; Common relative HID/PS2 event, dispatched to active retro target.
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
 je .retro_finish185
 cmp dword [BI+BI_TARGET],BOOT_TARGET_C64
 jne .desktop_finish
.retro_finish185:
%ifdef NATIVE28
 call retro_tick181
%endif
 jmp .finish
.desktop_finish:
%endif
 cmp byte [comp_ready],1
 jne .finish
%if STAGE >= 30
 call wm_cursor_update
%ifdef SHELL54
 ; Publish latency-sensitive controls before the cooperative background
 ; process slice (e.g. FTP/disk activity). Do not defer the slice itself.
 cmp byte [comp_dirty],12
 jne .urgent_task239
 mov byte [comp_dirty],0
 call cal_fast239
 mov byte [comp_cursor_dirty],0
 jmp .urgent_done239
.urgent_task239:
 cmp byte [comp_dirty],13
 jne .urgent_done239
 mov byte [comp_dirty],0
 call task_fast239
 mov byte [comp_cursor_dirty],0
.urgent_done239:
%endif
 call sh_clock_tick155
%ifdef SHELL54
 ; Publish a pending cursor before a disk/PE slice. A later dirty frame
 ; keeps its own paint request and can still be published in this pass.
 cmp byte [comp_cursor_dirty],1
 jne .cursor_before_work357
 cmp byte [comp_first],1
 jne .cursor_before_work357
 mov byte [comp_cursor_dirty],0
 call comp_present_cursor
.cursor_before_work357:
 ; Run a single cooperative process slice, including minimized windows.
 ; Do not invalidate the shared drag snapshot while capture is active.
 cmp byte [wdm_ready153],1
 jne .no_graph_tick160
 cmp dword [wm_drag],0
 jne .capture_watch351
 cmp dword [wm_resize_id],0
 jne .capture_watch351
 pushad
 call mdi_service242
 call ul_graph_tick160
 cmp eax,4
 jb .graph_done160
 cmp eax,WM_MAX155
 jbe .graph_dirty160
 cmp eax,0x104
 jb .graph_done160
 cmp eax,0x100+WM_MAX155
 ja .graph_done160
 sub eax,0x100
 call wm_destroy
 mov byte [comp_dirty],1
 jmp .graph_done160
.graph_dirty160:
 cmp byte [sm_window_kind155+eax-1],7
 jne .graph_full164
 call ed_mark161
 jmp .graph_done160
.graph_full164:
 call wm_geometry_dirty
.graph_done160:
 popad
 jmp .no_graph_tick160
.capture_watch351:
 ; Normal graph tick handles trials; while capture suppresses it, run only
 ; the bounded kernel-mode watchdog (not a guest).
 call ul_video_tick351
.no_graph_tick160:
%endif
%endif
%ifdef SHELL54
 cmp byte [comp_relayout392],0
 je .same_layout392
 mov byte [comp_dirty],1
.same_layout392:
%endif
 cmp byte [comp_dirty],0
 je .cursor
%if STAGE >= 30
%ifdef SHELL54
%ifdef RDP_TRAY280
 ; Background paints must preserve the open flyout.
 cmp dword [rdp_page279],0
 je .no_rdp279
 mov byte [comp_dirty],1
.no_rdp279:
%endif
 cmp byte [comp_dirty],14
 jne .not_mdi242
 mov byte [comp_dirty],0
 call mdi_fast242
 jmp .painted
.not_mdi242:
 cmp byte [comp_dirty],12
 jne .task_next239
 mov byte [comp_dirty],0
 call cal_fast239
 jmp .painted
.task_next239:
 cmp byte [comp_dirty],13
 jne .desk_next239
 mov byte [comp_dirty],0
 call task_fast239
 jmp .painted
.desk_next239:
 cmp byte [comp_dirty],10
 jne .font_next237
 mov byte [comp_dirty],0
 call desk_publish237
 jmp .painted
.font_next237:
 cmp byte [comp_dirty],11
 jne .font_done237
 mov byte [comp_dirty],0
 call font_fast237
 jmp .painted
.font_done237:
 cmp byte [comp_dirty],9
 jne .network_next222
 mov byte [comp_dirty],0
 call net_fast222
 jmp .painted
.network_next222:
 cmp byte [comp_dirty],8
 jne .explorer_next169
 mov byte [comp_dirty],0
 call exp_fast169
 jmp .painted
.explorer_next169:
 cmp byte [comp_dirty],7
 jne .system_next164
 mov byte [comp_dirty],0
 call wm_system_fast164
 jmp .painted
.system_next164:
 cmp byte [comp_dirty],5
 jne .editor_dirty161
 mov byte [comp_dirty],0
 call wm_menu_fast161
 jmp .painted
.editor_dirty161:
 cmp byte [comp_dirty],6
 jne .menu_dirty161
 mov byte [comp_dirty],0
 call ed_fast_paint161
 jmp .painted
.menu_dirty161:
%endif
 cmp byte [comp_dirty],4
 jne .check_console157
 mov byte [comp_dirty],0
 call sm_fast_paint157
 jmp .painted
.check_console157:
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

%ifdef SHELL54
; Cooperative load/transfer callback on the supervisor stack. Consume only
; the contiguous motion-only prefix. Do not dispatch mouse buttons, keys,
; desktop actions or guest code. The normal consumer owns those events.
input_cursor_yield357:
 pushfd
 cli
 pushad
 cmp byte [comp_ready],1
 jne .done
 cmp byte [comp_first],1
 jne .done
 cmp byte [gfx_active],1
 jne .done
 cmp dword [BI+BI_TARGET],BOOT_TARGET_DESKTOP
 jne .done
 mov eax,[gfx_base]
 cmp eax,[comp_hw_base]
 jne .done
 cmp dword [wm_button],0
 jne .done
 cmp dword [wm_drag],0
 jne .done
 cmp dword [wm_resize_id],0
 jne .done
 cmp dword [mdi_capture_id240],0
 jne .done
 call ps2_poll200
 mov ebp,8
.next:
 mov edi,input_yield_event357
 call input_take_motion357
 jc .publish
 call gfx_mouse_event
 mov byte [input_replay357],1
 dec ebp
 jnz .next
.publish:
 cmp byte [comp_cursor_dirty],0
 je .done
 mov byte [comp_cursor_dirty],0
 mov byte [input_yield_active357],1
 call comp_present_cursor
 mov byte [input_yield_active357],0
.done:
 popad
 popfd
 ret

; The caller holds IRQ exclusion across peek and pop.
input_take_motion357:
 push eax
 mov eax,[input_tail]
 cmp eax,[input_head]
 je .blocked
 shl eax,4
 cmp dword [input_queue+eax],2
 jne .blocked
 cmp dword [input_queue+eax+12],0
 jne .blocked
 pop eax
 jmp input_pop
.blocked:
 pop eax
 stc
 ret

align 4
input_yield_event357 times 4 dd 0
input_replay_event357 dd 2,0,0,0
input_replay357 db 0
input_yield_active357 db 0
%endif
