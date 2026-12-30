; Private desktop renderer, cursor hidden for all redraws.
wm_draw_one:
 pushad
%if STAGE >= 28
 call sh_visible
%else
 call wm_get
%endif
 jc .done
 mov ebp,eax
 mov eax,[edi+WM_X]
 mov ebx,[edi+WM_Y]
 mov ecx,[edi+WM_W]
 mov esi,[edi+WM_H]
%if STAGE >= 28
 mov dx,0xc618
 call gfx_fillrect
 call wm_bevel
 call comp_decor
%if STAGE >= 30
 cmp dword [edi+WM_H],44
 jb .done
 cmp ebp,3
 jne .not_console
 call console_draw
 jmp .menu
.not_console:
 cmp ebp,4
 jb .not_extra155
%ifdef SHELL54
 call ed_alias_draw166
 jc .dialog_frame166
%endif
 call ed_draw158
 jc .menu
 call wm_extra_draw155
 jmp .menu
.not_extra155:
%endif
%ifdef NATIVE28
 cmp ebp,1
 jne .native_done
 cmp byte [native_view],0
 je .native_done
 call native_draw
.native_done:
%endif
%else
 mov dx,0xffff
 call gfx_fillrect
 mov dx,0x4208
 call gfx_rectangle
 mov esi,22
 mov dx,0x8410
 cmp ebp,[wm_focus]
 jne .bar
 mov dx,0x001f
.bar: call gfx_fillrect
 add eax,8
 add ebx,7
 mov esi,[edi+WM_TITLE]
 mov dx,0xffff
 call gfx_textout
 mov eax,[edi+WM_X]
 add eax,[edi+WM_W]
 sub eax,18
 mov ebx,[edi+WM_Y]
 add ebx,4
 mov ecx,14
 mov esi,14
 mov dx,0xffff
 call gfx_fillrect
 add eax,4
 add ebx,3
 mov esi,wm_close_text
 xor edx,edx
 call gfx_textout
 mov eax,[edi+WM_X]
 add eax,12
 mov ebx,[edi+WM_Y]
 add ebx,36
 mov esi,wm_body
 call gfx_textout
%endif
%if STAGE >= 27
 cmp ebp,2
%if STAGE >= 30
 jne .menu
%else
 jne .done
%endif
 call dlg_draw
%if STAGE >= 30
 call dlg_extra_draw158
%endif
%endif
%if STAGE >= 30
.menu:
 call wm_menu_bar
%ifdef SHELL54
.dialog_frame166:
 ; Restore frame if a clipped control intersects the border.
 mov eax,[edi+WM_X]
 mov ebx,[edi+WM_Y]
 mov ecx,[edi+WM_W]
 mov esi,[edi+WM_H]
 call wm_bevel
%endif
%endif
.done: popad
 ret

wm_paint:
 pushad
%if STAGE >= 30
 ; A full paint invalidates the Start-menu/drag shared snapshot.
 mov byte [sm_cache_valid157],0
%ifdef SHELL54
 mov byte [app_menu_cache161],0
 mov byte [app_menu_uncached161],0
%endif
 ; Full paint may supersede a queued text-only invalidation.
 cmp byte [console_client_pending152],0
 je .no_console_pending152
 mov byte [comp_valid+2],0
 mov byte [console_client_pending152],0
.no_console_pending152:
%endif
 cmp byte [gfx_active],1
 jne .done
%if STAGE >= 28
 call comp_target
%else
 call gfx_cursor_hide
%endif
%if STAGE >= 28
 call sh_background
%else
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov dx,0xc71f
 call gfx_fillrect
%endif
%if STAGE >= 30
 xor esi,esi
.zdraw:
 movzx eax,byte [wm_zorder+esi]
 cmp eax,[wm_focus]
 je .znext
 call wm_covered157
 jc .znext
 call comp_window
.znext:
 inc esi
 cmp esi,WM_MAX155
 jb .zdraw
 call comp_move_snapshot
 mov eax,[wm_focus]
 call comp_window
%ifdef SHELL54
 call wm_menu_capture161
%endif
 call wm_menu_overlay
 call wm_system_draw
 call console_context_draw
%else
 mov eax,[wm_focus]
 test eax,eax
 jz .cursor
 xor eax,3
%if STAGE >= 28
 call comp_window
 mov eax,[wm_focus]
 call comp_window
%else
 call wm_draw_one
 mov eax,[wm_focus]
 call wm_draw_one
%endif
%endif
.cursor:
%if STAGE >= 28
%if STAGE >= 30
 cmp byte [sh_menu],1
 jne .no_menu_snapshot157
 call sm_cache_capture157
.no_menu_snapshot157:
%endif
 call sh_paint
%ifdef RDP_TRAY280
 call rdp_paint279
%endif
%if STAGE >= 30
 call wm_switch_draw154
%ifdef SHELL54
 call launch_message_draw160
%endif
 call wm_cursor_update
%ifdef SHELL54
 mov byte [comp_relayout392],0
%endif
%endif
 call comp_present
%else
 call gfx_cursor_show
%endif
.done: popad
 ret
%if STAGE >= 30
; EAX candidate. CF only if wholly covered by the opaque focused window.
; Drag capture still needs every underlying surface for exposed strips.
wm_covered157:
 pushad
 cmp dword [wm_drag],0
 jne .no
 call sh_visible
 jc .no
 mov ebp,edi
 mov eax,[wm_focus]
 call sh_visible
 jc .no
 mov eax,[ebp+WM_X]
 cmp eax,[edi+WM_X]
 jb .no
 add eax,[ebp+WM_W]
 mov ecx,[edi+WM_X]
 add ecx,[edi+WM_W]
 cmp eax,ecx
 ja .no
 mov eax,[ebp+WM_Y]
 cmp eax,[edi+WM_Y]
 jb .no
 add eax,[ebp+WM_H]
 mov ecx,[edi+WM_Y]
 add ecx,[edi+WM_H]
 cmp eax,ecx
 ja .no
 popad
 stc
 ret
.no: popad
 clc
 ret
%endif
; EDI input event; mouse already moved by gfx_mouse_event.
wm_input:
 pushad
 cmp byte [gfx_active],1
 jne .done
 cmp dword [edi],2
 jne .key
%if STAGE >= 30
%ifdef SHELL54
 call desk_capture_event237
 jc .done
 call font_capture_event237
 jc .done
 call launch_message_mouse160
 jc .done
 call frame_event221
 jc .done
%endif
 call dlg_button_event154
 jc .done
%ifdef SHELL54
 call btn_event167
 jc .done
%endif
 call wm_switch_mouse154
 jc .done
 call ed_modal_mouse158
 jc .done
%ifdef SHELL54
 call scroll_capture166
 jc .done
%ifdef RDP_TRAY280
 call rdp_mouse279
 jc .done
%endif
 call popup_mouse383
 jc .done
 call ed_hover166
 call dlg_combo_hover168
 call mdi_right241
 jc .done
 call mdi_capture240
 jc .done
 call mdi_hover242
 call exp_capture168
 jc .done
 call ed_folder_mouse193
 jc .done
 call ed_mouse161
 jc .done
%endif
%endif
%if STAGE >= 28
 call sh_update_hover
%endif
 %if STAGE >= 30
 call console_wheel153
 jc .done
 call console_right_event
 jnc .no_context
 call wm_menu_close
 jmp .redraw
.no_context:
 test dword [edi+12],1
 jnz .no_menu_hover
 call wm_menu_hover
 call wm_system_hover164
.no_menu_hover:
%endif
 mov eax,[edi+12]
 and eax,1
 mov edx,[wm_button]
 mov [wm_button],eax
 test eax,eax
 jz .release
 test edx,edx
 jnz .drag
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
%if STAGE >= 30
 call console_context_click
 jc .redraw
%endif
 %if STAGE >= 28
 call sh_click
%if STAGE >= 30
 jnc .shell_pass
 call wm_click_reset
 call wm_menu_close
 mov dword [wm_system_menu],0
 cmp byte [comp_dirty],4
 je .done
%ifdef SHELL54
 cmp byte [comp_dirty],13
 je .done
%endif
 cmp byte [comp_dirty],0
 je .done
 jmp .redraw
.shell_pass:
 call wm_system_click
 jc .redraw
 call wm_menu_click
 jc .menu_done161
%else
 jc .redraw
%endif
%endif
 call wm_hit
 test eax,eax
%if STAGE >= 30
 jnz .window_hit
 call desktop_shortcut155
%ifdef SHELL54
 jc .done
%else
 jc .redraw
 call desktop_icon_press
 jc .redraw
%endif
 call wm_click_reset
 jmp .done
.window_hit:
%ifdef SHELL54
 cmp eax,[save_owner362]
 jne .dispatch362
 call wm_raise
 call wm_click_reset
 jmp .redraw
.dispatch362:
%endif
 cmp eax,[wm_focus]
 je .same_focus152
 mov byte [comp_dirty],1
.same_focus152:
 call wm_raise
%else
 jz .done
 mov [wm_focus],eax
%endif
 call wm_get
%if STAGE >= 30
 call wm_system_icon_press
 jc .redraw
%ifdef SHELL54
 call wm_frame_press153
%else
 call wm_frame_press
%endif
 jnc .frame_pass
 call wm_click_reset
 jmp .redraw
.frame_pass:
%ifdef SHELL54
 call ed_dialog_click166
 jc .done
%endif
 call wm_menu_bar_press
 jc .menu_done161
%endif
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,22
%if STAGE >= 27
 jb .title
%if STAGE >= 30
 call wm_click_reset
 cmp eax,3
 jne .not_console_input
 call console_mouse_press
 jmp .done
.not_console_input:
%ifdef SHELL54
 call panel_click159
 jnc .panel_pass166
 cmp byte [comp_dirty],14
 je .done
 cmp byte [comp_dirty],12
 je .done
 cmp byte [comp_dirty],11
 je .done
 cmp byte [comp_dirty],6
 je .done
 cmp byte [comp_dirty],8
 je .done
 cmp byte [comp_dirty],9
 je .done
 cmp byte [comp_dirty],0
 je .done
 jmp .redraw
.panel_pass166:
%endif
%endif
%ifdef NATIVE28
 cmp eax,1
 jne .native_menu_done
 cmp byte [native_view],1
 jne .native_menu_done
%if STAGE >= 29
 cmp byte [exp_active],1
 jne .font_menu
 cmp ebx,29
 jb .redraw
 cmp ebx,42
 jae .exp_rows
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 cmp eax,10
 jb .redraw
 cmp eax,52
 jb .exp_up
 cmp eax,106
 jb .exp_prev
 cmp eax,160
 jb .exp_next
 cmp eax,232
 jb .exp_refresh
 cmp eax,280
 jae .redraw
 mov eax,0x100
 jmp .native_action
.exp_up: mov eax,'u'
 jmp .native_action
.exp_prev: mov eax,'p'
 jmp .native_action
.exp_next: mov eax,'n'
 jmp .native_action
.exp_refresh: mov eax,'r'
 jmp .native_action
.exp_rows:
 cmp byte [exp_preview],0
 jne .redraw
 cmp ebx,65
 jb .redraw
 sub ebx,65
 mov eax,ebx
 xor edx,edx
 mov ecx,18
 div ecx
 cmp eax,10
 jae .redraw
 add eax,'0'
 jmp .native_action
.font_menu:
%endif
 ; Viewer menu row, window-local coordinates.
 cmp ebx,29
 jb .redraw
 cmp ebx,42
 jae .native_rows
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 cmp eax,10
 jb .redraw
 cmp eax,94
 jb .native_open
 cmp eax,178
 jb .native_install
 cmp eax,244
 jb .native_fonts
 cmp eax,290
 jae .redraw
 mov eax,0x100 ; explicit Close, unlike Escape in the file picker
 jmp .native_action
.native_rows:
 cmp byte [native_picker],1
 jne .redraw
 cmp ebx,65
 jb .redraw
 sub ebx,65
 mov eax,ebx
 xor edx,edx
 mov ecx,18
 div ecx
 cmp eax,[native_count]
 jae .redraw
 add eax,'0'
 jmp .native_action
.native_fonts: mov eax,'l'
 jmp .native_action
.native_open: mov eax,'f'
 jmp .native_action
.native_install: mov eax,'i'
.native_action: call native_action
 jmp .redraw
.native_menu_done:
%endif
 cmp eax,2
 jne .redraw
%if STAGE >= 30
 call dlg_extra_click158
 jc .redraw
%endif
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call dlg_hit
 test eax,eax
 jz .redraw
%if STAGE >= 30
 cmp eax,2
 jne .dlg_immediate154
 mov byte [dlg_button_state154],1
 call dlg_button_dirty154
 jmp .done
.dlg_immediate154:
%endif
 call dlg_post
 call dlg_dispatch
 jmp .redraw
.title:
%else
 jae .redraw
%endif
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
%if STAGE >= 30
 call wm_double_click
 jnc .not_double
%ifdef SHELL54
 call wm_toggle_max153
%else
 call wm_toggle_max
%endif
 jmp .redraw
.not_double:
 call wm_is_maximized
 jc .redraw
%else
 mov edx,[edi+WM_W]
 sub edx,18
 cmp ecx,edx
 jb .capture
 call wm_destroy
 jmp .redraw
%endif
.capture:
%if STAGE >= 30
 mov byte [wm_drag_moved152],0
%endif
 mov [wm_drag],eax
 mov [wm_dx],ecx
 mov [wm_dy],ebx
 jmp .redraw
.drag:
%if STAGE >= 30
 call wm_click_motion
 call desktop_icon_motion
 jc .redraw
 call console_mouse_motion
 jc .done
 cmp dword [wm_resize_id],0
 je .move_drag
%ifdef SHELL54
 call wm_resize_update153
%else
 call wm_resize_update
%endif
 jmp .done
.move_drag:
%ifdef SHELL54
 call wm_move_pointer153
%else
 call wm_move_pointer152
%endif
 jmp .done
%else
 mov eax,[wm_drag]
 test eax,eax
 jz .done
 mov ebx,[gfx_cursor_x]
 sub ebx,[wm_dx]
 jns .x
 xor ebx,ebx
.x: mov ecx,[gfx_cursor_y]
 sub ecx,[wm_dy]
 jns .y
 xor ecx,ecx
.y: call wm_get
 jc .release
%if STAGE >= 28
 mov edx,779
%else
 mov edx,800
 sub edx,[edi+WM_W]
%endif
 cmp ebx,edx
 jbe .xok
 mov ebx,edx
.xok:
%if STAGE >= 28
 mov edx,545
%else
 mov edx,600
 sub edx,[edi+WM_H]
%endif
 cmp ecx,edx
 jbe .yok
 mov ecx,edx
.yok:
%if STAGE >= 28
 cmp ebx,[edi+WM_X]
 jne .move
 cmp ecx,[edi+WM_Y]
 je .done
.move:
%endif
 call wm_move
 jmp .redraw
%endif
.release:
%if STAGE >= 30
 call wm_click_motion
 call desktop_icon_motion
 mov byte [desktop_icon_capture],0
 call console_mouse_motion
 mov byte [console_scroll_capture],0
 mov byte [console_select_capture],0
 ; Apply final pointer delta even when release arrives with motion.
 cmp dword [wm_resize_id],0
 je .clear_capture
%ifdef SHELL54
 call wm_resize_update153
%else
 call wm_resize_update
%endif
.clear_capture:
 mov dword [wm_resize_id],0
 mov dword [wm_resize_edges],0
 cmp dword [wm_drag],0
 je .no_drag_release152
 ; Flush a final sub-threshold delta only if the drag actually started.
%ifdef SHELL54
 call wm_move_pointer153
%else
 call wm_move_pointer152
%endif
 mov byte [comp_dirty],1
.no_drag_release152:
%endif
 mov dword [wm_drag],0
%if STAGE >= 30
 call console_drag_finish
%endif
 jmp .done
.key:
 cmp dword [edi],1
 jne .done
 cmp dword [edi+8],9
 jne .done
%if STAGE >= 30
 ; Alt+Tab is handled before menus/console in input_idle, never plain Tab.
 jmp .done
%else
 mov eax,[wm_focus]
 test eax,eax
 jz .done
 xor eax,3
%if STAGE >= 28
 call sh_visible
%else
 call wm_get
%endif
 jc .done
 mov [wm_focus],eax
%endif
.menu_done161:
%ifdef SHELL54
 cmp byte [comp_dirty],11
 je .done
 cmp byte [comp_dirty],5
 je .done
%endif
.redraw:
%if STAGE >= 28
 mov byte [comp_dirty],1
%else
 call wm_paint
%endif
.done: popad
 ret
%if STAGE >= 30
; Max-axis threshold: publish after >=8 px in either direction. On release
; apply the exact final position if movement has already started. A click
; with less than 8 px jitter does not move the window.
wm_move_pointer152:
 pushad
 mov eax,[wm_drag]
 test eax,eax
 jz .done
 call wm_get
 jc .done
 mov ebx,[gfx_cursor_x]
 sub ebx,[wm_dx]
 jns .x
 xor ebx,ebx
.x:
 cmp ebx,[comp_max_x352]
 jbe .y
 mov ebx,[comp_max_x352]
.y:
 mov ecx,[gfx_cursor_y]
 sub ecx,[wm_dy]
 jns .yc
 xor ecx,ecx
.yc:
 cmp ecx,[comp_max_y352]
 jbe .threshold
 mov ecx,[comp_max_y352]
.threshold:
 mov edx,ebx
 sub edx,[edi+WM_X]
 jns .absx
 neg edx
.absx:
 mov esi,ecx
 sub esi,[edi+WM_Y]
 jns .absy
 neg esi
.absy:
 cmp edx,8
 jae .move
 cmp esi,8
 jae .move
 cmp dword [wm_button],0
 jne .done
 cmp byte [wm_drag_moved152],1
 jne .done
 or edx,esi
 jz .done
.move:
 mov byte [wm_drag_moved152],1
 call wm_move
 jc .done
 cmp byte [comp_dirty],0
 jne .done
 mov byte [comp_dirty],2
.done:
 popad
 ret
wm_drag_moved152 db 0
%endif
wm_button dd 0
wm_drag dd 0
wm_dx dd 0
wm_dy dd 0
wm_close_text db 'X',0
wm_body db 'HELLO FROM USER32!',0
