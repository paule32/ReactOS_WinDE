; Private Win95-style application menu bars. Menu geometry belongs to the
; window; popup is composed above its cached surface, below the shell.
APP_MENU_Y equ 23
APP_MENU_H equ 20
APP_MENU_TAB equ 38 ; legacy ABI/test constant; actual widths are measured
APP_MENU_W equ 168
APP_MENU_ROW equ 18
APP_MENU_COUNT equ 4
APP_MENU_CONTEXT168 equ 8

; Draw the inactive bar into the window's own packed surface (local coords).
wm_menu_bar:
%ifdef SHELL54
 cmp byte [sm_window_kind155+ebp-1],17
 jb .normal240
 ret
.normal240:
%endif
 pushad
 mov eax,4
 mov ebx,APP_MENU_Y
 mov ecx,[gfx_width]
 sub ecx,8
 mov esi,APP_MENU_H
 mov dx,WIN95_FACE
 call gfx_fillrect
 lea ebx,[ebx+esi-1]
 mov esi,1
 mov dx,WIN95_SHADOW
 call gfx_fillrect
 mov eax,[esp+8] ; window handle (saved EBP)
 mov [app_menu_draw_owner161],eax
 xor ebp,ebp
.tabs:
 mov eax,[app_menu_draw_owner161]
 mov ecx,ebp
 call wm_menu_heading161
 add eax,4
 mov ebx,APP_MENU_Y+2
 lea ecx,[eax+edx-8]
 xor edx,edx
 call ui_arial_normal221
 inc ebp
 mov eax,[app_menu_draw_owner161]
 call wm_menu_count168
 cmp ebp,edx
 jb .tabs
 popad
 ret

; EAX handle, ECX heading -> ESI title, EAX local x, EDX measured width.
; All other registers unchanged. Four pixels of padding on each side.
wm_menu_heading161:
 push ebx
 push edi
 push ebp
 mov ebp,eax
 xor ebx,ebx
 mov edi,4
.next:
 mov esi,[app_menu_titles+ebx*4]
 cmp ebp,4
 jb .normal168
 cmp ebp,WM_MAX155
 ja .normal168
 cmp byte [sm_window_kind155+ebp-1],6
 jne .calc168
 mov esi,[exp_menu_titles168+ebx*4]
 jmp .width
.calc168:
 cmp byte [sm_window_kind155+ebp-1],9
 jne .normal168
 mov esi,[calc_menu_titles168+ebx*4]
 jmp .width
.normal168:
 cmp ebp,4
 jb .width
 cmp ebp,WM_MAX155
 ja .width
 cmp byte [sm_window_kind155+ebp-1],1
 jne .width
%ifdef SHELL54
 mov esi,[rich_menu_titles215+ebx*4]
 push eax
 mov eax,ebp
 call ed_wordpad368
 pop eax
 jnc .width
 mov esi,[wordpad_menu_titles368+ebx*4]
%else
 cmp ebx,2
 jne .width
 mov esi,menu_options158
%endif
.width:
 call ui_arial_width221
 lea edx,[eax+8]
 cmp ebx,ecx
 je .done
 add edi,edx
 inc ebx
 jmp .next
.done:
 mov eax,edi
 pop ebp
 pop edi
 pop ebx
 ret
; EAX handle, ECX local pointer x -> ECX tab or CF outside headings.
wm_menu_tab_at161:
 push eax
 push ebx
 push edx
 push esi
 mov ebx,eax
 mov [app_menu_hit_x161],ecx
 xor ecx,ecx
.next:
 mov eax,ebx
 call wm_menu_heading161
 cmp [app_menu_hit_x161],eax
 jb .outside358
 add eax,edx
 cmp [app_menu_hit_x161],eax
 jb .found
 inc ecx
 mov eax,ebx
 call wm_menu_count168
 cmp ecx,edx
 jb .next
.outside358:
 stc
 jmp .out
.found: clc
.out:
 pop esi
 pop edx
 pop ebx
 pop eax
 ret

wm_menu_count168:
 mov edx,4
 cmp eax,4
 jb .done
 cmp eax,WM_MAX155
 ja .done
 cmp byte [sm_window_kind155+eax-1],6
 jne .calc
 mov edx,5
 ret
.calc: cmp byte [sm_window_kind155+eax-1],1
 jne .not_editor215
%ifdef SHELL54
 mov edx,5
 call ed_wordpad368
 jnc .editor_count368
 mov edx,8
.editor_count368:
%endif
 ret
.not_editor215: cmp byte [sm_window_kind155+eax-1],9
 jne .done
 mov edx,3
.done: ret

; EAX handle -> EAX index into the per-application table group.
wm_menu_kind:
 cmp eax,4
 jb .reserved155
 cmp byte [sm_window_kind155+eax-1],1
 jne .generic158
 mov eax,5
 ret
.generic158:
 xor eax,eax
 ret
.reserved155:
 cmp eax,3
 je .console
 cmp eax,2
 je .settings
 xor eax,eax
 cmp byte [native_view],1
 jne .done
 inc eax
 cmp byte [exp_active],1
 je .done
 inc eax
.done: ret
.settings: mov eax,3
 ret
.console: mov eax,4
 ret

; Recalculate the popup using the current window geometry. Reject a popup
; that cannot fit in the visible client area (including partially offscreen
; windows). Never paint over the taskbar or outside the owning window.
wm_menu_layout:
 pushad
 mov eax,[app_menu_owner]
 test eax,eax
 jz .bad
 cmp eax,[wm_focus]
 jne .bad
 cmp byte [sh_menu],0
 jne .bad
 cmp dword [wm_system_menu],0
 jne .bad
 cmp byte [console_menu],0
 jne .bad
 call sh_visible
 jc .bad
 mov ecx,[app_menu_tab]
 cmp ecx,APP_MENU_CONTEXT168
 ja .bad
 je .context161
 call wm_menu_count168
 cmp ecx,edx
 jae .bad
 cmp eax,4
 jb .normal168
 cmp byte [sm_window_kind155+eax-1],6
 jne .calc168
 mov esi,[exp_menu_groups168+ecx*4]
 jmp .table161
.calc168: cmp byte [sm_window_kind155+eax-1],9
 jne .normal168
 mov esi,[calc_menu_groups168+ecx*4]
 jmp .table161
.normal168:
%ifdef SHELL54
 cmp eax,4
 jb .wordpad378
 cmp byte [sm_window_kind155+eax-1],5
 jne .wordpad378
 test ecx,ecx
 jne .wordpad378
 mov esi,menu_reg_file378
 jmp .table161
.wordpad378:
 call ed_wordpad368
 jnc .usual_group368
 mov esi,[wordpad_menu_groups368+ecx*4]
 jmp .table161
.usual_group368:
%endif
 call wm_menu_kind
%ifdef SHELL54
 cmp eax,5
 jne .group215
 mov esi,[rich_menu_groups215+ecx*4]
 jmp .table161
.group215:
%endif
 shl eax,4
 mov esi,[app_menu_groups+eax+ecx*4]
 jmp .table161
.context161:
 mov esi,menu_editor_context161
%ifdef SHELL54
 cmp byte [app_menu_folder193],0
 je .table161
 mov esi,menu_folder193
%endif
.table161:
 mov [app_menu_table],esi
 call wm_menu_measure158
 mov edx,[esi]
 mov [app_menu_count],edx
 imul edx,APP_MENU_ROW
 add edx,4
 mov [app_menu_h],edx
 mov eax,[edi+WM_X]
 add eax,4
 mov ebx,[edi+WM_X]
 add ebx,[edi+WM_W]
 sub ebx,4
 cmp ebx,800
 jbe .right
 mov ebx,800
.right:
 sub ebx,[app_menu_w158]
 jc .bad
 cmp ebx,eax
 jb .bad
 push edx
 push ebx
 mov eax,[app_menu_owner]
 mov ecx,[app_menu_tab]
 cmp ecx,APP_MENU_CONTEXT168
 je .context_x161
 call wm_menu_heading161
 mov [app_menu_tab_w161],edx
 add eax,[edi+WM_X]
 mov ecx,eax
 jmp .x_ready161
.context_x161:
 mov ecx,[app_menu_context_x161]
 mov dword [app_menu_tab_w161],0
.x_ready161:
 pop ebx
 pop edx
 cmp ecx,800
 jae .bad
 mov [app_menu_tab_x],ecx
 push eax
 mov eax,ecx
 add eax,[app_menu_tab_w161]
 cmp dword [app_menu_tab],APP_MENU_CONTEXT168
 je .head_ok161
 mov esi,[edi+WM_X]
 add esi,[edi+WM_W]
 sub esi,4
 cmp eax,esi
 jbe .head_ok161
 pop eax
 jmp .bad
.head_ok161: pop eax
 cmp ecx,ebx
 jbe .x
 mov ecx,ebx
.x: mov [app_menu_x],ecx
 mov eax,[edi+WM_Y]
 add eax,APP_MENU_Y+APP_MENU_H
 cmp dword [app_menu_tab],APP_MENU_CONTEXT168
 jne .normal_y161
 mov eax,[app_menu_context_y161]
 mov ebx,[edi+WM_Y]
 add ebx,[edi+WM_H]
 sub ebx,4
 cmp ebx,SH_BAR
 jbe .ctx_bound161
 mov ebx,SH_BAR
.ctx_bound161:
 sub ebx,edx
 jc .bad
 cmp eax,ebx
 jbe .normal_y161
 mov eax,ebx
.normal_y161:
 mov [app_menu_y],eax
 add eax,edx
 cmp eax,SH_BAR
 ja .bad
 mov ebx,[edi+WM_Y]
 add ebx,[edi+WM_H]
 sub ebx,4
 cmp eax,ebx
 ja .bad
 popad
 clc
 ret
.bad: popad
 stc
 ret

wm_menu_close:
 cmp dword [app_menu_owner],0
 je .done
 mov dword [app_menu_owner],0
 call wm_menu_request161
.done: ret

; EAX handle, ECX heading index. No modification of caller registers.
wm_menu_open:
 pushad
 mov [app_menu_owner],eax
 mov [app_menu_tab],ecx
%ifdef SHELL54
 mov byte [app_menu_folder193],0
 cmp ecx,APP_MENU_CONTEXT168
 jne .not_folder193
 call ed_dtarget166
 jc .not_folder193
 mov byte [app_menu_folder193],1
.not_folder193:
%endif
 mov dword [app_menu_row],0
 mov dword [wm_system_menu],0
 mov byte [console_menu],0
 call wm_click_reset
 call wm_menu_layout
 jc .failed
 mov esi,app_menu_open_msg
 call debug_string
 jmp .dirty
.failed: mov dword [app_menu_owner],0
.dirty:
 call wm_menu_request161
 popad
 ret

; EAX window handle, EDI window record; CF if click lies in the menu bar.
wm_menu_bar_press:
 pushad
%ifdef SHELL54
 cmp byte [sm_window_kind155+eax-1],17
 jae .pass
%endif
 cmp dword [edi+WM_H],44
 jb .pass
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,APP_MENU_Y
 jb .pass
 cmp ebx,APP_MENU_Y+APP_MENU_H
 jae .pass
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 cmp ecx,4
 jb .pass
 mov edx,[edi+WM_W]
 sub edx,4
 cmp ecx,edx
 jae .pass
 call wm_menu_tab_at161
 jc .blank
 cmp eax,[app_menu_owner]
 jne .open
 cmp ecx,[app_menu_tab]
 jne .open
 call wm_menu_close
 jmp .used
.open: call wm_menu_open
 jmp .used
.blank: call wm_menu_close
.used: call wm_click_reset
 popad
 stc
 ret
.pass: popad
 clc
 ret

; EAX=x EBX=y -> EAX row, CF outside (includes the raised border).
wm_menu_hit_row:
 sub eax,[app_menu_x]
 cmp eax,2
 jb .bad
 mov ecx,[app_menu_w158]
 sub ecx,2
 cmp eax,ecx
 jae .bad
 sub ebx,[app_menu_y]
 cmp ebx,2
 jb .bad
 cmp ebx,[app_menu_h]
 jae .bad
 sub ebx,2
 mov eax,ebx
 xor edx,edx
 mov ecx,APP_MENU_ROW
 div ecx
 cmp eax,[app_menu_count]
 jae .bad
 clc
 ret
.bad: stc
 ret

; Mouse movement changes the highlighted row without invalidating the
; actual window surface. A move onto a different heading switches popup.
wm_menu_hover:
 pushad
 cmp dword [app_menu_owner],0
 je .done
 call wm_menu_layout
 jc .close
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call wm_menu_hit_row
 jc .heading
 cmp eax,[app_menu_row]
 je .done
 mov [app_menu_row],eax
 call wm_menu_request161
 jmp .done
.heading:
 cmp dword [app_menu_tab],APP_MENU_CONTEXT168
 je .done
 mov eax,[app_menu_owner]
 call sh_visible
 jc .close
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,APP_MENU_Y
 jb .done
 cmp ebx,APP_MENU_Y+APP_MENU_H
 jae .done
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 cmp ecx,4
 jb .done
 call wm_menu_tab_at161
 jc .done
 cmp ecx,[app_menu_tab]
 je .done
 mov eax,[app_menu_owner]
 call wm_menu_open
 jmp .done
.close: call wm_menu_close
.done: popad
 ret

; Click on an already-open popup before dispatching to underlying client.
; Clicking elsewhere closes it and lets the ordinary window hit test run.
wm_menu_click:
 pushad
 cmp dword [app_menu_owner],0
 je .pass
 call wm_menu_layout
 jc .close
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call wm_menu_hit_row
 jc .bar
 mov [app_menu_row],eax
 call wm_menu_execute
 jmp .used
.bar:
 mov eax,[app_menu_owner]
 call sh_visible
 jc .close
 call wm_menu_bar_press
 jc .used
.close: call wm_menu_close
.pass: popad
 clc
 ret
.used: popad
 stc
 ret

; EDI input event; F10 opens the focused menu bar, arrows/Enter/Esc operate
; on it. Do not send handled keys to the console or the font hotkeys.
wm_menu_key:
 pushad
 cmp byte [gfx_active],1
 jne .pass
 cmp byte [comp_ready],1
 jne .pass
 test dword [edi+12],1
 jnz .pass
 cmp dword [app_menu_owner],0
 jne .active
 cmp dword [edi+4],0x44
 jne .pass
 mov eax,[wm_focus]
 call sh_visible
 jc .pass
%ifdef SHELL54
 cmp byte [sm_window_kind155+eax-1],17
 jae .pass
%endif
 xor ecx,ecx
 call wm_menu_open
 jmp .used
.active:
 call wm_menu_layout
 jc .dismiss
%ifdef SHELL54
 cmp byte [app_menu_folder193],0
 je .normal_key193
 mov eax,[edi+8]
 cmp eax,14
 je .folder_key193
 cmp eax,24
 je .folder_key193
 cmp eax,3
 je .folder_key193
 cmp eax,22
 je .folder_key193
 cmp eax,1
 je .folder_key193
 cmp dword [edi+4],0x53
 jne .normal_key193
.folder_key193:
 call wm_menu_close
 call ed_key158
 jmp .used
.normal_key193:
%endif
 mov eax,[edi+4]
 cmp eax,0x44
 je .dismiss
 cmp eax,0x01
 je .dismiss
 cmp eax,0x1c
 je .execute
 cmp eax,0x4b
 je .left
 cmp eax,0x4d
 je .right
 cmp eax,0x48
 je .up
 cmp eax,0x50
 je .down
 jmp .used
.left: cmp dword [app_menu_tab],APP_MENU_CONTEXT168
 je .used
 mov eax,[app_menu_owner]
 call wm_menu_count168
 mov ecx,[app_menu_tab]
 dec ecx
 jns .switch
 lea ecx,[edx-1]
 jmp .switch
.right: cmp dword [app_menu_tab],APP_MENU_CONTEXT168
 je .used
 mov eax,[app_menu_owner]
 call wm_menu_count168
 mov ecx,[app_menu_tab]
 inc ecx
 cmp ecx,edx
 jb .switch
 xor ecx,ecx
.switch:
 mov eax,[app_menu_owner]
 call wm_menu_open
 jmp .used
.up:
 mov eax,[app_menu_row]
 test eax,eax
 jnz .dec
 mov eax,[app_menu_count]
.dec: dec eax
 jmp .row
.down:
 mov eax,[app_menu_row]
 inc eax
 cmp eax,[app_menu_count]
 jb .row
 xor eax,eax
.row:
 mov esi,[app_menu_table]
 cmp dword [esi+8+eax*8],-1
 jne .row_ok158
 cmp dword [edi+4],0x48
 je .skip_up158
 inc eax
 jmp .row_ok158
.skip_up158: dec eax
.row_ok158:
 mov [app_menu_row],eax
 call wm_menu_request161
 jmp .used
.execute: call wm_menu_execute
 jmp .used
.dismiss: call wm_menu_close
.used: popad
 stc
 ret
.pass: popad
 clc
 ret

; Dispatch only explicitly implemented commands. Disabled entries are inert.
wm_menu_execute:
 pushad
 call wm_menu_layout
 jc .close
 mov esi,[app_menu_table]
 mov eax,[app_menu_row]
 cmp eax,[app_menu_count]
 jae .close
 mov ebx,[esi+8+eax*8]
 call wm_menu_enabled161
 jc .done
 test ebx,ebx
 jle .done
 mov ebp,[app_menu_owner]
 call wm_menu_close
%ifdef SHELL54
 cmp ebx,83
 je .wordpad_help379
 cmp ebx,84
 je .wordpad_about379
 cmp ebx,80
 jb .not_registry378
 cmp ebx,82
 ja .done
 cmp byte [sm_window_kind155+ebp-1],5
 jne .done
 lea ecx,[ebx-54]
 xor edx,edx
 mov eax,2
 call panel_call159
 call panel_changed159
 jmp .done
.wordpad_help379:
 mov eax,5
 call sm_action155
 jmp .done
.wordpad_about379:
 mov eax,ebp
 mov ecx,45
 call ed_command158
 jmp .done
.not_registry378:
 cmp ebx,50
 jb .not_folder193
 cmp ebx,55
 ja .not_folder193
 mov eax,ebp
 call ed_dtarget166
 jc .done
 lea ecx,[ebx+350]
 mov eax,4
 xor edx,edx
 call ed_call158
 call ed_changed158
 jmp .done
.not_folder193:
 cmp ebx,60
 jb .normal_command368
 cmp ebx,75
 ja .done
 mov eax,ebp
 call ed_wordpad368
 jnc .done
 lea ecx,[ebx-31]
 call ed_command158
 jmp .done
.normal_command368:
 cmp ebx,40
 jne .normal168
 cmp byte [sm_window_kind155+ebp-1],1
 je .normal168
 mov eax,2
 mov ecx,309
 xor edx,edx
 call panel_call159
 call panel_changed159
 jmp .done
.normal168:
%endif
 cmp ebx,20
 jb .old_command158
 cmp ebx,47
 ja .done
 mov eax,ebp
 mov ecx,ebx
 sub ecx,19
 call ed_command158
 jmp .done
.old_command158:
 mov byte [comp_dirty],1
 cmp ebx,1
 je .exit
 cmp ebx,10
 je .copy
 cmp ebx,11
 je .paste
 cmp ebx,12
 je .up
 cmp ebx,13
 je .down
 cmp ebx,14
 je .check
 cmp ebx,15
 je .ok
 cmp ebx,16
 je .prompt
 cmp ebx,2
 jb .done
 cmp ebx,9
 ja .done
 movzx eax,byte [app_menu_native+ebx-2]
 call native_action
 jmp .done
.exit: mov eax,ebp
 call ed_close158
 jmp .done
.copy: call console_copy
 jmp .done
.paste: call console_paste
 jmp .done
.up: mov eax,[console_rows]
 call console_scroll
 jmp .done
.down: mov eax,[console_rows]
 neg eax
 call console_scroll
 jmp .done
.check: mov eax,3
 jmp .dialog
.ok: mov eax,2
.dialog:
 call dlg_post
 call dlg_dispatch
 mov byte [comp_valid+1],0
 jmp .done
.prompt: call console_open
 jmp .done
.close: call wm_menu_close
.done: popad
 ret

; Draw the selected heading and the classic raised popup over the active
; window. The cached underlying client stays unchanged on hover/close.
wm_menu_overlay:
 pushad
 cmp dword [app_menu_owner],0
 je .done
 call wm_menu_layout
 jc .close
 cmp dword [app_menu_tab],APP_MENU_CONTEXT168
 je .popup161
 mov eax,[app_menu_tab_x]
 mov ebx,[app_menu_y]
 sub ebx,APP_MENU_H
 mov ecx,[app_menu_tab_w161]
 mov esi,APP_MENU_H-1
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 mov eax,[app_menu_owner]
 mov ecx,[app_menu_tab]
 call wm_menu_heading161
 mov eax,[app_menu_tab_x]
 add eax,4
 add ebx,2
 mov dx,WIN95_HIGHLIGHT
 mov ecx,[app_menu_tab_x]
 add ecx,[app_menu_tab_w161]
 sub ecx,4
 call ui_arial_normal221
.popup161:
 mov eax,[app_menu_x]
 mov ebx,[app_menu_y]
 mov ecx,[app_menu_w158]
 mov esi,[app_menu_h]
 call wm_popup_frame358
 xor ebp,ebp
.rows:
 cmp ebp,[app_menu_count]
 jae .done
 mov edi,[app_menu_table]
 mov eax,[app_menu_x]
 add eax,2
 imul ebx,ebp,APP_MENU_ROW
 add ebx,[app_menu_y]
 add ebx,2
 xor edx,edx
 cmp dword [edi+8+ebp*8],-1
 je .separator158
 push ebx
 mov ebx,[edi+8+ebp*8]
 call wm_menu_enabled161
 pop ebx
 jc .disabled
 cmp ebp,[app_menu_row]
 jne .label
 mov ecx,[app_menu_w158]
 sub ecx,4
 mov esi,APP_MENU_ROW
 call wm_popup_highlight358
 jmp .label
.disabled: mov dx,WIN95_SHADOW
.label:
 ; Reserve 16px icon plus 8px spacing for all rows, even those without an icon.
 push edx
 mov esi,[edi+4+ebp*8]
 cmp esi,mi_wordwrap161
 jne .icon161
 call wm_menu_check161
 jmp .no_icon158
.icon161:
 call wm_menu_icon158
 cmp edx,-1
 je .no_icon158
 push eax
 push ebx
 add eax,2
 inc ebx
 mov ecx,1
 call sm_icon155
 pop ebx
 pop eax
.no_icon158:
 pop edx
 mov eax,[app_menu_x]
 add eax,24
 inc ebx
 mov esi,[edi+4+ebp*8]
 mov ecx,[app_menu_x]
 add ecx,[app_menu_w158]
 sub ecx,4
 call wm_menu_row_text153
 call wm_menu_shortcut158
 test esi,esi
 jz .next_row
 mov eax,[app_menu_x]
 add eax,[app_menu_short158]
 mov ecx,[app_menu_x]
 add ecx,[app_menu_w158]
 sub ecx,4
 call wm_menu_key_draw161
 jmp .next_row
.separator158:
 add ebx,8
 mov ecx,[app_menu_w158]
 sub ecx,4
 mov esi,1
 mov dx,WIN95_SHADOW
 call gfx_fillrect
 inc ebx
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
.next_row:
 inc ebp
 jmp .rows
.close: call wm_menu_close
.done: popad
 ret

; Native popup chrome shared by application and system menus.
wm_popup_frame358:
 mov dx,WIN95_FACE
 call gfx_fillrect
 jmp wm_bevel

wm_popup_highlight358:
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 mov dx,WIN95_HIGHLIGHT
 ret

; Disabled captions are gray; selected rows retain white on navy.
wm_menu_row_text153:
 call ui_arial_normal221
 ret
; EBX command -> CF disabled. GUI snapshot flags belong to the owning editor.
wm_menu_enabled161:
 test ebx,ebx
 jle .disabled
%ifdef SHELL54
 push eax
 mov eax,[app_menu_owner]
 cmp eax,4
 jb .enabled
 cmp eax,WM_MAX155
 ja .enabled
 mov eax,[ed_flags161+eax*4-4]
 cmp ebx,25
 jne .redo
 test eax,2
 jmp .flag
.redo: cmp ebx,26
 jne .selection
 test eax,4
 jmp .flag
.selection: cmp ebx,27
 je .sel
 cmp ebx,28
 jne .enabled
.sel: test eax,8
.flag: jz .no
.enabled: pop eax
%endif
 clc
 ret
%ifdef SHELL54
.no: pop eax
%endif
.disabled: stc
 ret

wm_menu_check161:
 pushad
 add eax,4
 add ebx,2
 mov ecx,12
 mov esi,12
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
%ifdef SHELL54
 mov ecx,[app_menu_owner]
 test dword [ed_flags161+ecx*4-4],1
 jz .done
%endif
 add eax,2
 mov esi,mi_check161
 xor edx,edx
 mov ecx,eax
 add ecx,10
 call ui_arial_normal221
.done: popad
 ret

; Paint the regular font plus a one-pixel horizontal ink extension.
; The same exclusive right bound applies to both passes, including fallback.
wm_menu_ink154:
 pushad
 call ui_arial_normal221
 inc eax
 call ui_arial_normal221
 popad
 ret

app_menu_owner dd 0
app_menu_tab dd 0
app_menu_row dd 0
app_menu_table dd 0
app_menu_count dd 0
app_menu_x dd 0
app_menu_y dd 0
app_menu_h dd 0
app_menu_tab_x dd 0
app_menu_titles dd menu_file,menu_edit,menu_view,menu_help,menu_help
exp_menu_titles168 dd menu_file,menu_edit,menu_view,menu_tools168,menu_help
calc_menu_titles168 dd menu_edit,menu_view,menu_help
exp_menu_groups168 dd menu_settings_file,menu_disabled,menu_exp_view168,menu_disabled,menu_keys
calc_menu_groups168 dd menu_disabled,menu_disabled,menu_keys
menu_exp_view168 dd 1,mi_refresh,40
menu_tools168 db "Tools",0
; Groups: regular window, Explorer, Font Viewer, Settings, Console.
app_menu_groups:
 dd menu_generic_file,menu_disabled,menu_generic_view,menu_keys
 dd menu_exp_file,menu_disabled,menu_exp_view,menu_keys
 dd menu_font_file,menu_disabled,menu_font_view,menu_keys
 dd menu_settings_file,menu_settings_edit,menu_generic_view,menu_keys
 dd menu_console_file,menu_console_edit,menu_console_view,menu_keys
 dd menu_editor_file158,menu_editor_edit158,menu_editor_options158,menu_keys
%ifdef SHELL54
menu_editor_file158 dd 7,mi_new158,20,mi_open158,21,mi_save158,22,mi_saveas158,23,mi_print215,47,mi_separator158,-1,mi_close158,24
%else
menu_editor_file158 dd 6,mi_new158,20,mi_open158,21,mi_save158,22,mi_saveas158,23,mi_separator158,-1,mi_close158,24
%endif
menu_editor_edit158 dd 7,mi_undo158,25,mi_redo161,26,mi_separator158,-1,mi_cut158,27,mi_copy,28,mi_paste,29,mi_all161,30
menu_editor_context161 dd 4,mi_cut158,27,mi_copy,28,mi_paste,29,mi_all161,30
%ifdef SHELL54
app_menu_folder193 db 0
menu_folder193 dd 8,mi_folder_new193,50,mi_separator158,-1,mi_cut158,51,mi_copy,52,mi_paste,53,mi_all161,54,mi_separator158,-1,mi_folder_delete193,55
mi_folder_new193 db "Create Folder",0
mi_folder_delete193 db "Delete",0
mi_folder_new_key193 db "CTRL + N",0
mi_folder_delete_key193 db "Del",0
%endif
menu_editor_options158 dd 1,mi_wordwrap161,31
rich_menu_titles215 dd menu_file,menu_edit,menu_format215,menu_color215,menu_help
rich_menu_groups215 dd menu_editor_file158,menu_editor_edit158,menu_format_group215,menu_color_group215,menu_keys
menu_format_group215 dd 8,mi_bold215,32,mi_italic215,33,mi_under215,34,mi_strike215,35,mi_sub215,36,mi_sup215,37,mi_reset215,38,mi_wordwrap161,31
menu_color_group215 dd 8,mi_black215,39,mi_red215,40,mi_green215,41,mi_blue215,42,mi_gray215,43,mi_purple215,44,mi_orange215,45,mi_teal215,46
%ifdef SHELL54
wordpad_menu_titles368 dd menu_file,menu_edit,menu_format215,menu_color215,wp_faces368,wp_sizes368,wp_align368,menu_help
wordpad_menu_groups368 dd menu_editor_file158,menu_editor_edit158,wp_format372,menu_color_group215,wp_faces_menu368,wp_sizes_menu368,wp_align_menu368,wp_help379
wp_help379 dd 2,wp_application379,83,wp_about379,84
wp_application379 db 'Application',9,'F1',0
wp_about379 db 'About ...',0
menu_reg_file378 dd 5,mi_reg_import378,80,mi_reg_all378,81,mi_reg_branch378,82,mi_separator158,-1,mi_close,1
mi_reg_import378 db 'Import .reg...',0
mi_reg_all378 db 'Export All...',0
mi_reg_branch378 db 'Export Selected Branch...',0
wp_format372 dd 7,mi_bold215,32,mi_italic215,33,mi_under215,34,mi_strike215,35,mi_sub215,36,mi_sup215,37,mi_reset215,38
wp_faces_menu368 dd 4,wp_times368,60,wp_arial368,61,wp_courier368,62,wp_open_ttf371,75
wp_sizes_menu368 dd 8,wp_sz8,63,wp_sz10,64,wp_sz12,65,wp_sz14,66,wp_sz16,67,wp_sz18,68,wp_sz24,69,wp_sz36,70
wp_align_menu368 dd 4,wp_left368,71,wp_center368,72,wp_right368,73,wp_justify368,74
wp_faces368 db 'Font',0
wp_sizes368 db 'Size',0
wp_align368 db 'Align',0
wp_times368 db 'Times New Roman',0
wp_arial368 db 'Arial',0
wp_courier368 db 'Courier New',0
wp_open_ttf371 db 'Open TrueType Font...',0
wp_sz8 db '8 pt',0
wp_sz10 db '10 pt',0
wp_sz12 db '12 pt',0
wp_sz14 db '14 pt',0
wp_sz16 db '16 pt',0
wp_sz18 db '18 pt',0
wp_sz24 db '24 pt',0
wp_sz36 db '36 pt',0
wp_left368 db 'Left',0
wp_center368 db 'Center',0
wp_right368 db 'Right',0
wp_justify368 db 'Justify',0
%endif
menu_format215 db 'Format',0
menu_color215 db 'Color',0
mi_bold215 db 'Bold',0
mi_italic215 db 'Italic',0
mi_under215 db 'Underline',0
mi_strike215 db 'Strikethrough',0
mi_sub215 db 'Subscript',0
mi_sup215 db 'Superscript',0
mi_reset215 db 'Clear formatting',0
mi_print215 db 'Print',0
mi_printkey215 db 'CTRL + P',0
mi_black215 db 'Black',0
mi_red215 db 'Red',0
mi_green215 db 'Green',0
mi_blue215 db 'Blue',0
mi_gray215 db 'Dark gray',0
mi_purple215 db 'Purple',0
mi_orange215 db 'Orange',0
mi_teal215 db 'Teal',0
menu_options158 db 'Options',0
mi_new158 db 'New',0
mi_open158 db 'Open',0
mi_save158 db 'Save',0
mi_saveas158 db 'Save As ...',0
mi_separator158 db 0
mi_close158 db 'Close',0
mi_open_key158 db 'CTRL + O',0
mi_save_key158 db 'CTRL + S',0
mi_close_key158 db 'ALT + F4',0
mi_undo158 db 'Undo',0
mi_redo161 db 'Redo',0
mi_all161 db 'Select All',0
mi_wordwrap161 db 'Word Wrap',0
mi_check161 db 'x',0
mi_undo_key161 db 'CTRL + Z',0
mi_redo_key161 db 'CTRL + Y',0
mi_cut_key161 db 'CTRL + X',0
mi_all_key161 db 'CTRL + A',0
mi_cut158 db 'Cut',0
mi_consolas158 db 'Consolas',0
mi_courier158 db 'Courier New',0
app_menu_native db 'efilpnur'
; Commands 2..9 map to existing native handlers.
; 2=e 3=f 4=i 5=l 6=p 7=n 8=u 9=r.
menu_generic_file dd 3,mi_explorer,2,mi_font,3,mi_close,1
menu_generic_view dd 1,mi_prompt,16
menu_exp_file dd 3,mi_font,3,mi_prompt,16,mi_close,1
menu_exp_view dd 4,mi_up,8,mi_prev,6,mi_next,7,mi_refresh,9
menu_font_file dd 3,mi_open_font,3,mi_install,4,mi_close,1
menu_font_view dd 3,mi_fonts,5,mi_prev,6,mi_next,7
menu_settings_file dd 1,mi_close,1
menu_settings_edit dd 2,mi_toggle,14,mi_apply,15
menu_console_file dd 1,mi_exit,1
menu_console_edit dd 2,mi_copy,10,mi_paste,11
menu_console_view dd 2,mi_pageup,12,mi_pagedown,13
menu_disabled dd 2,mi_copy,0,mi_paste,0
menu_keys dd 4,mi_f10,0,mi_arrows,0,mi_enter,0,mi_escape,0
menu_file db 'File',0
menu_edit db 'Edit',0
menu_view db 'View',0
menu_help db 'Help',0
mi_explorer db 'Open Explorer',0
mi_font db 'Open Font Viewer',0
mi_prompt db 'Open DOS Prompt',0
mi_close db 'Close',0
mi_open_font db 'Open Font...',0
mi_install db 'Install Font',0
mi_fonts db 'Installed Fonts',0
mi_up db 'Up One Level',0
mi_prev db 'Previous Page',0
mi_next db 'Next Page',0
mi_refresh db 'Refresh',0
mi_toggle db 'Enable Desktop',0
mi_apply db 'OK',0
mi_exit db 'Exit',0
mi_copy db 'Copy',0
mi_copy_key db 'CTRL + C',0
mi_paste db 'Paste',0
mi_paste_key db 'CTRL + V',0
mi_pageup db 'Page Up',0
mi_pagedown db 'Page Down',0
mi_f10 db 'F10: Menu Bar',0
mi_arrows db 'Arrows: Select',0
mi_enter db 'Enter: Execute',0
mi_escape db 'Esc: Close Menu',0
app_menu_open_msg db 'WM APP MENU OPEN',10,0

 ; ESI label -> ESI shortcut (0 if none), all other registers preserved.
wm_menu_shortcut158:
 cmp esi,mi_print215
 jne .not_print215
 mov esi,mi_printkey215
 ret
.not_print215:
%ifdef SHELL54
 cmp esi,mi_folder_new193
 je .folder_new193
 cmp esi,mi_folder_delete193
 je .folder_delete193
%endif
 cmp esi,mi_undo158
 je .undo
 cmp esi,mi_redo161
 je .redo
 cmp esi,mi_cut158
 je .cut
 cmp esi,mi_all161
 je .all
 cmp esi,mi_copy
 je .copy
 cmp esi,mi_paste
 je .paste
 cmp esi,mi_open158
 je .open
 cmp esi,mi_save158
 je .save
 cmp esi,mi_close158
 je .close
 xor esi,esi
 ret
%ifdef SHELL54
.folder_new193: mov esi,mi_folder_new_key193
 ret
.folder_delete193: mov esi,mi_folder_delete_key193
 ret
%endif
.undo: mov esi,mi_undo_key161
 ret
.redo: mov esi,mi_redo_key161
 ret
.cut: mov esi,mi_cut_key161
 ret
.all: mov esi,mi_all_key161
 ret
.copy: mov esi,mi_copy_key
 ret
.paste: mov esi,mi_paste_key
 ret
.open: mov esi,mi_open_key158
 ret
.save: mov esi,mi_save_key158
 ret
.close: mov esi,mi_close_key158
 ret
; ESI label -> EDX existing menu resource ID; blank gutter if no icon.
wm_menu_icon158:
 mov edx,SM_ICON_DOCUMENTS
 cmp esi,mi_new158
 je .done
 mov edx,SM_ICON_EXPLORER
 cmp esi,mi_open158
 je .done
 cmp esi,mi_explorer
 je .done
 mov edx,SM_ICON_TEXT
 cmp esi,mi_save158
 je .done
 cmp esi,mi_saveas158
 je .done
 mov edx,SM_ICON_CONSOLE
 cmp esi,mi_prompt
 je .done
 mov edx,SM_ICON_FONT
 cmp esi,mi_font
 je .done
 cmp esi,mi_open_font
 je .done
 mov edx,-1
.done: ret
; Use the same width measurement for every popup, including shortcuts.
wm_menu_measure158:
 pushad
 mov edi,esi
 mov ebp,[edi]
 xor ebx,ebx
 xor edx,edx
 xor ecx,ecx
.next:
 cmp ecx,ebp
 jae .done
 mov esi,[edi+4+ecx*8]
 call ui_arial_width221
 cmp eax,ebx
 jbe .shortcut
 mov ebx,eax
.shortcut:
 call wm_menu_shortcut158
 test esi,esi
 jz .advance
 call wm_menu_key_width161
 cmp eax,edx
 jbe .advance
 mov edx,eax
.advance: inc ecx
 jmp .next
.done:
 add ebx,32 ; 24px icon/text gutter + exactly 8px gap
 mov [app_menu_short158],ebx
 lea eax,[ebx+edx+4]
 cmp eax,100
 jae .store
 mov eax,100
.store: mov [app_menu_w158],eax
 popad
 ret
app_menu_w158 dd APP_MENU_W
app_menu_short158 dd 0

app_menu_draw_owner161 dd 0
app_menu_hit_x161 dd 0
app_menu_tab_w161 dd 0
app_menu_context_x161 dd 0
app_menu_context_y161 dd 0

; Only the bounding rectangle of the old heading and popup is saved.
; COMP_MOVE_BG is exclusive to menu/drag/Start snapshots; all conflicting
; overlays or real window updates use the existing full paint fallback.
wm_menu_request161:
%ifdef SHELL54
 call wm_menu_safe161
 jc .full
 cmp byte [comp_first],1
 jne .full
 cmp byte [app_menu_uncached161],0
 jne .full
 cmp byte [comp_dirty],0
 je .fast
 cmp byte [comp_dirty],5
 jne .full
.fast: mov byte [comp_dirty],5
 ret
%endif
.full: mov byte [comp_dirty],1
 ret
%ifdef SHELL54
wm_menu_safe161:
 cmp byte [comp_ready],1
 jne .bad
 cmp byte [gfx_active],1
 jne .bad
 cmp dword [wm_drag],0
 jne .bad
 cmp dword [wm_resize_id],0
 jne .bad
 cmp byte [sh_menu],0
 jne .bad
 cmp byte [sm_cache_valid157],0
 jne .bad
 cmp dword [wm_system_menu],0
 jne .bad
 cmp byte [console_menu],0
 jne .bad
 cmp byte [wm_switch_active154],0
 jne .bad
 cmp byte [launch_modal160],0
 jne .bad
 cmp dword [ed_owner158],0
 jne .bad
 clc
 ret
.bad: stc
 ret
; Copy packed rectangle to/from the desktop. EAX=0 capture, EAX=1 restore.
wm_menu_copy161:
 pushad
 mov ebp,eax
 mov eax,[app_menu_cache_y161]
 imul eax,1600
 mov ecx,[app_menu_cache_x161]
 lea eax,[COMP_DESK+eax+ecx*2]
 mov ebx,[app_menu_cache_w161]
 mov edx,[app_menu_cache_h161]
 mov esi,eax
 mov edi,COMP_MOVE_BG
 test ebp,ebp
 jz .copy
 xchg esi,edi
.copy:
 cld
.row:
 push ecx
 mov ecx,ebx
 shr ecx,1
 rep movsd
 test ebx,1
 jz .even161
 movsw
.even161:
 pop ecx
 mov eax,800
 sub eax,ebx
 shl eax,1
 test ebp,ebp
 jnz .restore
 add esi,eax
 jmp .next
.restore: add edi,eax
.next:
 dec edx
 jnz .row
 popad
 ret

wm_menu_capture161:
 pushad
 mov byte [app_menu_cache161],0
 mov byte [app_menu_uncached161],0
 cmp dword [app_menu_owner],0
 je .done
 mov byte [app_menu_uncached161],1
 call wm_menu_safe161
 jc .done
 call wm_menu_layout
 jc .done
 mov eax,[app_menu_x]
 mov ebx,[app_menu_y]
 mov ecx,eax
 add ecx,[app_menu_w158]
 mov edx,ebx
 add edx,[app_menu_h]
 cmp dword [app_menu_tab],APP_MENU_CONTEXT168
 je .clip
 sub ebx,APP_MENU_H
 cmp eax,[app_menu_tab_x]
 jbe .left
 mov eax,[app_menu_tab_x]
.left:
 mov esi,[app_menu_tab_x]
 add esi,[app_menu_tab_w161]
 cmp ecx,esi
 jae .clip
 mov ecx,esi
.clip:
 cmp ecx,800
 jbe .right
 mov ecx,800
.right:
 cmp edx,SH_BAR
 jbe .bottom
 mov edx,SH_BAR
.bottom:
 sub ecx,eax
 jbe .done
 sub edx,ebx
 jbe .done
 mov [app_menu_cache_x161],eax
 mov [app_menu_cache_y161],ebx
 mov [app_menu_cache_w161],ecx
 mov [app_menu_cache_h161],edx
 mov eax,[app_menu_owner]
 mov [app_menu_cache_owner161],eax
 xor eax,eax
 call wm_menu_copy161
 mov byte [app_menu_cache161],1
 mov byte [app_menu_uncached161],0
.done: popad
 ret

wm_menu_fast161:
 pushad
 cmp byte [app_menu_uncached161],0
 jne .full
 call wm_menu_safe161
 jc .full
 call comp_target
 mov dword [comp_move_y0],600
 mov dword [comp_move_y1],0
 cmp byte [app_menu_cache161],1
 jne .new
 mov eax,[app_menu_cache_owner161]
 cmp eax,[wm_focus]
 jne .full
 mov eax,1
 call wm_menu_copy161
 call .bounds
 mov byte [app_menu_cache161],0
.new:
 cmp dword [app_menu_owner],0
 je .publish
 call wm_menu_capture161
 cmp byte [app_menu_cache161],1
 jne .full
 call .bounds
 call wm_menu_overlay
.publish:
 call wm_cursor_update
 mov byte [comp_only_cursor],2
 call comp_publish
 inc dword [app_menu_fast_frames161]
 popad
 ret
.bounds:
 mov eax,[app_menu_cache_y161]
 cmp eax,[comp_move_y0]
 jae .bottom
 mov [comp_move_y0],eax
.bottom:
 add eax,[app_menu_cache_h161]
 cmp eax,[comp_move_y1]
 jbe .end
 mov [comp_move_y1],eax
.end: ret
.full:
 popad
 jmp wm_paint
app_menu_cache161 db 0
app_menu_uncached161 db 0
app_menu_cache_owner161 dd 0
app_menu_cache_x161 dd 0
app_menu_cache_y161 dd 0
app_menu_cache_w161 dd 0
app_menu_cache_h161 dd 0
app_menu_fast_frames161 dd 0
%endif

; Shortcuts contain one literal space on either side of '+'. Replace those
; advances with exactly 3px, independently of the installed font.
wm_menu_key_width161:
 push ebx
 push ecx
 push esi
 call ui_arial_width221
 mov ebx,eax
 mov esi,mi_gap161
 call ui_arial_width221
 add ebx,6
 sub ebx,eax
 sub ebx,eax
 mov eax,ebx
 pop esi
 pop ecx
 pop ebx
 ret

wm_menu_key_draw161:
 pushad
 mov edi,app_menu_key_buf161
.copy:
 lodsb
 test al,al
 jz .end
 cmp al,' '
 je .end
 stosb
 jmp .copy
.end:
 mov byte [edi],0
 ; EAX was changed by LODSB; restore original x, ESI now points at '+'.
 mov eax,[esp+28]
 push esi
 mov esi,app_menu_key_buf161
 call ui_arial_normal221
 push eax
 call ui_arial_width221
 mov edi,eax
 pop eax
 add eax,edi
 add eax,3
 mov esi,mi_plus161
 call ui_arial_normal221
 push eax
 call ui_arial_width221
 mov edi,eax
 pop eax
 add eax,edi
 add eax,3
 pop esi
 add esi,2
 call ui_arial_normal221
 popad
 ret
mi_gap161 db ' ',0
mi_plus161 db '+',0
app_menu_key_buf161 times 12 db 0
