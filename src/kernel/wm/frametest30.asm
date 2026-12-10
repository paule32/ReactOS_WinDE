; Guest integration test: actual wm_input dispatch with synthetic mouse events.
; Only after original compositor tests; restores the two fixture rectangles.
wm_frame_selftest:
 pushad
 push dword [gfx_cursor_x]
 push dword [gfx_cursor_y]
 mov esi,wm_frame_cases
.case:
 ; Reposition pointer, press, check captured edge, drag and release.
 mov eax,[esi]
 mov [gfx_cursor_x],eax
 mov eax,[esi+4]
 mov [gfx_cursor_y],eax
 call wm_frame_test_down
 mov eax,[esi+8]
 cmp [wm_resize_edges],eax
 jne .bad
 cmp dword [wm_resize_id],2
 jne .bad
 add dword [gfx_cursor_x],12
 add dword [gfx_cursor_y],10
 call wm_frame_test_down
 mov edi,wm_windows+WM_SIZE
 mov eax,[esi+12]
 cmp [edi+WM_X],eax
 jne .bad
 mov eax,[esi+16]
 cmp [edi+WM_Y],eax
 jne .bad
 mov eax,[esi+20]
 cmp [edi+WM_W],eax
 jne .bad
 mov eax,[esi+24]
 cmp [edi+WM_H],eax
 jne .bad
 call wm_frame_test_up
 cmp dword [wm_resize_id],0
 jne .bad
 mov dword [edi+WM_X],250
 mov dword [edi+WM_Y],180
 mov dword [edi+WM_W],420
 mov dword [edi+WM_H],300
 add esi,28
 cmp esi,wm_frame_cases_end
 jb .case
 ; The caption minimizes and the taskbar restores the same window.
 mov dword [gfx_cursor_x],622
 mov dword [gfx_cursor_y],190
 call wm_frame_test_click
 mov eax,2
 call sh_visible
 jnc .bad
 cmp dword [wm_focus],1
 jne .bad
 mov dword [gfx_cursor_x],260
 mov dword [gfx_cursor_y],580
 call wm_frame_test_click
 mov eax,2
 call sh_visible
 jc .bad
 ; Maximize with real caption hit-test and paint the full work area.
 mov dword [gfx_cursor_x],640
 mov dword [gfx_cursor_y],190
 call wm_frame_test_click
 mov eax,2
 call wm_is_maximized
 jnc .bad
 cmp dword [edi+WM_X],0
 jne .bad
 cmp dword [edi+WM_Y],0
 jne .bad
 cmp dword [edi+WM_W],800
 jne .bad
 cmp dword [edi+WM_H],SH_BAR
 jne .bad
 mov word [COMP_BIG_WIN2+800*566*2],0xa55a
 call wm_paint
 cmp word [COMP_BIG_WIN2+800*566*2],0xa55a
 jne .bad
 cmp word [COMP_DESK+566*1600+799*2],WIN95_HIGHLIGHT
 jne .bad
 ; Minimize while maximized, restore from taskbar, then restore geometry.
 mov dword [gfx_cursor_x],752
 mov dword [gfx_cursor_y],10
 call wm_frame_test_click
 mov eax,2
 call sh_visible
 jnc .bad
 mov dword [gfx_cursor_x],260
 mov dword [gfx_cursor_y],580
 call wm_frame_test_click
 mov eax,2
 call wm_is_maximized
 jnc .bad
 mov dword [gfx_cursor_x],770
 mov dword [gfx_cursor_y],10
 call wm_frame_test_click
 mov eax,2
 call wm_get
 jc .bad
 call wm_is_maximized
 jc .bad
 cmp dword [edi+WM_X],250
 jne .bad
 cmp dword [edi+WM_Y],180
 jne .bad
 cmp dword [edi+WM_W],420
 jne .bad
 cmp dword [edi+WM_H],300
 jne .bad
 ; Check the other window's expanded surface as well.
 mov eax,1
 call sh_activate
 call wm_toggle_max
 mov word [COMP_WIN1+800*566*2],0xa55a
 call wm_paint
 cmp word [COMP_WIN1+800*566*2],0xa55a
 jne .bad
 mov eax,1
 call wm_toggle_max
 mov eax,2
 call sh_activate
 pop dword [gfx_cursor_y]
 pop dword [gfx_cursor_x]
 call wm_paint
 mov byte [comp_dirty],0
 mov esi,wm_frame_ok
 call debug_string
 popad
 clc
 ret
.bad:
 add esp,8
 mov esi,wm_frame_error
 call debug_string
 popad
 stc
 ret

wm_frame_test_click:
 call wm_frame_test_down
 jmp wm_frame_test_up

wm_frame_test_down:
 push edi
 mov edi,wm_frame_test_event
 mov dword [edi+12],1
 call wm_input
 pop edi
 ret

wm_frame_test_up:
 push edi
 mov edi,wm_frame_test_event
 mov dword [edi+12],0
 call wm_input
 pop edi
 ret
align 4
wm_frame_test_event dd 2,0,0,0
; absolute press X,Y; edge bits; expected X,Y,W,H after dx=12,dy=10
wm_frame_cases:
 dd 251,330,1,262,180,408,300
 dd 668,330,2,250,180,432,300
 dd 460,181,4,250,190,420,290
 dd 460,478,8,250,180,420,310
 dd 251,181,5,262,190,408,290
 dd 668,181,6,250,190,432,290
 dd 251,478,9,262,180,408,310
 dd 668,478,10,250,180,432,310

wm_frame_cases_end:
wm_frame_ok db 'WM FRAME SELFTEST OK',10,0
wm_frame_error db 'WM FRAME SELFTEST ERROR',10,0
