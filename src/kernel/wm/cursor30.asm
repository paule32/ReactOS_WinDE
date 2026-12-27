; Stage 30 Fix 4: cursor feedback for the actual non-client resize hit test.
; All routines run in the idle/boot consumer, not in an IRQ handler.
CUR_ARROW equ 0
CUR_SIZEWE equ 1
CUR_SIZENS equ 2
CUR_SIZENWSE equ 3
CUR_SIZENESW equ 4
CUR_HOT_X equ 7
CUR_HOT_Y equ 9

; Determine the cursor from the topmost visible window or active capture.
; Logical mouse coordinates remain the hotspot (never the bitmap origin).
wm_cursor_update:
 pushad
 xor esi,esi
%ifdef RDP_TRAY280
 cmp dword [rdp_page279],0
 jne .apply
%endif
 cmp byte [gfx_active],1
 jne .apply
 cmp byte [comp_ready],1
 jne .apply
 cmp byte [wm_switch_active154],0
 jne .apply
%ifdef SHELL54
 cmp dword [reg_menu_owner377],0
 jne .apply
 ; Keep a captured MDI edge cursor even outside the original frame.
 mov eax,[mdi_capture_id240]
 test eax,eax
 jz .no_mdi245
 cmp eax,WM_MAX155
 ja .apply
 movzx edx,byte [mdi_work242+eax-1]
 shr edx,4
 jmp .edge
.no_mdi245:
 cmp dword [reg_capture374],0
 je .explorer_capture374
 mov esi,CUR_SIZEWE
 jmp .apply
.explorer_capture374:
 cmp dword [exp_capture_handle168],0
 je .normal168
 cmp dword [exp_capture_axis168],0
 jne .apply
 mov esi,CUR_SIZEWE
 jmp .apply
.normal168:
%endif
 ; An active resize keeps its shape even beyond the original border.
 mov eax,[wm_resize_id]
 test eax,eax
 jz .hover
 call sh_visible
 jc .apply
 call wm_is_maximized
 jc .apply
 mov edx,[wm_resize_edges]
 jmp .edge
.hover:
 ; Normal window dragging has its own capture and must not show resize.
 cmp dword [wm_drag],0
 jne .apply
 cmp byte [desktop_icon_capture],0
 jne .apply
 cmp byte [console_scroll_capture],0
 jne .apply
 cmp byte [console_select_capture],0
 jne .apply
 cmp byte [console_menu],0
 jne .apply
 cmp dword [wm_system_menu],0
 jne .apply
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 cmp ebx,[comp_work_h352]
 jae .apply
 cmp byte [sh_menu],1
 jne .window
 ; Entire visible menu, including branding/outer frame, occludes windows.
 cmp eax,4
 jb .window
 cmp eax,194
 jae .window
 cmp ebx,SH_MENU
 jae .apply
.window:
 call wm_hit
 test eax,eax
 jz .apply
 call sh_visible
 jc .apply
%ifdef SHELL54
 ; Reuse the desktop's four directional cursor bitmaps.
 cmp eax,[wm_focus]
 jne .explorer245
 cmp eax,4
 jb .explorer245
 cmp byte [sm_window_kind155+eax-1],17
 jb .explorer245
 movzx edx,byte [mdi_work242+eax-1]
 shr edx,4
 jnz .edge
.explorer245:
 call reg_hover374
 jnc .explorer_hover374
 mov esi,CUR_SIZEWE
 jmp .apply
.explorer_hover374:
 call exp_target168
 jc .normal_hover168
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 sub ecx,edx
 cmp ecx,5
 jae .normal_hover168
 mov ecx,[gfx_cursor_y]
 sub ecx,[edi+WM_Y]
 cmp ecx,48
 jb .normal_hover168
 mov edx,[edi+WM_H]
 sub edx,38
 cmp ecx,edx
 jae .normal_hover168
 mov esi,CUR_SIZEWE
 jmp .apply
.normal_hover168:
%endif
 call wm_is_maximized
 jc .apply
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 call wm_caption_hit
 test edx,edx
 jnz .apply
 call wm_edge_hit
.edge:
 ; Same edge bits as wm_frame_press. Invalid/zero masks -> arrow.
 cmp edx,15
 ja .apply
 movzx esi,byte [wm_cursor_shapes+edx]
.apply:
 mov eax,esi
 cmp al,[gfx_cursor_shape]
 je .done
 mov [gfx_cursor_shape],al
 ; Even with a stationary pointer, old shape must be erased from shadow.
 mov byte [comp_cursor_dirty],1
.done:
 popad
 ret

; Convert the logical pointer to the signed bitmap origin for publication.
; Both the old and new origin rows are visited by cursor-only publication.
gfx_cursor_origin:
 push eax
 push ebx
 push ecx
 push edx
 movzx edx,byte [gfx_cursor_shape]
 cmp edx,CUR_SIZENESW
 jbe .valid
 xor edx,edx
.valid:
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 movzx ecx,byte [gfx_cursor_hot_x+edx]
 sub eax,ecx
 movzx ecx,byte [gfx_cursor_hot_y+edx]
 sub ebx,ecx
 movzx ecx,byte [gfx_cursor_heights+edx]
 mov [gfx_cursor_origin_h],ecx
 mov [gfx_cursor_origin_x],eax
 mov [gfx_cursor_origin_y],ebx
 pop edx
 pop ecx
 pop ebx
 pop eax
 ret

; EAX bitmap row, EDI clean packed viewport scratch row.
; WE uses 32-bit mask rows (19 pixels); the other shapes use 16-bit rows.
; The bit index counts down from width-1, avoiding a fixed 15-bit mask.
; Clip signed X before each write, even at a negative bitmap origin.
gfx_cursor_overlay_row:
 pushad
 movzx edx,byte [gfx_cursor_shape]
 cmp edx,CUR_SIZENESW
 jbe .valid
 xor edx,edx
.valid:
 movzx ecx,byte [gfx_cursor_heights+edx]
 cmp eax,ecx
 jae .done
 movzx ebp,byte [gfx_cursor_widths+edx]
 mov ecx,[gfx_cursor_outlines+edx*4]
 mov edx,[gfx_cursor_interiors+edx*4]
 cmp ebp,16
 jbe .word_rows
 mov ecx,[ecx+eax*4]
 mov eax,[edx+eax*4]
 jmp .begin
.word_rows:
 movzx ecx,word [ecx+eax*2]
 movzx eax,word [edx+eax*2]
.begin:
 mov esi,[gfx_cursor_origin_x]
 dec ebp
.pixel:
 cmp esi,[comp_width259]
 jae .skip ; unsigned also excludes negative X
 bt ecx,ebp
 jnc .skip
 mov word [edi+esi*2],0
 bt eax,ebp
 jnc .skip
 mov word [edi+esi*2],CUR_COLOR
.skip:
 inc esi
 dec ebp
 jns .pixel
.done:
 popad
 ret

; edge mask 0..15: left/right/top/bottom are bits 0/1/2/3.
wm_cursor_shapes db 0,1,1,0,2,3,4,0,2,4,3,0,0,0,0,0
align 4
gfx_cursor_origin_x dd 0
gfx_cursor_origin_y dd 0
gfx_cursor_origin_h dd CUR_H
gfx_cursor_draw_h dd CUR_H
gfx_cursor_shape db CUR_ARROW
; Per-shape geometry: arrow, WE, NS, NWSE, NESW.
; NS has an even height: its hotspot is the upper middle row (10).
gfx_cursor_widths db CUR_W,19,CUR_W,CUR_W,CUR_W
gfx_cursor_heights db CUR_H,CUR_H,22,CUR_H,CUR_H
gfx_cursor_hot_x db 0,9,CUR_HOT_X,CUR_HOT_X,CUR_HOT_X
gfx_cursor_hot_y db 0,CUR_HOT_Y,10,CUR_HOT_Y,CUR_HOT_Y
align 4
gfx_cursor_outlines dd gfx_cursor_outline,gfx_sizewe_outline,gfx_sizens_outline,gfx_sizenwse_outline,gfx_sizenesw_outline
gfx_cursor_interiors dd gfx_cursor_mask,gfx_sizewe_mask,gfx_sizens_mask,gfx_sizenwse_mask,gfx_sizenesw_mask
gfx_sizewe_outline dd 0x00000000,0x00000000,0x00000000,0x00000000,0x00007070,0x0000f078,0x0001f07c,0x0007ffff,0x0007ffff,0x0007ffff,0x0007ffff,0x0007ffff,0x0001f07c,0x0000f078,0x00007070,0x00000000,0x00000000,0x00000000,0x00000000
gfx_sizewe_mask dd 0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00002020,0x00006030,0x0000e038,0x0003fffe,0x0003fffe,0x0003fffe,0x0000e038,0x00006030,0x00002020,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000
gfx_sizens_outline dw 0x03e0,0x03e0,0x07f0,0x0ff8,0x1ffc,0x1ffc,0x1ffc,0x03e0,0x03e0,0x03e0,0x03e0,0x03e0,0x03e0,0x03e0,0x03e0,0x1ffc,0x1ffc,0x1ffc,0x0ff8,0x07f0,0x03e0,0x03e0
gfx_sizens_mask dw 0x0000,0x01c0,0x01c0,0x03e0,0x07f0,0x0ff8,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x0ff8,0x07f0,0x03e0,0x01c0,0x01c0,0x0000
gfx_sizenwse_outline dw 0x0000,0x0000,0x7f80,0x7f80,0x7f80,0x7f80,0x7f80,0x7fc0,0x7fe0,0x7fff,0x03ff,0x01ff,0x00ff,0x00ff,0x00ff,0x00ff,0x00ff,0x0000,0x0000
gfx_sizenwse_mask dw 0x0000,0x0000,0x0000,0x3f00,0x3f00,0x3c00,0x3e00,0x3700,0x3380,0x01c0,0x00e6,0x0076,0x003e,0x001e,0x007e,0x007e,0x0000,0x0000,0x0000
gfx_sizenesw_outline dw 0x0000,0x0000,0x00ff,0x00ff,0x00ff,0x00ff,0x00ff,0x01ff,0x03ff,0x7fff,0x7fe0,0x7fc0,0x7f80,0x7f80,0x7f80,0x7f80,0x7f80,0x0000,0x0000
gfx_sizenesw_mask dw 0x0000,0x0000,0x0000,0x007e,0x007e,0x001e,0x003e,0x0076,0x00e6,0x01c0,0x3380,0x3700,0x3e00,0x3c00,0x3f00,0x3f00,0x0000,0x0000,0x0000
