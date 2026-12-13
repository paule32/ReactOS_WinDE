; Caption buttons share the same press/leave/release policy as TButton.
; EAX handle, EDX caption ordinal 1..3.
frame_arm221:
 pushad
 mov [frame_capture221],eax
 mov [frame_kind221],edx
 call wm_geometry_dirty
 popad
 ret
frame_cancel221:
 pushad
 mov eax,[frame_capture221]
 test eax,eax
 jz .done
 cmp dword [frame_kind221],0
 je .done
 mov dword [frame_kind221],0
 call wm_geometry_dirty
.done: popad
 ret
frame_destroy221:
 cmp eax,[frame_capture221]
 jne .done
 call frame_cancel221
 mov dword [frame_capture221],0
.done: ret
; EBP window id, EDX ordinal; EAX/EBX/ECX/ESI rectangle unchanged.
frame_bevel221:
 cmp ebp,[frame_capture221]
 jne .normal
 cmp edx,[frame_kind221]
 jne .normal
 jmp wm_sunken
.normal: jmp wm_bevel
frame_event221:
 cmp dword [frame_capture221],0
 je .pass
 pushad
 mov ebp,[edi+12]
 and ebp,1
 mov [wm_button],ebp
 mov eax,[frame_capture221]
 cmp dword [frame_kind221],0
 je .finish
 cmp eax,[wm_focus]
 jne .cancel
 call sh_visible
 jc .cancel
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call wm_hit
 cmp eax,[frame_capture221]
 jne .cancel
 call wm_get
 jc .cancel
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 call wm_caption_hit
 cmp edx,[frame_kind221]
 jne .cancel
 test ebp,ebp
 jnz .used
 ; Clear capture before dispatch, because action may destroy its window.
 mov dword [frame_capture221],0
 mov dword [frame_kind221],0
 call wm_geometry_dirty
 cmp edx,1
 je .min
 cmp edx,2
 je .max
 call ed_close158
 jmp .used
.min: call sh_minimize
 jmp .used
.max: call wm_toggle_max153
 jmp .used
.cancel: call frame_cancel221
.finish:
 test ebp,ebp
 jnz .used
 mov dword [frame_capture221],0
 mov dword [frame_kind221],0
.used: popad
 stc
 ret
.pass: clc
 ret
align 4
frame_capture221 dd 0
frame_kind221 dd 0
