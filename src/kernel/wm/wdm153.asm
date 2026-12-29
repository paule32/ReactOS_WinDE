; Private Ring-3 window-policy bridge. Trusted kernel records and pixel
; surfaces remain in supervisor memory. The wire contains only values.
; All callers run serialized in boot/idle context, never in an IRQ.
WDM_VERSION153 equ 1
WDM_WHEEL153 equ 1
WDM_FRAME153 equ 2
WDM_TOGGLE153 equ 3
WDM_MOVE153 equ 4
WDM_SIZE153 equ 5
WDM_CYCLE153 equ 6
WD_OP equ 4
WD_X equ 8
WD_Y equ 12
WD_W equ 16
WD_H equ 20
WD_A equ 24
WD_B equ 28
WD_C equ 32
WD_D equ 36
WD_FLAGS equ 40
WD_ID equ 44
WD_RESULT equ 48
WD_RX equ 52
WD_RY equ 56
WD_RW equ 60
WD_RH equ 64

wdm_start153:
 pushad
 call ul_desktop_start153
 cmp eax,1
 sete byte [wdm_ready153]
 jne .done
 mov byte [comp_dirty],1
.done:
 popad
 ret
; EDX operation. Clear and initialize wire, preserve registers.
wdm_begin153:
 pushad
 mov edi,wdm_wire153
 xor eax,eax
 mov ecx,17
 cld
 rep stosd
 mov dword [wdm_wire153],WDM_VERSION153
 mov [wdm_wire153+WD_OP],edx
 popad
 ret
; CF set on unavailable host or invalid/failed response. No state applied.
wdm_send153:
 pushad
 cmp byte [wdm_ready153],1
 jne .bad
 ; ABI 1 policy and supervisor reply validation assume 800x600.
 ; Until the geometry-aware protocol is available, use kernel fallbacks.
 cmp dword [comp_width259],800
 jne .bad
 cmp dword [comp_height259],600
 jne .bad
 mov edi,wdm_wire153
 call ul_desktop_event153
 cmp eax,1
 jne .failed
 popad
 clc
 ret
.failed:
 mov byte [wdm_ready153],0
.bad:
 popad
 stc
 ret
; EDI -> window, EAX handle. Preserve all registers.
wdm_rect153:
 pushad
 mov esi,edi
 mov edi,wdm_wire153+WD_X
 mov ecx,4
 cld
 rep movsd
 mov [wdm_wire153+WD_ID],eax
 popad
 ret
; EDI live window, EAX handle; response already validated by supervisor.
wdm_apply_rect153:
 pushad
 mov esi,wdm_wire153+WD_RX
 mov ecx,4
 cld
 push edi
 repe cmpsd
 pop edi
 je .done
 mov esi,wdm_wire153+WD_RX
 mov ecx,4
 rep movsd
 call wm_geometry_dirty
.done:
 popad
 ret
; EAX signed wheel notches -> signed lines. Preserve other registers.
wdm_wheel_lines153:
 push edx
 cmp byte [wdm_ready153],1
 jne .fallback
 mov edx,WDM_WHEEL153
 call wdm_begin153
 mov [wdm_wire153+WD_A],eax
 call wdm_send153
 jc .fallback
 mov eax,[wdm_wire153+WD_RESULT]
 pop edx
 ret
.fallback:
 imul eax,3
 pop edx
 ret
; Click on caption/resize edge. WDM decides, kernel checks/apply action.
; Same ABI as wm_frame_press: CF consumed, registers unchanged.
wm_frame_press153:
 cmp byte [wdm_ready153],1
 jne wm_frame_press
 pushad
 mov edx,WDM_FRAME153
 call wdm_begin153
 call wdm_rect153
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov [wdm_wire153+WD_X],ecx
 mov ecx,[gfx_cursor_y]
 sub ecx,[edi+WM_Y]
 mov [wdm_wire153+WD_Y],ecx
 call wm_is_maximized
 setc cl
 movzx ecx,cl
 mov [wdm_wire153+WD_FLAGS],ecx
 call wdm_send153
 jc .fallback
 mov edx,[wdm_wire153+WD_RESULT]
 test edx,edx
 jz .pass
 cmp edx,1
 je .min
 cmp edx,2
 je .max
 cmp edx,3
 je .close
 and edx,15
 mov [wm_resize_edges],edx
 mov [wm_resize_id],eax
 mov dword [wm_drag],0
 mov ecx,[gfx_cursor_x]
 mov [wm_resize_mx],ecx
 mov ecx,[gfx_cursor_y]
 mov [wm_resize_my],ecx
 mov esi,edi
 mov edi,wm_resize_orig
 mov ecx,4
 cld
 rep movsd
 jmp .used
.min:
.max:
.close:
 call frame_arm221
.used:
 popad
 stc
 ret
.pass:
 popad
 clc
 ret
.fallback:
 popad
 jmp wm_frame_press
; WDM supplies the target work-area or saved rectangle. Kernel retains
; ownership of the saved geometry and the per-window maximize bit.
wm_toggle_max153:
 cmp byte [wdm_ready153],1
 jne wm_toggle_max
 pushad
 call wm_get
 jc .done
 mov edx,WDM_TOGGLE153
 call wdm_begin153
 call wdm_rect153
 mov ebp,eax
 dec ebp
 shl ebp,4
 add ebp,wm_restore_rects
 call wm_is_maximized
 setc cl
 movzx ecx,cl
 mov [wdm_wire153+WD_FLAGS],ecx
 push edi
 mov esi,ebp
 mov edi,wdm_wire153+WD_A
 mov ecx,4
 cld
 rep movsd
 pop edi
 call wdm_send153
 jc .fallback
 btc dword [wm_maximized],eax
 jc .apply
 push edi
 mov esi,edi
 mov edi,ebp
 mov ecx,4
 rep movsd
 pop edi
.apply:
 call wdm_apply_rect153
.done:
 popad
 ret
.fallback:
 popad
 jmp wm_toggle_max
; Keep the Stage 152 prefilter in ring 0: a motion below 8px does not
; cause an address-space switch or a repaint. WDM computes the accepted
; position for significant motion and for final release.
wm_move_pointer153:
 cmp byte [wdm_ready153],1
 jne wm_move_pointer152
 pushad
 mov eax,[wm_drag]
 test eax,eax
 jz .done
 call wm_get
 jc .done
 mov ebx,[gfx_cursor_x]
 sub ebx,[wm_dx]
 jns .x
 xor ebx,ebx
.x:
 cmp ebx,[comp_max_x352]
 jbe .y
 mov ebx,[comp_max_x352]
.y:
 mov ecx,[gfx_cursor_y]
 sub ecx,[wm_dy]
 jns .yc
 xor ecx,ecx
.yc:
 cmp ecx,[comp_max_y352]
 jbe .delta
 mov ecx,[comp_max_y352]
.delta:
 mov edx,ebx
 sub edx,[edi+WM_X]
 jns .ax
 neg edx
.ax:
 mov esi,ecx
 sub esi,[edi+WM_Y]
 jns .ay
 neg esi
.ay:
 cmp edx,8
 jae .send
 cmp esi,8
 jae .send
 cmp dword [wm_button],0
 jne .done
 cmp byte [wm_drag_moved152],1
 jne .done
 or edx,esi
 jz .done
.send:
 mov edx,WDM_MOVE153
 call wdm_begin153
 call wdm_rect153
 ; Pass the raw requested coordinates to WDM for its clamping policy.
 mov ebx,[gfx_cursor_x]
 sub ebx,[wm_dx]
 mov [wdm_wire153+WD_A],ebx
 mov ecx,[gfx_cursor_y]
 sub ecx,[wm_dy]
 mov [wdm_wire153+WD_B],ecx
 movzx edx,byte [wm_drag_moved152]
 cmp dword [wm_button],0
 jne .flags
 or edx,2
.flags:
 mov [wdm_wire153+WD_FLAGS],edx
 call wdm_send153
 jc .fallback
 cmp dword [wdm_wire153+WD_RESULT],1
 jne .done
 mov ebx,[wdm_wire153+WD_RX]
 mov ecx,[wdm_wire153+WD_RY]
 mov byte [wm_drag_moved152],1
 call wm_move
 jc .done
 cmp byte [comp_dirty],0
 jne .done
 mov byte [comp_dirty],2
.done:
 popad
 ret
.fallback:
 popad
 jmp wm_move_pointer152
; Resize from the captured original rectangle, not from previous samples.
wm_resize_update153:
 cmp byte [wdm_ready153],1
 jne wm_resize_update
 pushad
 mov eax,[wm_resize_id]
 call sh_visible
 jc .fallback
 call wm_is_maximized
 jc .fallback
 mov edx,WDM_SIZE153
 call wdm_begin153
 mov [wdm_wire153+WD_ID],eax
 call wm_caption_min164
 mov [wdm_wire153+WD_C],ecx
 mov dword [wdm_wire153+WD_D],26
 push edi
 mov esi,wm_resize_orig
 mov edi,wdm_wire153+WD_X
 mov ecx,4
 cld
 rep movsd
 pop edi
 mov edx,[gfx_cursor_x]
 sub edx,[wm_resize_mx]
 mov [wdm_wire153+WD_A],edx
 mov edx,[gfx_cursor_y]
 sub edx,[wm_resize_my]
 mov [wdm_wire153+WD_B],edx
 mov edx,[wm_resize_edges]
 mov [wdm_wire153+WD_FLAGS],edx
 call wdm_send153
 jc .fallback
 call wdm_apply_rect153
 popad
 ret
.fallback:
 popad
 jmp wm_resize_update
; WDM chooses the next visible handle. Existing kernel z-order is updated
; only after the returned handle has been checked against the live mask.
wm_cycle153:
 cmp byte [wdm_ready153],1
 jne wm_cycle
 pushad
 mov edx,WDM_CYCLE153
 call wdm_begin153
 mov eax,[wm_focus]
 mov [wdm_wire153+WD_ID],eax
 mov eax,1
.loop:
 call sh_visible
 jc .next
 bts dword [wdm_wire153+WD_A],eax
.next:
 inc eax
 cmp eax,WM_MAX155+1
 jb .loop
 call wdm_send153
 jc .fallback
 mov eax,[wdm_wire153+WD_RESULT]
 test eax,eax
 jz .done
 call wm_raise
.done:
 popad
 ret
.fallback:
 popad
 jmp wm_cycle
wdm_ready153 db 0
align 4
wdm_wire153 times 17 dd 0
