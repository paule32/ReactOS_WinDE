; Stage 30 Fix 5: independent z-order, title double click, system menu,
; and draggable MS-DOS Prompt desktop icon. Idle context only.
wm_raise:
 pushad
 mov [wm_focus],eax
 xor ecx,ecx
.find:
 cmp [wm_zorder+ecx],al
 je .shift
 inc ecx
 cmp ecx,WM_MAX155
 jb .find
 jmp .done
.shift:
 cmp ecx,WM_MAX155-1
 jae .last
 mov bl,[wm_zorder+ecx+1]
 mov [wm_zorder+ecx],bl
 inc ecx
 jmp .shift
.last: mov [wm_zorder+WM_MAX155-1],al
.done: popad
 ret
wm_pick_focus:
 pushad
 mov ecx,WM_MAX155-1
.loop:
 movzx eax,byte [wm_zorder+ecx]
 call sh_visible
 jnc .found
 dec ecx
 jns .loop
 xor eax,eax
.found: mov [wm_focus],eax
 popad
 ret
wm_cycle:
 pushad
 mov eax,[wm_focus]
 mov ecx,WM_MAX155
.loop:
 inc eax
 cmp eax,WM_MAX155+1
 jb .check
 mov eax,1
.check:
 call sh_visible
 jnc .found
 loop .loop
 jmp .done
.found: call wm_raise
.done: popad
 ret
; Same target within 500 ms and four pixels. All intervening non-title
; clicks, border captures, and drags invalidate the first click.
wm_click_reset:
 mov dword [wm_click_target],0
 ret
wm_click_motion:
 pushad
 cmp dword [wm_click_target],0
 je .done
 mov eax,[gfx_cursor_x]
 sub eax,[wm_click_x]
 cmp eax,-4
 jl .reset
 cmp eax,4
 jg .reset
 mov eax,[gfx_cursor_y]
 sub eax,[wm_click_y]
 cmp eax,-4
 jl .reset
 cmp eax,4
 jle .done
.reset: call wm_click_reset
.done: popad
 ret
; EAX window handle or 4 for desktop shortcut. CF iff double click.
wm_double_click:
 pushad
 call wm_click_motion
 cmp eax,[wm_click_target]
 jne .first
 mov ebx,[timer_ticks]
 sub ebx,[wm_click_tick]
 cmp ebx,50
 ja .first
 call wm_click_reset
 popad
 stc
 ret
.first:
 mov [wm_click_target],eax
 mov ebx,[timer_ticks]
 mov [wm_click_tick],ebx
 mov ebx,[gfx_cursor_x]
 mov [wm_click_x],ebx
 mov ebx,[gfx_cursor_y]
 mov [wm_click_y],ebx
 popad
 clc
 ret
; Draw a small app-specific icon into the current caption surface.
wm_caption_icon:
 pushad
 mov eax,2
 mov ebx,3
 mov ecx,15
 mov esi,13
 mov dx,WIN95_FACE
 call gfx_fillrect
 xor edx,edx
 call gfx_rectangle
 mov eax,4
 mov ebx,5
 mov ecx,11
 mov esi,9
 mov dx,WIN95_ACTIVE_TITLE
 cmp ebp,3
 jne .client
 xor edx,edx
.client: call gfx_fillrect
 cmp ebp,3
 jne .window
 mov eax,5
 mov ebx,6
 mov esi,wm_icon_c
 mov dx,WIN95_HIGHLIGHT
 call gfx_textout
 jmp .done
.window:
 mov eax,5
 mov ebx,8
 mov ecx,9
 mov esi,5
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
.done: popad
 ret
; EAX handle, EDI window record, CF if icon click consumed.
wm_system_icon_press:
 pushad
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,6
 jb .pass
 cmp ebx,19
 jae .pass
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 cmp ecx,5
 jb .pass
 cmp ecx,20
 jae .pass
 call wm_click_reset
 mov [wm_system_menu],eax
 mov ecx,[edi+WM_X]
 add ecx,3
 cmp ecx,800-132
 jbe .x
 mov ecx,800-132
.x: mov [wm_system_x],ecx
 mov ecx,[edi+WM_Y]
 add ecx,22
 cmp ecx,SH_BAR-76
 jbe .y
 mov ecx,SH_BAR-76
.y: mov [wm_system_y],ecx
 popad
 stc
 ret
.pass: popad
 clc
 ret
; Four standard operations. Menu is a transient topmost overlay.
wm_system_draw:
 pushad
 cmp dword [wm_system_menu],0
 je .done
 mov eax,[wm_system_x]
 mov ebx,[wm_system_y]
 mov ecx,132
 mov esi,76
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 add eax,8
 add ebx,4
 mov esi,wm_sys_restore
 xor edx,edx
 mov ecx,[wm_system_x]
 add ecx,128
 call wm_menu_ink154
 add ebx,18
 mov esi,wm_sys_min
 call wm_menu_ink154
 add ebx,18
 mov esi,wm_sys_max
 call wm_menu_ink154
 add ebx,18
 mov esi,wm_sys_close
 call wm_menu_ink154
.done: popad
 ret
; EAX,EBX screen coordinates; any click dismisses active menu.
wm_system_click:
 pushad
 mov edx,[wm_system_menu]
 test edx,edx
 jz .pass
 mov dword [wm_system_menu],0
 call wm_click_reset
 sub eax,[wm_system_x]
 cmp eax,132
 jae .used
 sub ebx,[wm_system_y]
 cmp ebx,4
 jb .used
 cmp ebx,76
 jae .used
 mov eax,edx
 call sh_visible
 jc .used
 sub ebx,4
 cmp ebx,18
 jb .restore
 cmp ebx,36
 jb .min
 cmp ebx,54
 jb .max
 call wm_destroy
 jmp .used
.restore:
 call wm_is_maximized
 jnc .used
%ifdef SHELL54
 call wm_toggle_max153
%else
 call wm_toggle_max
%endif
 jmp .used
.min:
 call sh_activate
 call sh_minimize
 jmp .used
.max:
 call wm_is_maximized
 jc .used
%ifdef SHELL54
 call wm_toggle_max153
%else
 call wm_toggle_max
%endif
.used: popad
 stc
 ret
.pass: popad
 clc
 ret
; Desktop shortcut: 76x48 logical hit area. Icon behind all windows.
desktop_icon_draw:
 pushad
 mov eax,[desktop_icon_x]
 add eax,22
 mov ebx,[desktop_icon_y]
 mov ecx,32
 mov esi,25
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 add eax,3
 add ebx,3
 mov ecx,26
 mov esi,19
 xor edx,edx
 call gfx_fillrect
 add eax,4
 add ebx,5
 mov esi,desktop_icon_glyph
 mov dx,WIN95_FACE
 call gfx_textout
 mov eax,[desktop_icon_x]
 add eax,20
 mov ebx,[desktop_icon_y]
 add ebx,29
 mov esi,desktop_icon_line1
 mov dx,WIN95_HIGHLIGHT
 call gfx_textout
 add ebx,9
 mov esi,desktop_icon_line2
 call gfx_textout
 popad
 ret
desktop_icon_press:
 pushad
 mov eax,[gfx_cursor_x]
 sub eax,[desktop_icon_x]
 cmp eax,76
 jae .pass
 mov ebx,[gfx_cursor_y]
 sub ebx,[desktop_icon_y]
 cmp ebx,48
 jae .pass
 mov [desktop_icon_dx],eax
 mov [desktop_icon_dy],ebx
 mov eax,0x100
 call wm_double_click
 jnc .capture
 call console_open
 jmp .used
.capture: mov byte [desktop_icon_capture],1
.used: popad
 stc
 ret
.pass: popad
 clc
 ret
desktop_icon_motion:
 pushad
 cmp byte [desktop_icon_capture],1
 jne .pass
 mov eax,[gfx_cursor_x]
 sub eax,[desktop_icon_dx]
 jns .x
 xor eax,eax
.x: cmp eax,724
 jbe .xok
 mov eax,724
.xok:
 mov ebx,[gfx_cursor_y]
 sub ebx,[desktop_icon_dy]
 jns .y
 xor ebx,ebx
.y: cmp ebx,SH_BAR-48
 jbe .yok
 mov ebx,SH_BAR-48
.yok:
 cmp eax,[desktop_icon_x]
 jne .moved
 cmp ebx,[desktop_icon_y]
 je .used
.moved:
 mov [desktop_icon_x],eax
 mov [desktop_icon_y],ebx
 mov byte [comp_dirty],1
 call wm_click_reset
.used: popad
 stc
 ret
.pass: popad
 clc
 ret
wm_zorder db 1,2,3,4,5,6,7,8,9,10,11,12
wm_click_target dd 0
wm_click_tick dd 0
wm_click_x dd 0
wm_click_y dd 0
wm_system_menu dd 0
wm_system_x dd 0
wm_system_y dd 0
desktop_icon_x dd 16
desktop_icon_y dd 320
desktop_icon_dx dd 0
desktop_icon_dy dd 0
desktop_icon_capture db 0
wm_icon_c db 'C',0
wm_sys_restore db 'RESTORE',0
wm_sys_min db 'MINIMIZE',0
wm_sys_max db 'MAXIMIZE',0
wm_sys_close db 'CLOSE',0
desktop_icon_glyph db 'C:',0
desktop_icon_line1 db 'MS-DOS',0
desktop_icon_line2 db 'PROMPT',0
