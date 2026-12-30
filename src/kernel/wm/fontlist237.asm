; Ring-3 Font Viewer list presentation. The snapshot is validated by
; boot_panel159. No directory access or font loading in the compositor.
FONT_TOP237 equ 15656
FONT_TOTAL237 equ FONT_TOP237+4
FONT_ROWS237 equ FONT_TOP237+8
FONT_VISIBLE237 equ FONT_TOP237+12
FONT_Y237 equ 50
FONT_ROW237 equ 18
; 804 panel + 4096 glyph mask + 4 ready + 3*32*112 samples = 15656.

font_list_draw237:
 pushad
 cmp dword [gfx_width],60
 jb .done
 cmp dword [gfx_height],92
 jb .done
 mov eax,8
 mov ebx,FONT_Y237-2
 mov ecx,[gfx_width]
 sub ecx,16
 mov esi,[edi+FONT_ROWS237]
 imul esi,FONT_ROW237
 add esi,4
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 xor ebp,ebp
.row:
 cmp ebp,[edi+FONT_VISIBLE237]
 jae .bar
 mov eax,10
 imul ebx,ebp,FONT_ROW237
 add ebx,FONT_Y237
 mov ecx,[gfx_width]
 sub ecx,32
 mov esi,FONT_ROW237
 mov dx,WIN95_HIGHLIGHT
 cmp ebp,[edi+PN_SELECTED]
 jne .fill
 mov dx,WIN95_ACTIVE_TITLE
.fill: call gfx_fillrect
 mov eax,12
 inc ebx
 mov edx,SM_ICON_FONT
 mov ecx,1
 call sm_icon155
 mov eax,32
 imul esi,ebp,48
 lea esi,[edi+PN_LINES+esi]
 mov ecx,[gfx_width]
 sub ecx,24
 xor edx,edx
 cmp ebp,[edi+PN_SELECTED]
 jne .text
 mov dx,WIN95_HIGHLIGHT
.text: call ui_menu_normal
 inc ebp
 jmp .row
.bar:
 mov eax,[gfx_width]
 sub eax,22
 mov ebx,FONT_Y237
 mov ecx,[edi+FONT_ROWS237]
 imul esi,ecx,FONT_ROW237
 mov ebp,[edi+FONT_TOTAL237]
 mov edx,[edi+FONT_TOP237]
 call vbar_draw166
.done: popad
 ret

; EDI snapshot -> EAX thumb length, ECX travel, EDX offset, CF if no scroll.
font_geom237:
 mov eax,[edi+FONT_ROWS237]
 mov ecx,eax
 imul eax,FONT_ROW237
 mov ebx,[edi+FONT_TOTAL237]
 mov edx,[edi+FONT_TOP237]
 call ed_scroll_geometry162
 ret

; EBP handle, EDX new top. Send the scroll to the Ring-3 list model.
font_set_top237:
 mov eax,2
 mov ecx,30
 call panel_call159
 call panel_changed159
 ret

; EBP handle, EDI snapshot, ESI local X, EBX local Y.
font_click237:
 pushad
 cmp esi,10
 jb .done
 sub ebx,FONT_Y237
 js .done
 mov eax,[edi+FONT_ROWS237]
 imul eax,FONT_ROW237
 cmp ebx,eax
 jae .done
 push edi
 mov eax,ebp
 call wm_get
 jc .invalid
 mov eax,[edi+WM_W]
 pop edi
 sub eax,22
 cmp esi,eax
 jb .row
 add eax,14
 cmp esi,eax
 jae .done
 ; Scrollbar: arrows, page track, or captured thumb.
 mov eax,[edi+FONT_TOTAL237]
 cmp eax,[edi+FONT_ROWS237]
 jbe .done
 cmp ebx,14
 jb .up
 mov eax,[edi+FONT_ROWS237]
 imul eax,FONT_ROW237
 sub eax,14
 cmp ebx,eax
 jae .down
 sub ebx,14
 push ebx
 call font_geom237
 pop ebx
 jc .done
 cmp ebx,edx
 jb .page_up
 add eax,edx
 cmp ebx,eax
 jae .page_down
 sub ebx,edx
 mov [font_grab237],ebx
 mov [font_capture237],ebp
 jmp .done
.up: mov edx,[edi+FONT_TOP237]
 test edx,edx
 jz .done
 dec edx
 jmp .send
.down: mov edx,[edi+FONT_TOP237]
 inc edx
 jmp .send
.page_up:
 mov edx,[edi+FONT_TOP237]
 sub edx,[edi+FONT_ROWS237]
 jns .send
 xor edx,edx
 jmp .send
.page_down:
 mov edx,[edi+FONT_TOP237]
 add edx,[edi+FONT_ROWS237]
.send: call font_set_top237
 jmp .done
.row:
 mov eax,ebx
 xor edx,edx
 mov ecx,FONT_ROW237
 div ecx
 cmp eax,[edi+FONT_VISIBLE237]
 jae .done
 lea ecx,[eax+10]
 mov edx,[timer_ticks]
 mov eax,2
 call panel_call159
 call panel_changed159
 jmp .done
.invalid: pop edi
.done: popad
 ret

; Thumb drag remains captured even outside the list. Release applies final
; delta and consumes the up event, preventing accidental other clicks.
font_capture_event237:
 pushad
 mov ebp,[font_capture237]
 test ebp,ebp
 jz .pass
 mov eax,ebp
 call sh_visible
 jc .clear
 cmp byte [sm_window_kind155+ebp-1],8
 jne .clear
 mov esi,[gfx_cursor_y]
 sub esi,[edi+WM_Y]
 sub esi,FONT_Y237+14
 sub esi,[font_grab237]
 push edi
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 call panel_call159
 pop edi
 test eax,eax
 jz .clear
 mov edi,eax
 cmp dword [edi+PN_MODE],0
 jne .clear
 call font_geom237
 jc .clear
 test ecx,ecx
 jz .clear
 test esi,esi
 jns .nonnegative
 xor esi,esi
.nonnegative:
 cmp esi,ecx
 jbe .inside
 mov esi,ecx
.inside:
 mov eax,[edi+FONT_TOTAL237]
 sub eax,[edi+FONT_ROWS237]
 mul esi
 mov esi,ecx
 shr esi,1
 add eax,esi
 adc edx,0
 div ecx
 cmp eax,[edi+FONT_TOP237]
 je .release
 mov edx,eax
 call font_set_top237
.release:
 mov edi,[esp] ; saved input event pointer from PUSHAD
 test dword [edi+12],1
 jnz .used
.clear:
 mov dword [font_capture237],0
 mov dword [wm_button],0
.used: popad
 stc
 ret
.pass: popad
 clc
 ret

; EAX window handle, EBP signed wheel notches. Do not steal focus.
font_wheel237:
 pushad
 cmp byte [sm_window_kind155+eax-1],8
 jne .pass
 mov esi,ebp
 mov ebp,eax
 call sh_visible
 jc .pass
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 cmp eax,8
 jb .pass
 mov ecx,[edi+WM_W]
 sub ecx,8
 cmp eax,ecx
 jae .pass
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 sub ebx,FONT_Y237
 js .pass
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 call panel_call159
 test eax,eax
 jz .pass
 mov edi,eax
 cmp dword [edi+PN_MODE],0
 jne .pass
 mov eax,[edi+FONT_ROWS237]
 imul eax,FONT_ROW237
 cmp ebx,eax
 jae .pass
 imul esi,3
 mov edx,[edi+FONT_TOP237]
 sub edx,esi
 jns .send
 xor edx,edx
.send: call font_set_top237
 popad
 stc
 ret
.pass: popad
 clc
 ret

; A scroll/keyboard navigation that keeps list mode can update only the
; list rectangle. Opening a preview or changing geometry uses normal paint.
font_changed237:
 pushad
 mov byte [comp_valid+ebp-1],0
 cmp dword [eax+PN_MODE],0
 jne .full
 cmp dword [panel_req159],2
 jne .key
 cmp dword [panel_req159+8],30
 jne .full
 jmp .candidate
.key:
 cmp dword [panel_req159],3
 jne .full
 mov ecx,[panel_req159+12]
 cmp ecx,0x47
 je .candidate
 cmp ecx,0x48
 je .candidate
 cmp ecx,0x49
 je .candidate
 cmp ecx,0x4f
 je .candidate
 cmp ecx,0x50
 je .candidate
 cmp ecx,0x51
 jne .full
.candidate:
 cmp ebp,[wm_focus]
 jne .full
 call ed_safe161
 jc .full
 cmp dword [ed_owner158],0
 jne .full
 cmp byte [comp_dirty],0
 je .new
 cmp byte [comp_dirty],11
 jne .full
 cmp ebp,[font_owner237]
 jne .full
 jmp .done
.new: mov [font_owner237],ebp
 mov byte [comp_dirty],11
 jmp .done
.full: mov byte [comp_dirty],1
.done: popad
 ret

font_fast237:
 pushad
 call ed_safe161
 jc .full
 cmp dword [ed_owner158],0
 jne .full
 mov ebp,[font_owner237]
 cmp ebp,[wm_focus]
 jne .full
 mov eax,ebp
 call sh_visible
 jc .full
 cmp byte [sm_window_kind155+ebp-1],8
 jne .full
 cmp dword [edi+WM_W],60
 jb .full
 cmp dword [edi+WM_H],92
 jb .full
 mov eax,[edi+WM_X]
 add eax,[edi+WM_W]
 cmp eax,[comp_width259]
 ja .full
 mov eax,[edi+WM_Y]
 add eax,[edi+WM_H]
 cmp eax,[comp_work_h352]
 ja .full
 push edi
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 call panel_call159
 pop edi
 test eax,eax
 jz .full
 cmp dword [eax+PN_MODE],0
 jne .full
 mov esi,eax
 mov eax,[edi+WM_Y]
 add eax,FONT_Y237-2
 mov [comp_move_y0],eax
 mov ecx,[esi+FONT_ROWS237]
 imul ecx,FONT_ROW237
 lea eax,[eax+ecx+4]
 mov [comp_move_y1],eax
 ; Draw into software backbuffer in window-local coordinates. Only list
 ; and scrollbar pixels are touched; compositor publishes changed spans.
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
 mov edi,esi
 call font_list_draw237
 call comp_target
 call wm_cursor_update
 mov byte [comp_only_cursor],2
 call comp_publish
 inc dword [font_fast_frames237]
 popad
 ret
.full:
 popad
 jmp wm_paint
align 4
font_capture237 dd 0
font_grab237 dd 0
font_owner237 dd 0
font_fast_frames237 dd 0
