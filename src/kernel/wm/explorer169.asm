; Focused Explorer: coalesce scroll invalidations, redraw only selected panes.
; All coordinates are local, but the surface pitch remains the desktop pitch.
; A covered, clipped, resized or modal window falls back to the full compositor.
; EAX snapshot, EBP window id, ECX action 301..306.
exp_mark169:
 pushad
 cmp dword [eax+PN_AVAILABLE],0
 je .done
 mov byte [comp_valid+ebp-1],0
 cmp ebp,[wm_focus]
 jne .full
 call ed_safe161
 jc .full
 cmp dword [ed_owner158],0
 jne .full
 cmp byte [comp_dirty],0
 je .new
 cmp byte [comp_dirty],8
 jne .full
 cmp ebp,[exp_owner169]
 jne .full
 jmp .add
.new:
 mov [exp_owner169],ebp
 mov dword [exp_pending169],0
.add:
 ; 301,303,305 = left; 302,304,306 = right.
 dec ecx
 and ecx,1
 bts dword [exp_pending169],ecx
 mov byte [comp_dirty],8
.done: popad
 ret
.full:
 mov byte [comp_dirty],1
 jmp .done

exp_fast169:
 pushad
 call ed_safe161
 jc .full
 cmp dword [ed_owner158],0
 jne .full
 mov ebp,[exp_owner169]
 cmp ebp,[wm_focus]
 jne .full
 mov eax,ebp
 call sh_visible
 jc .full
 cmp byte [sm_window_kind155+ebp-1],6
 jne .full
 cmp dword [edi+WM_W],184
 jb .full
 cmp dword [edi+WM_H],108
 jb .full
 mov eax,[edi+WM_X]
 cmp eax,[comp_width259]
 jae .full
 add eax,[edi+WM_W]
 cmp eax,[comp_width259]
 ja .full
 mov eax,[edi+WM_Y]
 cmp eax,[comp_work_h352]
 jae .full
 add eax,[edi+WM_H]
 cmp eax,[comp_work_h352]
 ja .full
 ; Geometry is unchanged. Read the cached, validated PE snapshot.
 push edi
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 call panel_call159
 pop edi
 test eax,eax
 jz .full
 mov esi,eax
 mov eax,[esi+EX_SPLIT168]
 cmp eax,80
 jb .full
 mov ecx,[edi+WM_W]
 sub ecx,100
 cmp eax,ecx
 ja .full
 mov eax,[edi+WM_X]
 add eax,8
 test dword [exp_pending169],1
 jnz .left238
 mov eax,[edi+WM_X]
 add eax,[esi+EX_SPLIT168]
 add eax,5
.left238:
 mov [exp_pub_x0238],eax
 mov eax,[edi+WM_X]
 test dword [exp_pending169],2
 jz .left_end238
 add eax,[edi+WM_W]
 sub eax,8
 jmp .end238
.left_end238:
 add eax,[esi+EX_SPLIT168]
.end238:
 mov [exp_pub_x1238],eax
 mov eax,[edi+WM_Y]
 add eax,EX_Y168
 mov [comp_move_y0],eax
 mov eax,[edi+WM_Y]
 add eax,[edi+WM_H]
 sub eax,38
 mov [comp_move_y1],eax
 mov eax,[edi+WM_Y]
 imul eax,[comp_pitch259]
 mov ecx,[edi+WM_X]
 lea eax,[eax+ecx*2+COMP_DESK]
 mov [gfx_base],eax
 push eax
 mov eax,[comp_pitch259]
 mov [gfx_pitch],eax
 pop eax
 mov eax,[edi+WM_W]
 mov [gfx_width],eax
 mov eax,[edi+WM_H]
 mov [gfx_height],eax
 mov eax,[exp_pending169]
 mov [exp_draw_mask169],eax
 mov edi,esi
 call exp_draw168
 mov dword [exp_draw_mask169],0
 call comp_target
 call wm_cursor_update
 mov byte [comp_only_cursor],3
 call comp_publish
 inc dword [exp_fast_frames169]
 popad
 ret
.full:
 mov dword [exp_draw_mask169],0
 popad
 jmp wm_paint
align 4
exp_owner169 dd 0
exp_pending169 dd 0
exp_fast_frames169 dd 0
exp_pub_x0238 dd 0
exp_pub_x1238 dd 0
