; Common input event bits 8..15: signed vertical wheel delta, positive up.
; Scroll the visible console under the cursor, without raising a covered
; window or stealing keyboard focus. Never disturb menus or mouse capture.
; CF set if a wheel event was consumed, all registers preserved.
console_wheel153:
 pushad
 movsx ebp,byte [edi+13]
 test ebp,ebp
 jz .pass
 test dword [edi+12],7
 jnz .pass
 cmp dword [wm_button],0
 jne .pass
 cmp dword [console_right],0
 jne .pass
 cmp dword [wm_drag],0
 jne .pass
 cmp dword [wm_resize_id],0
 jne .pass
 cmp byte [console_scroll_capture],0
 jne .pass
 cmp byte [console_select_capture],0
 jne .pass
 cmp byte [sh_menu],0
 jne .pass
 cmp dword [wm_system_menu],0
 jne .pass
 cmp dword [app_menu_owner],0
 jne .pass
 cmp byte [console_menu],0
 jne .pass
 cmp byte [comp_ready],1
 jne .pass
 cmp dword [CON6_MAGIC],0x364e4f43
 jne .pass
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 cmp ebx,SH_BAR
 jae .pass
 call wm_hit
 cmp eax,3
 jne .pass
 call sh_visible
 jc .pass
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 cmp eax,4
 jb .pass
 mov ecx,[edi+WM_W]
 sub ecx,4
 cmp eax,ecx
 jae .pass
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,CON_CLIENT_TOP
 jb .pass
 mov ecx,[edi+WM_H]
 sub ecx,4
 cmp ebx,ecx
 jae .pass
 mov eax,ebp
%ifdef SHELL54
 call wdm_wheel_lines153
%else
 imul eax,3
%endif
 call console_scroll
 popad
 stc
 ret
.pass:
 popad
 clc
 ret
