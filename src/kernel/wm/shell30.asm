; Stage 30 Fix 5: independent z-order, title double click, system menu,
; and draggable MS-DOS Prompt desktop icon. Idle context only.
wm_raise:
 pushad
%ifdef SHELL54
 cmp eax,[save_owner362]
 jne .focus
 cmp dword [save_child362],0
 je .focus
 mov eax,[save_child362]
.focus:
 call btn_focus_change167
 call mdi_focus_leave359
%endif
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
 jc .next155
%ifdef SHELL54
 cmp eax,[save_owner362]
 je .next155
%endif
 jmp .found
.next155:
 dec ecx
 jns .loop
 xor eax,eax
.found:
%ifdef SHELL54
 call btn_focus_change167
 call mdi_focus_leave359
%endif
 mov [wm_focus],eax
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
 mov dword [wm_system_hover164_row],-1
 mov ecx,[edi+WM_X]
 add ecx,3
 mov edx,[comp_width259]
 sub edx,180
 cmp ecx,edx
 jbe .x
 mov ecx,edx
.x: mov [wm_system_x],ecx
 mov ecx,[edi+WM_Y]
 add ecx,22
 mov edx,[comp_work_h352]
 sub edx,78
 cmp ecx,edx
 jbe .y
 mov ecx,edx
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
 mov ecx,180
 mov esi,78
 call wm_popup_frame358
 xor ebp,ebp
.row:
 mov eax,[wm_system_x]
 inc eax
 mov ebx,[wm_system_y]
 imul ecx,ebp,18
 lea ebx,[ebx+ecx+4]
 xor edx,edx
 cmp ebp,[wm_system_hover164_row]
 jne .text
 mov ecx,178
 mov esi,18
 call wm_popup_highlight358
.text:
 add eax,7+16
 inc ebx
 mov ecx,[wm_system_x]
 add ecx,176
 mov esi,[wm_system_labels164+ebp*4]
 call ui_arial_normal221
 cmp ebp,3
 jne .next
 mov esi,wm_sys_short164
 call ui_arial_width221
 mov ecx,[wm_system_x]
 add ecx,176
 sub ecx,eax
 mov eax,ecx
 mov ecx,[wm_system_x]
 add ecx,176
 call ui_arial_normal221
.next:
 inc ebp
 cmp ebp,4
 jb .row
.done: popad
 ret
; Screen x,y -> row in ECX, or -1 outside the system menu item area.
wm_system_row358:
 sub eax,[wm_system_x]
 sub ebx,[wm_system_y]
 sub ebx,4
 mov ecx,-1
 cmp eax,1
 jb .done
 cmp eax,179
 jae .done
 cmp ebx,72
 jae .done
 xor edx,edx
 mov eax,ebx
 mov ecx,18
 div ecx
 mov ecx,eax
.done: ret

wm_system_hover164:
 pushad
 cmp dword [wm_system_menu],0
 je .done
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call wm_system_row358
 cmp ecx,[wm_system_hover164_row]
 je .done
 mov [wm_system_hover164_row],ecx
%ifdef SHELL54
 cmp byte [comp_ready],1
 jne .full164
 cmp byte [comp_first],1
 jne .full164
 cmp byte [comp_dirty],0
 je .partial164
 cmp byte [comp_dirty],7
 jne .full164
.partial164:
 mov byte [comp_dirty],7
 jmp .done
.full164:
%endif
 mov byte [comp_dirty],1
.done: popad
 ret
%ifdef SHELL54
; Menu rectangle is already on the composed desktop. Repaint in place.
wm_system_fast164:
 pushad
 cmp dword [wm_system_menu],0
 je .full
 cmp byte [comp_ready],1
 jne .full
 cmp byte [comp_first],1
 jne .full
 cmp byte [sh_menu],0
 jne .full
 cmp dword [app_menu_owner],0
 jne .full
 cmp byte [wm_switch_active154],0
 jne .full
 cmp byte [launch_modal160],0
 jne .full
 call comp_target
 call wm_system_draw
 mov eax,[wm_system_y]
 mov [comp_move_y0],eax
 add eax,78
 mov [comp_move_y1],eax
 call wm_cursor_update
 mov byte [comp_only_cursor],2
 call comp_publish
 popad
 ret
.full:
 popad
 jmp wm_paint
%endif
; All graphical windows obey Alt+F4, including editors via ed_close158.
wm_alt_close164:
 test dword [edi+12],1
 jnz .pass
 cmp dword [edi+4],0x3e
 jne .pass
 test dword [edi+12],4
 jz .pass
 pushad
 mov eax,[wm_focus]
 test eax,eax
 jz .none
 call wm_menu_close
 mov dword [wm_system_menu],0
 mov byte [sh_menu],0
 call ed_close158
 mov byte [comp_dirty],1
 popad
 stc
 ret
.none: popad
.pass: clc
 ret
; EAX,EBX screen coordinates; any click dismisses active menu.
wm_system_click:
 pushad
 mov edx,[wm_system_menu]
 test edx,edx
 jz .pass
 mov dword [wm_system_menu],0
 call wm_click_reset
 push edx
 call wm_system_row358
 pop eax
 test ecx,ecx
 js .used
 call sh_visible
 jc .used
 cmp ecx,0
 je .restore
 cmp ecx,1
 je .min
 cmp ecx,2
 je .max
 call ed_close158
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
.x: mov ecx,[comp_width259]
 sub ecx,76
 cmp eax,ecx
 jbe .xok
 mov eax,ecx
.xok:
 mov ebx,[gfx_cursor_y]
 sub ebx,[desktop_icon_dy]
 jns .y
 xor ebx,ebx
.y: mov ecx,[comp_work_h352]
 sub ecx,48
 cmp ebx,ecx
 jbe .yok
 mov ebx,ecx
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
%ifdef SHELL54
 db 13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123,124,125,126,127,128
%endif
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
wm_system_hover164_row dd -1
wm_system_labels164 dd wm_sys_restore,wm_sys_min,wm_sys_max,wm_sys_close
wm_sys_short164 db 'ALT + F4',0
wm_sys_restore db 'Restore',0
wm_sys_min db 'Minimize',0
wm_sys_max db 'Maximize',0
wm_sys_close db 'Close',0
desktop_icon_glyph db 'C:',0
desktop_icon_line1 db 'DOS',0
desktop_icon_line2 db 'PROMPT',0
