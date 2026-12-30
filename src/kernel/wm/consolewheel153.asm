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
 cmp ebx,[comp_work_h352]
 jae .pass
 call wm_hit
 cmp eax,3
 je .console159
%ifdef SHELL54
 cmp eax,[save_owner362]
 je .done166
 call ed_dialog_wheel166
 jc .done166
 call ed_is158
 jnc .editor160
 call panel_kind159
 jc .pass
 cmp byte [sm_window_kind155+eax-1],5
 je .pointer358
 cmp byte [sm_window_kind155+eax-1],17
 jb .other240
 ; DBIDE needs the same local pointer coordinates as mdi_pointer240.
 ; Keep the signed wheel delta in ECX and use EDX for packed Y:X.
 mov edx,0
 cmp byte [sm_window_kind155+eax-1],17
 je .pointer358
 cmp byte [sm_window_kind155+eax-1],HOSTWIN_KIND359
 jb .wheel_send276
.pointer358:
 call sh_visible
 jc .pass
 mov edx,[gfx_cursor_y]
 sub edx,[edi+WM_Y]
 shl edx,16
 mov ebx,[gfx_cursor_x]
 sub ebx,[edi+WM_X]
 mov dx,bx
.wheel_send276:
 mov ecx,ebp
 mov ebp,eax
 mov eax,6
 call panel_call159
 call panel_changed159
 jmp .done166
.other240:
 call font_wheel237
 jc .done166
 call exp_wheel168
 jc .done166
 cmp byte [sm_window_kind155+eax-1],7
 jne .pass
 push eax
 call sh_visible
 jc .ed_skip159
 mov eax,[gfx_cursor_y]
 sub eax,[edi+WM_Y]
 cmp eax,48
 jb .ed_skip159
 mov ecx,[edi+WM_H]
 sub ecx,24
 cmp eax,ecx
 jae .ed_skip159
 pop eax
 mov edx,ebp
 mov ecx,1
 test edx,edx
 jns .dos_scroll160
 neg edx
 mov ecx,2
.dos_scroll160:
 mov ebp,eax
 mov eax,2
 call panel_call159
 call panel_changed159
 popad
 stc
 ret
.editor160:
 push eax
 call sh_visible
 jc .ed_skip159
 mov eax,[gfx_cursor_y]
 sub eax,[edi+WM_Y]
 cmp eax,46
 jb .ed_skip159
 mov ecx,[edi+WM_H]
 sub ecx,20
 cmp eax,ecx
 jae .ed_skip159
 pop eax
 mov ecx,ebp
 imul ecx,3
 mov ebp,eax
 mov eax,6
 xor edx,edx
 call ed_call158
 test eax,eax
 jz .pass
 mov eax,ebp
 call ed_mark161
 popad
 stc
 ret
.done166: popad
 stc
 ret
.ed_skip159: pop eax
%endif
 jmp .pass
.console159:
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
