; Focused-console fast path. No full desktop redraw or window snapshot.
; All drawing into the existing packed local surface, then copy changed
; text rows and the scrollbar (clipped to the desktop work area).
console_paint152:
 pushad
 cmp byte [wm_switch_active154],0
 jne .full
 cmp dword [wm_drag],0
 jne .full
 cmp dword [wm_resize_id],0
 jne .full
 cmp dword [wm_focus],3
 jne .full
 cmp dword [comp_focus+8],3
 jne .full
 cmp byte [comp_valid+2],1
 jne .full
 cmp byte [sh_menu],0
 jne .full
 cmp dword [wm_system_menu],0
 jne .full
 cmp dword [app_menu_owner],0
 jne .full
%ifdef SHELL54
 cmp byte [app_menu_cache161],0
 jne .full
 cmp byte [app_menu_uncached161],0
 jne .full
%endif
 cmp byte [console_menu],0
 jne .full
 mov eax,3
 call sh_visible
 jc .full
 mov eax,[edi+WM_W]
 mov [gfx_width],eax
 add eax,eax
 mov [gfx_pitch],eax
 mov eax,[edi+WM_H]
 mov [gfx_height],eax
 mov dword [gfx_base],COMP_WIN3
 call console_draw_cached
 mov byte [console_client_pending152],0
 call comp_target
 xor ebp,ebp
.row:
 cmp ebp,[console_rows]
 jae .scrollbar
 cmp byte [console_dirty_rows152+ebp],0
 je .next
 mov eax,7
 imul ebx,ebp,CON_ROW_H
 add ebx,CON_TEXT_TOP
 mov ecx,[console_cols]
 imul ecx,6
 mov esi,CON_ROW_H
 call console_copy_rect152
.next:
 inc ebp
 jmp .row
.scrollbar:
 mov eax,[edi+WM_W]
 sub eax,18
 mov ebx,CON_CLIENT_TOP
 mov ecx,CON_SCROLL_W
 mov esi,[edi+WM_H]
 sub esi,CON_CLIENT_TOP+4
 call console_copy_rect152
 mov eax,[edi+WM_Y]
 add eax,CON_CLIENT_TOP
 mov [comp_move_y0],eax
 mov eax,[edi+WM_Y]
 add eax,[edi+WM_H]
 cmp eax,[comp_work_h352]
 jbe .end
 mov eax,[comp_work_h352]
.end:
 mov [comp_move_y1],eax
 call wm_cursor_update
 mov byte [comp_only_cursor],2
 call comp_publish
 inc dword [console_fast_frames152]
 popad
 ret
.full:
 ; If a full paint became necessary after scheduling the client update,
 ; invalidate slot 3 so its pending model changes are not lost.
 mov byte [comp_valid+2],0
 popad
 jmp wm_paint

; EAX,EBX local x,y; ECX,ESI w,h; EDI window record. Source pitch is
; the full window width, not the rectangle width. Destination is COMP_DESK.
console_copy_rect152:
 pushad
 mov edx,[edi+WM_W]
 add edx,edx
 push ebx
 imul ebx,edx
 lea ebp,[COMP_WIN3+ebx+eax*2]
 pop ebx
 add eax,[edi+WM_X]
 add ebx,[edi+WM_Y]
 cmp eax,[comp_width259]
 jae .done
 cmp ebx,[comp_work_h352]
 jae .done
 mov edi,[comp_width259]
 sub edi,eax
 cmp ecx,edi
 jbe .width
 mov ecx,edi
.width:
 mov edi,[comp_work_h352]
 sub edi,ebx
 cmp esi,edi
 jbe .height
 mov esi,edi
.height:
 test ecx,ecx
 jz .done
 test esi,esi
 jz .done
 mov edi,ebx
 imul edi,[comp_pitch259]
 lea edi,[COMP_DESK+edi+eax*2]
 mov ebx,esi
 mov esi,ebp
 cld
.row:
 push esi
 push edi
 push ecx
 rep movsw
 pop ecx
 pop edi
 pop esi
 add esi,edx
 add edi,[comp_pitch259]
 dec ebx
 jnz .row
.done:
 popad
 ret
console_fast_frames152 dd 0
