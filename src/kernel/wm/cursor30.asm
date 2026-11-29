; Stage 30 Fix 3: cursor feedback for the actual non-client resize hit test.
; All routines run in the idle/boot consumer, not in an IRQ handler.
CUR_ARROW equ 0
CUR_SIZEWE equ 1
CUR_SIZENS equ 2
CUR_SIZENWSE equ 3
CUR_SIZENESW equ 4
CUR_HOT_X equ 7
CUR_HOT_Y equ 9
; Fix 4: stretch the straight resize cursors along their own axis.
CUR_SIZEWE_W equ 18
CUR_SIZENS_H equ 21
CUR_SIZEWE_HOT_X equ 8 ; even width: left of the two central columns
CUR_SIZENS_HOT_Y equ 10

; Determine the cursor from the topmost visible window or active capture.
; Logical mouse coordinates remain the hotspot (never the bitmap origin).
wm_cursor_update:
 pushad
 xor esi,esi
 cmp byte [gfx_active],1
 jne .apply
 cmp byte [comp_ready],1
 jne .apply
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
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 cmp ebx,SH_BAR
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
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 mov dword [gfx_cursor_height],CUR_H
 cmp byte [gfx_cursor_shape],CUR_ARROW
 je .save
 cmp byte [gfx_cursor_shape],CUR_SIZENESW
 ja .save
 sub eax,CUR_HOT_X
 sub ebx,CUR_HOT_Y
 cmp byte [gfx_cursor_shape],CUR_SIZEWE
 jne .check_vertical
 sub eax,CUR_SIZEWE_HOT_X-CUR_HOT_X
 jmp .save
.check_vertical:
 cmp byte [gfx_cursor_shape],CUR_SIZENS
 jne .save
 sub ebx,CUR_SIZENS_HOT_Y-CUR_HOT_Y
 mov dword [gfx_cursor_height],CUR_SIZENS_H
.save:
 mov [gfx_cursor_origin_x],eax
 mov [gfx_cursor_origin_y],ebx
 pop ebx
 pop eax
 ret

; EAX bitmap row, EDI clean 800-pixel scratch row.
; The caller selects visible rows. Clip signed X before each write, even
; when the centered hotspot makes the bitmap origin negative.
gfx_cursor_overlay_row:
 pushad
 cmp eax,[gfx_cursor_height]
 jae .done
 movzx edx,byte [gfx_cursor_shape]
 cmp edx,CUR_SIZENESW
 jbe .valid
 xor edx,edx
.valid:
 ; Only the 18-pixel horizontal shape needs 32-bit mask rows.
 cmp edx,CUR_SIZEWE
 mov ecx,[gfx_cursor_outlines+edx*4]
 mov edx,[gfx_cursor_interiors+edx*4]
 jne .word_rows
 mov ecx,[ecx+eax*4]
 mov eax,[edx+eax*4]
 mov ebp,CUR_SIZEWE_W-1
 jmp .start
.word_rows:
 movzx ecx,word [ecx+eax*2]
 movzx eax,word [edx+eax*2]
 mov ebp,CUR_W-1
.start:
 mov esi,[gfx_cursor_origin_x]
.pixel:
 cmp esi,800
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
gfx_cursor_height dd CUR_H
gfx_cursor_draw_h dd CUR_H
gfx_cursor_shape db CUR_ARROW
align 4
gfx_cursor_outlines dd gfx_cursor_outline,gfx_sizewe_outline,gfx_sizens_outline,gfx_sizenwse_outline,gfx_sizenesw_outline
gfx_cursor_interiors dd gfx_cursor_mask,gfx_sizewe_mask,gfx_sizens_mask,gfx_sizenwse_mask,gfx_sizenesw_mask
gfx_sizewe_outline dd 0x00000,0x00000,0x00000,0x00000,0x03870,0x07878,0x0f87c,0x3ffff,0x3ffff,0x3ffff,0x3ffff,0x3ffff,0x0f87c,0x07878,0x03870,0x00000,0x00000,0x00000,0x00000
gfx_sizewe_mask dd 0x00000,0x00000,0x00000,0x00000,0x00000,0x01020,0x03030,0x07038,0x1fffe,0x1fffe,0x1fffe,0x07038,0x03030,0x01020,0x00000,0x00000,0x00000,0x00000,0x00000
gfx_sizens_outline dw 0x03e0,0x03e0,0x07f0,0x0ff8,0x1ffc,0x1ffc,0x1ffc,0x03e0,0x03e0,0x03e0,0x03e0,0x03e0,0x03e0,0x03e0,0x1ffc,0x1ffc,0x1ffc,0x0ff8,0x07f0,0x03e0,0x03e0
gfx_sizens_mask dw 0x0000,0x01c0,0x01c0,0x03e0,0x07f0,0x0ff8,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x0ff8,0x07f0,0x03e0,0x01c0,0x01c0,0x0000
gfx_sizenwse_outline dw 0x0000,0x0000,0x7f80,0x7f80,0x7f80,0x7f80,0x7f80,0x7fc0,0x7fe0,0x7fff,0x03ff,0x01ff,0x00ff,0x00ff,0x00ff,0x00ff,0x00ff,0x0000,0x0000
gfx_sizenwse_mask dw 0x0000,0x0000,0x0000,0x3f00,0x3f00,0x3c00,0x3e00,0x3700,0x3380,0x01c0,0x00e6,0x0076,0x003e,0x001e,0x007e,0x007e,0x0000,0x0000,0x0000
gfx_sizenesw_outline dw 0x0000,0x0000,0x00ff,0x00ff,0x00ff,0x00ff,0x00ff,0x01ff,0x03ff,0x7fff,0x7fe0,0x7fc0,0x7f80,0x7f80,0x7f80,0x7f80,0x7f80,0x0000,0x0000
gfx_sizenesw_mask dw 0x0000,0x0000,0x0000,0x007e,0x007e,0x001e,0x003e,0x0076,0x00e6,0x01c0,0x3380,0x3700,0x3e00,0x3c00,0x3f00,0x3f00,0x0000,0x0000,0x0000
