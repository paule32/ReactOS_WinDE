; Stage 30 Fix 1: non-client window controls and interactive resize.
; All coordinates are screen pixels, with exclusive right/bottom endpoints.
; Private idle-only API, no new window slots and no changes to older stages.
WM_EDGE_L equ 1
WM_EDGE_R equ 2
WM_EDGE_T equ 4
WM_EDGE_B equ 8
WM_GRIP equ 5
WM_CORNER equ 12
WM_MIN_W1 equ 300 ; keep every font/explorer menu item reachable
WM_MIN_H1 equ 260 ; ten list rows and status, fixed preview layout
WM_MIN_W2 equ 220 ; settings checkbox plus frame
WM_MIN_H2 equ 172 ; all dialog controls and status
WM_WORK_W equ 800
WM_WORK_H equ SH_BAR

; EAX handle -> CF when maximized. No register modifications.
wm_is_maximized:
 bt dword [wm_maximized],eax
 ret

; EAX handle, EDI live window record. Min/max/close share exact paint offsets.
; Returns CF if consumed (caption button or resize capture), otherwise clear.
wm_frame_press:
 pushad
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 call wm_caption_hit
%ifdef SHELL54
 test edx,edx
 jz .edges
 call frame_arm221
 jmp .used
%endif
 cmp edx,3
 je .close
 cmp edx,2
 je .max
 cmp edx,1
 jne .edges
 call sh_minimize
 jmp .used
.close:
 call ed_close158
 jmp .used
.max:
 call wm_toggle_max
 jmp .used
.edges:
 call wm_is_maximized
 jc .pass
 ; Pure hit-test uses local coordinates and current size.
 call wm_edge_hit
 test edx,edx
 jz .pass
 mov [wm_resize_edges],edx
 mov [wm_resize_id],eax
 mov dword [wm_drag],0
 mov ecx,[gfx_cursor_x]
 mov [wm_resize_mx],ecx
 mov ecx,[gfx_cursor_y]
 mov [wm_resize_my],ecx
 mov ecx,[edi+WM_X]
 mov [wm_resize_orig],ecx
 mov ecx,[edi+WM_Y]
 mov [wm_resize_orig+4],ecx
 mov ecx,[edi+WM_W]
 mov [wm_resize_orig+8],ecx
 mov ecx,[edi+WM_H]
 mov [wm_resize_orig+12],ecx
.used: popad
 stc
 ret
.pass: popad
 clc
 ret

 ; ECX local x, EBX local y, EDI record -> EDX 0/1/2/3 (none/min/max/close).
; Exact 16x16 caption rectangles, two-pixel gaps. Used by press and hover.
wm_caption_hit:
 push eax
 xor edx,edx
 cmp ebx,4
 jb .done
 cmp ebx,20
 jae .done
 mov eax,[edi+WM_W]
 sub eax,56
 cmp ecx,eax
 jb .done
 add eax,16
 cmp ecx,eax
 jb .min
 add eax,2
 cmp ecx,eax
 jb .done
 add eax,16
 cmp ecx,eax
 jb .max
 add eax,2
 cmp ecx,eax
 jb .done
 add eax,16
 cmp ecx,eax
 jae .done
 mov edx,3
 jmp .done
.min: mov edx,1
 jmp .done
.max: mov edx,2
.done: pop eax
 ret

; ECX local x, EBX local y, EDI window record -> EDX edge bitmask.
; At least one coordinate must be inside the five-pixel border; corners
; extend along that border to twelve pixels. Preserves other registers.
wm_edge_hit:
 push eax
 xor edx,edx
 cmp ecx,[edi+WM_W]
 jae .done
 cmp ebx,[edi+WM_H]
 jae .done
 cmp ecx,WM_GRIP
 jb .left
 mov eax,[edi+WM_W]
 sub eax,WM_GRIP
 cmp ecx,eax
 jb .vertical
 or edx,WM_EDGE_R
 jmp .vertical
.left: or edx,WM_EDGE_L
.vertical:
 cmp ebx,WM_GRIP
 jb .top
 mov eax,[edi+WM_H]
 sub eax,WM_GRIP
 cmp ebx,eax
 jb .corner
 or edx,WM_EDGE_B
 jmp .corner
.top: or edx,WM_EDGE_T
.corner:
 test edx,WM_EDGE_L|WM_EDGE_R
 jz .horizontal_corner
 test edx,WM_EDGE_T|WM_EDGE_B
 jnz .done
 cmp ebx,WM_CORNER
 jb .top_corner
 mov eax,[edi+WM_H]
 sub eax,WM_CORNER
 cmp ebx,eax
 jb .done
 or edx,WM_EDGE_B
 jmp .done
.top_corner: or edx,WM_EDGE_T
 jmp .done
.horizontal_corner:
 test edx,edx
 jz .done
 cmp ecx,WM_CORNER
 jb .left_corner
 mov eax,[edi+WM_W]
 sub eax,WM_CORNER
 cmp ecx,eax
 jb .done
 or edx,WM_EDGE_R
 jmp .done
.left_corner: or edx,WM_EDGE_L
.done: pop eax
 ret

; EAX handle -> toggle between saved normal geometry and desktop work area.
wm_toggle_max:
 pushad
 call wm_get
 jc .done
 mov ebp,eax
 dec ebp
 shl ebp,4
 add ebp,wm_restore_rects
 btc dword [wm_maximized],eax
 jc .restore
 mov ebx,[edi+WM_X]
 mov [ebp],ebx
 mov ebx,[edi+WM_Y]
 mov [ebp+4],ebx
 mov ebx,[edi+WM_W]
 mov [ebp+8],ebx
 mov ebx,[edi+WM_H]
 mov [ebp+12],ebx
 mov dword [edi+WM_X],0
 mov dword [edi+WM_Y],0
 mov ebx,[comp_width259]
 mov [edi+WM_W],ebx
 mov ebx,[comp_work_h352]
 mov [edi+WM_H],ebx
 jmp .dirty
.restore:
 mov ebx,[ebp]
 mov [edi+WM_X],ebx
 mov ebx,[ebp+4]
 mov [edi+WM_Y],ebx
 mov ebx,[ebp+8]
 mov [edi+WM_W],ebx
 mov ebx,[ebp+12]
 mov [edi+WM_H],ebx
.dirty:
 call wm_geometry_dirty
.done: popad
 ret

; EAX window id. Invalidate packed surface (stride may have changed).
wm_geometry_dirty:
 mov byte [comp_valid+eax-1],0
 mov byte [comp_dirty],1
 ret

; EAX desired size, ECX minimum, EBX maximum -> EAX clamped size.
wm_clamp_size:
 cmp eax,ecx
 jge .min_ok
 mov eax,ecx
.min_ok:
 cmp eax,ebx
 jle .done
 mov eax,ebx
.done: ret

; Update captured geometry relative to the original mouse position, not
; relative to the previous clamped event. The opposite edge stays fixed.
; For partly offscreen windows we preserve the old move/21px grip rule.
wm_resize_update:
 pushad
 mov eax,[wm_resize_id]
 call sh_visible
 jc .cancel
 call wm_is_maximized
 jc .cancel
 mov esi,[wm_resize_edges]
 ; X axis: left edge moves right with positive dx, right edge grows.
 test esi,WM_EDGE_L|WM_EDGE_R
 jz .y
 mov edx,[gfx_cursor_x]
 sub edx,[wm_resize_mx]
 mov eax,[wm_resize_orig+8]
 mov ecx,WM_MIN_W1
 cmp dword [wm_resize_id],1
 je .min_w
 mov ecx,WM_MIN_W2
 cmp dword [wm_resize_id],3
 jne .min_w
 mov ecx,280
.min_w:
 cmp dword [wm_resize_id],2
 jne .editor_width158
 mov ecx,380
 jmp .width_ready158
.editor_width158:
 push eax
 mov eax,[wm_resize_id]
 call ed_is158
 pop eax
 jc .width_ready158
 mov ecx,320
.width_ready158:
%ifdef SHELL54
 push eax
 mov eax,[wm_resize_id]
 call panel_kind159
 pop eax
 jc .width_ready159
 mov ecx,420
.width_ready159:
 call wm_caption_min164
%endif
 test esi,WM_EDGE_L
 jz .right
 sub eax,edx
 ; Maximum width is original right edge or desktop width, whichever
 ; is smaller; minimum width also keeps at least 21 pixels on screen.
 mov ebx,[wm_resize_orig]
 add ebx,[wm_resize_orig+8]
 mov ebp,ebx
 sub ebp,[comp_max_x352]
 cmp ecx,ebp
 jge .left_min
 mov ecx,ebp
.left_min:
 cmp ebx,[comp_width259]
 jbe .left_max
 mov ebx,[comp_width259]
.left_max:
 call wm_clamp_size
 mov edx,[wm_resize_orig]
 add edx,[wm_resize_orig+8]
 sub edx,eax
 cmp edx,[edi+WM_X]
 jne .left_changed
 cmp eax,[edi+WM_W]
 je .y
.left_changed:
 mov [edi+WM_X],edx
 jmp .width_changed
.right:
 add eax,edx
 mov ebx,[comp_width259]
 sub ebx,[wm_resize_orig]
 ; If a moved window starts too far right, keep its minimum size.
 cmp ebx,ecx
 jae .right_max
 mov ebx,ecx
.right_max:
 call wm_clamp_size
 cmp eax,[edi+WM_W]
 je .y
.width_changed:
 mov [edi+WM_W],eax
 mov eax,[wm_resize_id]
 call wm_geometry_dirty
.y:
 test esi,WM_EDGE_T|WM_EDGE_B
 jz .done
 mov edx,[gfx_cursor_y]
 sub edx,[wm_resize_my]
 mov eax,[wm_resize_orig+12]
 mov ecx,WM_MIN_H1
 cmp dword [wm_resize_id],1
 je .min_h
 mov ecx,WM_MIN_H2
 cmp dword [wm_resize_id],3
 jne .min_h
 mov ecx,140
.min_h:
 cmp dword [wm_resize_id],2
 jne .editor_height158
 mov ecx,280
 jmp .height_ready158
.editor_height158:
 push eax
 mov eax,[wm_resize_id]
 call ed_is158
 pop eax
 jc .height_ready158
 mov ecx,260
.height_ready158:
%ifdef SHELL54
 push eax
 mov eax,[wm_resize_id]
 call panel_kind159
 pop eax
 jc .height_ready159
 mov ecx,300
.height_ready159:
 mov ecx,26
%endif
 test esi,WM_EDGE_T
 jz .bottom
 sub eax,edx
 mov ebx,[wm_resize_orig+4]
 add ebx,[wm_resize_orig+12]
 mov ebp,ebx
 sub ebp,[comp_max_y352]
 cmp ecx,ebp
 jge .top_min
 mov ecx,ebp
.top_min:
 cmp ebx,[comp_work_h352]
 jbe .top_max
 mov ebx,[comp_work_h352]
.top_max:
 call wm_clamp_size
 mov edx,[wm_resize_orig+4]
 add edx,[wm_resize_orig+12]
 sub edx,eax
 cmp edx,[edi+WM_Y]
 jne .top_changed
 cmp eax,[edi+WM_H]
 je .done
.top_changed:
 mov [edi+WM_Y],edx
 jmp .height_changed
.bottom:
 add eax,edx
 mov ebx,[comp_work_h352]
 sub ebx,[wm_resize_orig+4]
 cmp ebx,ecx
 jae .bottom_max
 mov ebx,ecx
.bottom_max:
 call wm_clamp_size
 cmp eax,[edi+WM_H]
 je .done
.height_changed:
 mov [edi+WM_H],eax
 mov eax,[wm_resize_id]
 call wm_geometry_dirty
 jmp .done
.cancel:
 mov dword [wm_resize_id],0
 mov dword [wm_resize_edges],0
.done: popad
 ret

; Draw the two additional classic caption buttons in dedicated surfaces.
; EBP id, EDI record. Coordinates match wm_frame_press exactly.
wm_extra_buttons:
 pushad
 mov eax,COMP_MIN1
 cmp ebp,1
 je .min_slot
 mov eax,COMP_MIN2
.min_slot:
 mov ecx,16
 mov esi,16
 mov dx,WIN95_FACE
 call comp_element_begin
 xor eax,eax
 xor ebx,ebx
%ifdef SHELL54
 mov edx,1
 call frame_bevel221
%else
 call wm_bevel
%endif
 mov eax,4
 mov ebx,11
 mov ecx,8
 mov esi,3
 xor edx,edx
 call gfx_fillrect
 mov eax,[edi+WM_W]
 sub eax,56
 mov ebx,4
 call comp_element_end
 mov eax,COMP_MAX1
 cmp ebp,1
 je .max_slot
 mov eax,COMP_MAX2
.max_slot:
 mov ecx,16
 mov esi,16
 mov dx,WIN95_FACE
 call comp_element_begin
 xor eax,eax
 xor ebx,ebx
%ifdef SHELL54
 mov edx,2
 call frame_bevel221
%else
 call wm_bevel
%endif
 mov eax,ebp
 call wm_is_maximized
 jc .restore_icon
 mov eax,3
 mov ebx,3
 mov ecx,10
 mov esi,10
 xor edx,edx
 call wm_caption_outline154
 jmp .publish
.restore_icon:
 ; Two overlapping window outlines, front window masks rear outline.
 mov eax,5
 mov ebx,3
 mov ecx,8
 mov esi,8
 xor edx,edx
 call wm_caption_outline154
 mov eax,3
 mov ebx,5
 mov ecx,8
 mov esi,8
 mov dx,WIN95_FACE
 call gfx_fillrect
 xor edx,edx
 call wm_caption_outline154
.publish:
 mov eax,[edi+WM_W]
 sub eax,38
 mov ebx,4
 call comp_element_end
 popad
 ret

; EAX/EBX origin, ECX/ESI bounds, black DX, preserved.
wm_caption_outline154:
 pushad
 call gfx_rectangle
 inc eax
 inc ebx
 sub ecx,2
 sub esi,2
 call gfx_rectangle
 dec eax
 dec ebx
 add ecx,2
 mov esi,3
 call gfx_fillrect
 popad
 ret

wm_maximized times (WM_MAX155/32+1) dd 0
wm_restore_rects times WM_MAX155*4 dd 0
wm_resize_edges dd 0
wm_resize_id dd 0
wm_resize_mx dd 0
wm_resize_my dd 0
wm_resize_orig times 4 dd 0

%ifdef SHELL54
; Minimum title width is measured in the actual title font. No child
; controls participate. 22px icon/left inset, 54px caption area and margins.
; EDI live window, ECX result; preserve pointer deltas and desired size.
wm_caption_min164:
 push eax
 push esi
 mov esi,[edi+WM_TITLE]
 call ui_title_width164
 add eax,82
 cmp eax,[comp_width259]
 jbe .bounded
 mov eax,[comp_width259]
.bounded:
 mov ecx,eax
 pop esi
 pop eax
 ret
%endif
