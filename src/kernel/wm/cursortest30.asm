; Stage 30 Fix 4: check actual pointer selection and VESA publication.
; Runs after frame selftest; uses the same two restored desktop fixtures.
wm_cursor_selftest:
 pushad
 push dword [gfx_cursor_x]
 push dword [gfx_cursor_y]
 mov esi,wm_cursor_cases
.case:
 mov eax,[esi]
 mov [gfx_cursor_x],eax
 mov eax,[esi+4]
 mov [gfx_cursor_y],eax
 call wm_cursor_update
 mov al,[esi+8]
 cmp [gfx_cursor_shape],al
 jne .bad
 add esi,12
 cmp esi,wm_cursor_cases_end
 jb .case
 ; Publish a centered horizontal arrow at the left resize border.
 mov dword [gfx_cursor_x],251
 mov dword [gfx_cursor_y],330
 call wm_cursor_update
 cmp byte [gfx_cursor_shape],CUR_SIZEWE
 jne .bad
 call comp_present_cursor
 mov eax,251
 mov ebx,330
 call gfx_getpixel
 jc .bad
 cmp eax,CUR_COLOR
 jne .bad
 ; Switch to arrow outside windows; old hotspot must match clean desktop.
 mov dword [gfx_cursor_x],10
 mov dword [gfx_cursor_y],10
 call wm_cursor_update
 cmp byte [gfx_cursor_shape],CUR_ARROW
 jne .bad
 call comp_present_cursor
 mov eax,251
 mov ebx,330
 call gfx_getpixel
 jc .bad
 cmp ax,[COMP_DESK+330*1600+251*2]
 jne .bad
 cmp dword [comp_changed],CUR_H*2
 ja .bad
 ; New vertical extent must be drawn and erased, including the extra rows.
 mov dword [gfx_cursor_x],460
 mov dword [gfx_cursor_y],181
 call wm_cursor_update
 cmp byte [gfx_cursor_shape],CUR_SIZENS
 jne .bad
 call comp_present_cursor
 cmp dword [gfx_cursor_draw_h],22
 jne .bad
 mov eax,460
 mov ebx,192
 call gfx_getpixel
 jc .bad
 test eax,eax
 jnz .bad
 mov dword [gfx_cursor_x],10
 mov dword [gfx_cursor_y],10
 call wm_cursor_update
 call comp_present_cursor
 mov eax,460
 mov ebx,192
 call gfx_getpixel
 jc .bad
 cmp ax,[COMP_DESK+192*1600+460*2]
 jne .bad
 ; Exercise clipping at screen origin with a centered diagonal shape.
 mov byte [gfx_cursor_shape],CUR_SIZENWSE
 mov dword [gfx_cursor_x],0
 mov dword [gfx_cursor_y],0
 call comp_present_cursor
 cmp dword [gfx_cursor_draw_x],-CUR_HOT_X
 jne .bad
 cmp dword [gfx_cursor_draw_y],-CUR_HOT_Y
 jne .bad
 xor eax,eax
 xor ebx,ebx
 call gfx_getpixel
 jc .bad
 cmp eax,CUR_COLOR
 jne .bad
 pop dword [gfx_cursor_y]
 pop dword [gfx_cursor_x]
 call wm_cursor_update
 call comp_present_cursor
 mov byte [comp_cursor_dirty],0
 mov esi,wm_cursor_ok
 call debug_string
 popad
 clc
 ret
.bad:
 add esp,8
 mov esi,wm_cursor_error
 call debug_string
 popad
 stc
 ret
align 4

wm_cursor_cases:
 dd 251,330,CUR_SIZEWE
 dd 668,330,CUR_SIZEWE
 dd 460,181,CUR_SIZENS
 dd 460,478,CUR_SIZENS
 dd 251,181,CUR_SIZENWSE
 dd 668,181,CUR_SIZENESW
 dd 251,478,CUR_SIZENESW
 dd 668,478,CUR_SIZENWSE
 dd 665,184,CUR_ARROW ; close button overlaps top/right grip
 dd 400,300,CUR_ARROW ; client area
 dd 10,10,CUR_ARROW
 dd 250,580,CUR_ARROW ; taskbar

wm_cursor_cases_end:
wm_cursor_ok db 'WM CURSOR SELFTEST OK',10,0
wm_cursor_error db 'WM CURSOR SELFTEST ERROR',10,0
