; Private Win95-style application menu bars. Menu geometry belongs to the
; window; popup is composed above its cached surface, below the shell.
APP_MENU_Y equ 23
APP_MENU_H equ 20
APP_MENU_TAB equ 38 ; Stage 154: 10px narrower heading rectangles
APP_MENU_W equ 168
APP_MENU_ROW equ 18
APP_MENU_COUNT equ 4

; Draw the inactive bar into the window's own packed surface (local coords).
wm_menu_bar:
 pushad
 mov eax,4
 mov ebx,APP_MENU_Y
 mov ecx,[gfx_width]
 sub ecx,8
 mov esi,APP_MENU_H
 mov dx,WIN95_FACE
 call gfx_fillrect
 mov ebx,APP_MENU_Y+APP_MENU_H-1
 mov esi,1
 mov dx,WIN95_SHADOW
 call gfx_fillrect
 xor ebp,ebp
.tabs:
 imul eax,ebp,APP_MENU_TAB
 add eax,8
 mov ebx,APP_MENU_Y+2
 mov esi,[app_menu_titles+ebp*4]
 xor edx,edx
 mov ecx,eax
 add ecx,APP_MENU_TAB-6
 call wm_menu_ink154
 ; Mnemonic underline (F10 and arrow navigation supported).
 add ebx,13
 mov ecx,5
 mov esi,1
 call gfx_fillrect
 inc ebp
 cmp ebp,APP_MENU_COUNT
 jb .tabs
 popad
 ret

; EAX handle -> EAX index into the per-application table group.
wm_menu_kind:
 cmp eax,4
 jb .reserved155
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
 cmp ecx,APP_MENU_COUNT
 jae .bad
 call wm_menu_kind
 shl eax,4
 mov esi,[app_menu_groups+eax+ecx*4]
 mov [app_menu_table],esi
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
 sub ebx,APP_MENU_W
 jc .bad
 cmp ebx,eax
 jb .bad
 imul ecx,APP_MENU_TAB
 add ecx,eax
 cmp ecx,800
 jae .bad
 mov [app_menu_tab_x],ecx
 cmp ecx,ebx
 jbe .x
 mov ecx,ebx
.x: mov [app_menu_x],ecx
 mov eax,[edi+WM_Y]
 add eax,APP_MENU_Y+APP_MENU_H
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
 mov byte [comp_dirty],1
.done: ret

; EAX handle, ECX heading index. No modification of caller registers.
wm_menu_open:
 pushad
 mov [app_menu_owner],eax
 mov [app_menu_tab],ecx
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
 mov byte [comp_dirty],1
 popad
 ret

; EAX window handle, EDI window record; CF if click lies in the menu bar.
wm_menu_bar_press:
 pushad
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,APP_MENU_Y
 jb .pass
 cmp ebx,APP_MENU_Y+APP_MENU_H
 jae .pass
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 sub ecx,4
 mov edx,[edi+WM_W]
 sub edx,8
 cmp ecx,edx
 jae .pass
 cmp ecx,APP_MENU_TAB*APP_MENU_COUNT
 jae .blank
 mov ebp,eax
 mov eax,ecx
 xor edx,edx
 mov ecx,APP_MENU_TAB
 div ecx
 mov ecx,eax
 mov eax,ebp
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
 cmp eax,APP_MENU_W-2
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
 mov byte [comp_dirty],1
 jmp .done
.heading:
 mov eax,[app_menu_owner]
 call sh_visible
 jc .close
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,APP_MENU_Y
 jb .done
 cmp ebx,APP_MENU_Y+APP_MENU_H
 jae .done
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 sub eax,4
 cmp eax,APP_MENU_TAB*APP_MENU_COUNT
 jae .done
 xor edx,edx
 mov ecx,APP_MENU_TAB
 div ecx
 cmp eax,[app_menu_tab]
 je .done
 mov ecx,eax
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
 xor ecx,ecx
 call wm_menu_open
 jmp .used
.active:
 call wm_menu_layout
 jc .dismiss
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
.left: mov ecx,[app_menu_tab]
 dec ecx
 and ecx,3
 jmp .switch
.right: mov ecx,[app_menu_tab]
 inc ecx
 and ecx,3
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
 mov [app_menu_row],eax
 mov byte [comp_dirty],1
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
 test ebx,ebx
 jz .done
 mov ebp,[app_menu_owner]
 call wm_menu_close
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
 call wm_destroy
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
 mov eax,[app_menu_tab_x]
 mov ebx,[app_menu_y]
 sub ebx,APP_MENU_H
 mov ecx,APP_MENU_TAB
 mov esi,APP_MENU_H-1
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 add eax,4
 add ebx,2
 mov ecx,[app_menu_tab]
 mov esi,[app_menu_titles+ecx*4]
 mov dx,WIN95_HIGHLIGHT
 mov ecx,[app_menu_tab_x]
 add ecx,APP_MENU_TAB-2
 call wm_menu_ink154
 mov eax,[app_menu_x]
 mov ebx,[app_menu_y]
 mov ecx,APP_MENU_W
 mov esi,[app_menu_h]
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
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
 cmp dword [edi+8+ebp*8],0
 je .disabled
 cmp ebp,[app_menu_row]
 jne .label
 mov ecx,APP_MENU_W-4
 mov esi,APP_MENU_ROW
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 mov dx,WIN95_HIGHLIGHT
 jmp .label
.disabled: mov dx,WIN95_SHADOW
.label:
 add eax,8
 add ebx,1
 mov esi,[edi+4+ebp*8]
 mov ecx,[app_menu_x]
 add ecx,APP_MENU_W-4
 call wm_menu_row_text153
 lea ecx,[mi_copy]
 cmp esi,ecx
 je .copy_key
 lea ecx,[mi_paste]
 cmp esi,ecx
 jne .next_row
 lea esi,[mi_paste_key]
 jmp .key
.copy_key: lea esi,[mi_copy_key]
.key:
 mov eax,[app_menu_x]
 add eax,APP_MENU_W-52
 mov ecx,[app_menu_x]
 add ecx,APP_MENU_W-4
 call wm_menu_row_text153
.next_row:
 inc ebp
 jmp .rows
.close: call wm_menu_close
.done: popad
 ret

; Emboss disabled captions; selected rows retain white on navy.
wm_menu_row_text153:
 pushad
 cmp dx,WIN95_SHADOW
 jne .normal
 push edx
 inc eax
 inc ebx
 mov dx,WIN95_HIGHLIGHT
 call wm_menu_ink154
 dec eax
 dec ebx
 pop edx
.normal:
 call wm_menu_ink154
 popad
 ret

; Paint the regular font plus a one-pixel horizontal ink extension.
; The same exclusive right bound applies to both passes, including fallback.
wm_menu_ink154:
 pushad
 call ui_menu_normal
 inc eax
 call ui_menu_normal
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
app_menu_titles dd menu_file,menu_edit,menu_view,menu_help
; Groups: regular window, Explorer, Font Viewer, Settings, Console.
app_menu_groups:
 dd menu_generic_file,menu_disabled,menu_generic_view,menu_keys
 dd menu_exp_file,menu_disabled,menu_exp_view,menu_keys
 dd menu_font_file,menu_disabled,menu_font_view,menu_keys
 dd menu_settings_file,menu_settings_edit,menu_generic_view,menu_keys
 dd menu_console_file,menu_console_edit,menu_console_view,menu_keys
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
mi_prompt db 'Open MS-DOS Prompt',0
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
mi_copy_key db 'Ctrl+C',0
mi_paste db 'Paste',0
mi_paste_key db 'Ctrl+V',0
mi_pageup db 'Page Up',0
mi_pagedown db 'Page Down',0
mi_f10 db 'F10: Menu Bar',0
mi_arrows db 'Arrows: Select',0
mi_enter db 'Enter: Execute',0
mi_escape db 'Esc: Close Menu',0
app_menu_open_msg db 'WM APP MENU OPEN',10,0
