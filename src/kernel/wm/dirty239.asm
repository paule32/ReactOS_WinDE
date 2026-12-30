; Calculator and taskbar partial repaint. COMP_DESK is the clean backbuffer;
; COMP_SHADOW retains the published image. The existing span publisher also
; updates old/new cursor rows. Geometry, focus and overlays use full paint.
; EBP calculator owner, EDX dirty control bitset (bit 30 = display).
cal_mark239:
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
 cmp byte [comp_dirty],12
 jne .full
 cmp ebp,[cal_owner239]
 jne .full
 jmp .add
.new:
 mov [cal_owner239],ebp
 mov dword [cal_pending239],0
.add:
 or [cal_pending239],edx
 mov byte [comp_dirty],12
 popad
 ret
.full:
 mov byte [comp_dirty],1
 popad
 ret

cal_fast239:
 pushad
 call ed_safe161
 jc .full
 cmp dword [ed_owner158],0
 jne .full
 mov ebp,[cal_owner239]
 cmp ebp,[wm_focus]
 jne .full
 mov eax,ebp
 call sh_visible
 jc .full
 cmp byte [sm_window_kind155+ebp-1],9
 jne .full
 cmp dword [edi+WM_W],248
 jb .full
 cmp dword [edi+WM_H],253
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
 ; The supervisor returns the cached calculator snapshot (no Ring-3 call).
 push edi
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 call panel_call159
 pop edi
 test eax,eax
 jz .full
 mov [cal_snapshot239],eax
 ; Calculate local bounding rectangle. Only selected controls are drawn.
 mov eax,[edi+WM_W]
 mov [cal_x0239],eax
 mov eax,[edi+WM_H]
 mov [cal_y0239],eax
 mov dword [cal_x1239],0
 mov dword [cal_y1239],0
 mov ecx,[cal_pending239]
 test ecx,0x40000000
 jz .buttons
 mov dword [cal_x0239],8
 mov dword [cal_y0239],49
 mov eax,[edi+WM_W]
 sub eax,8
 mov [cal_x1239],eax
 mov dword [cal_y1239],118
.buttons:
 and ecx,0x3fffffff
 jz .bounds
.next:
 bsf eax,ecx
 btr ecx,eax
 push ecx
 mov ecx,eax
 call cal_geo168
 cmp eax,[cal_x0239]
 jae .x0
 mov [cal_x0239],eax
.x0:
 cmp ebx,[cal_y0239]
 jae .y0
 mov [cal_y0239],ebx
.y0:
 add eax,36
 cmp eax,[cal_x1239]
 jbe .x1
 mov [cal_x1239],eax
.x1:
 add ebx,24
 cmp ebx,[cal_y1239]
 jbe .y1
 mov [cal_y1239],ebx
.y1:
 pop ecx
 test ecx,ecx
 jnz .next
.bounds:
 mov eax,[cal_x0239]
 cmp eax,[cal_x1239]
 jae .full
 add eax,[edi+WM_X]
 mov [exp_pub_x0238],eax
 mov eax,[cal_x1239]
 add eax,[edi+WM_X]
 mov [exp_pub_x1238],eax
 mov eax,[cal_y0239]
 add eax,[edi+WM_Y]
 mov [comp_move_y0],eax
 mov eax,[cal_y1239]
 add eax,[edi+WM_Y]
 mov [comp_move_y1],eax
 mov eax,[edi+WM_Y]
 imul eax,[comp_pitch259]
 mov ecx,[edi+WM_X]
 lea eax,[COMP_DESK+eax+ecx*2]
 mov [gfx_base],eax
 push eax
 mov eax,[comp_pitch259]
 mov [gfx_pitch],eax
 pop eax
 mov eax,[edi+WM_W]
 mov [gfx_width],eax
 mov eax,[edi+WM_H]
 mov [gfx_height],eax
 mov eax,[cal_pending239]
 mov [cal_mask239],eax
 mov [btn_paint167],ebp
 mov edi,[cal_snapshot239]
 call cal_draw168
 mov dword [cal_mask239],0
 call comp_target
 call wm_cursor_update
 mov byte [comp_only_cursor],3
 call comp_publish
 inc dword [cal_fast_frames239]
 popad
 ret
.full:
 mov dword [cal_mask239],0
 popad
 jmp wm_paint

; EDX=1 task page, 2 clock. Other outstanding dirty work takes priority
; via full composition; no competing overlay can be overwritten.
task_mark239:
 pushad
 call ed_safe161
 jc .full
 cmp byte [comp_dirty],0
 je .new
 cmp byte [comp_dirty],13
 jne .full
 jmp .add
.new:
 mov dword [task_pending239],0
.add:
 or [task_pending239],edx
 mov byte [comp_dirty],13
 popad
 ret
.full:
 mov byte [comp_dirty],1
 popad
 ret

task_fast239:
 pushad
 call ed_safe161
 jc .full
 call comp_target
 test dword [task_pending239],1
 jz .clock
 call sh_tasks_paint239
 mov dword [exp_pub_x0238],SM155_TASK_X
 mov eax,[sm_task_end392]
 mov [exp_pub_x1238],eax
 test dword [task_pending239],2
 jz .publish
.clock:
 call sh_clock_paint239
 cmp dword [task_pending239],2
 jne .both
%ifdef RDP_TRAY280
 mov eax,RDP_X280
%else
 mov eax,698
%endif
 add eax,[desktop_dx392]
 mov [exp_pub_x0238],eax
.both:
 mov eax,[comp_width259]
 sub eax,4
 mov [exp_pub_x1238],eax
.publish:
 mov eax,[comp_work_h352]
 add eax,5
 mov [comp_move_y0],eax
 add eax,24
 mov [comp_move_y1],eax
 call wm_cursor_update
 mov byte [comp_only_cursor],3
 call comp_publish
 inc dword [task_fast_frames239]
 popad
 ret
.full:
 popad
 jmp wm_paint

align 4
cal_owner239 dd 0
cal_pending239 dd 0
cal_snapshot239 dd 0
cal_x0239 dd 0
cal_y0239 dd 0
cal_x1239 dd 0
cal_y1239 dd 0
cal_fast_frames239 dd 0
task_pending239 dd 0
task_fast_frames239 dd 0
