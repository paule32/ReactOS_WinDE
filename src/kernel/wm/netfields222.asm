; Network input changes: coalesce field rectangles on the clean desktop.
; All other operations keep the normal window/compositor invalidation path.
net_mark222:
 pushad
 mov byte [comp_valid+ebp-1],0
 cmp ebp,[wm_focus]
 jne .full
 call ed_safe161
 jc .full
 cmp dword [ed_owner158],0
 jne .full
 cmp byte [comp_dirty],0
 je .new
 cmp byte [comp_dirty],9
 jne .full
 cmp ebp,[net_owner222]
 jne .full
 jmp .add
.new:
 mov [net_owner222],ebp
 mov dword [net_pending222],0
.add:
 or [net_pending222],ecx
 mov byte [comp_dirty],9
 popad
 ret
.full:
 mov byte [comp_dirty],1
 popad
 ret

net_fast222:
 pushad
 call ed_safe161
 jc .full
 cmp dword [ed_owner158],0
 jne .full
 mov ebp,[net_owner222]
 cmp ebp,[wm_focus]
 jne .full
 mov eax,ebp
 call sh_visible
 jc .full
 cmp byte [sm_window_kind155+ebp-1],3
 jne .full
 cmp dword [edi+WM_W],364
 jb .full
 cmp dword [edi+WM_H],192
 jb .full
 mov eax,[edi+WM_X]
 cmp eax,800
 jae .full
 add eax,[edi+WM_W]
 cmp eax,800
 ja .full
 mov eax,[edi+WM_Y]
 cmp eax,SH_BAR
 jae .full
 add eax,[edi+WM_H]
 cmp eax,SH_BAR
 ja .full
 push edi
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 call panel_call159
 pop edi
 test eax,eax
 jz .full
 cmp dword [eax+PN_MODE],1
 jne .full
 mov esi,eax
 ; Determine the bounding dirty rows, including old and new carets.
 mov ecx,[net_pending222]
 and ecx,31
 jz .full
 bsf eax,ecx
 imul eax,28
 add eax,[edi+WM_Y]
 add eax,52
 mov [comp_move_y0],eax
 bsr eax,ecx
 imul eax,28
 add eax,[edi+WM_Y]
 add eax,72
 mov [comp_move_y1],eax
 ; Target is the software back buffer, never the hardware framebuffer.
 mov eax,[edi+WM_Y]
 imul eax,1600
 mov edx,[edi+WM_X]
 lea eax,[eax+edx*2+COMP_DESK]
 mov [gfx_base],eax
 mov dword [gfx_pitch],1600
 mov eax,[edi+WM_W]
 mov [gfx_width],eax
 mov eax,[edi+WM_H]
 mov [gfx_height],eax
 mov [btn_paint167],ebp
 mov edi,esi
 call net_fields222
 call comp_target
 call wm_cursor_update
 mov byte [comp_only_cursor],2
 call comp_publish
 inc dword [net_fast_frames222]
 popad
 ret
.full:
 popad
 jmp wm_paint
align 4
net_owner222 dd 0
net_pending222 dd 0
net_draw_mask222 dd 0
net_fast_frames222 dd 0
net_caret_buf222 times 16 db 0
