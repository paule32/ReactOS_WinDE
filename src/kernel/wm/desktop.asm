; Private desktop renderer, cursor hidden for all redraws.
wm_draw_one:
 pushad
%if STAGE >= 28
 call sh_visible
%else
 call wm_get
%endif
 jc .done
 mov ebp,eax
 mov eax,[edi+WM_X]
 mov ebx,[edi+WM_Y]
 mov ecx,[edi+WM_W]
 mov esi,[edi+WM_H]
 mov dx,0xffff
 call gfx_fillrect
 mov dx,0x4208
 call gfx_rectangle
 mov esi,22
 mov dx,0x8410
 cmp ebp,[wm_focus]
 jne .bar
 mov dx,0x001f
.bar: call gfx_fillrect
 add eax,8
 add ebx,7
 mov esi,[edi+WM_TITLE]
 mov dx,0xffff
 call gfx_textout
 mov eax,[edi+WM_X]
 add eax,[edi+WM_W]
 sub eax,18
 mov ebx,[edi+WM_Y]
 add ebx,4
 mov ecx,14
 mov esi,14
 mov dx,0xffff
 call gfx_fillrect
 add eax,4
 add ebx,3
 mov esi,wm_close_text
 xor edx,edx
 call gfx_textout
 mov eax,[edi+WM_X]
 add eax,12
 mov ebx,[edi+WM_Y]
 add ebx,36
 mov esi,wm_body
 call gfx_textout
%if STAGE >= 27
 cmp ebp,2
 jne .done
 call dlg_draw
%endif
.done: popad
 ret
wm_paint:
 pushad
 cmp byte [gfx_active],1
 jne .done
 call gfx_cursor_hide
%if STAGE >= 28
 call sh_background
%else
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov dx,0xc71f
 call gfx_fillrect
%endif
 mov eax,[wm_focus]
 test eax,eax
 jz .cursor
 xor eax,3
 call wm_draw_one
 mov eax,[wm_focus]
 call wm_draw_one
.cursor:
%if STAGE >= 28
 call sh_paint
%endif
 call gfx_cursor_show
.done: popad
 ret
; EDI input event; mouse already moved by gfx_mouse_event.
wm_input:
 pushad
 cmp byte [gfx_active],1
 jne .done
 cmp dword [edi],2
 jne .key
 mov eax,[edi+12]
 and eax,1
 mov edx,[wm_button]
 mov [wm_button],eax
 test eax,eax
 jz .release
 test edx,edx
 jnz .drag
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 %if STAGE >= 28
 call sh_click
 jc .redraw
%endif
 call wm_hit
 test eax,eax
 jz .done
 mov [wm_focus],eax
 call wm_get
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,22
%if STAGE >= 27
 jb .title
 cmp eax,2
 jne .redraw
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call dlg_hit
 test eax,eax
 jz .redraw
 call dlg_post
 call dlg_dispatch
 jmp .redraw
.title:
%else
 jae .redraw
%endif
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov edx,[edi+WM_W]
 sub edx,18
 cmp ecx,edx
 jb .capture
 call wm_destroy
 jmp .redraw
.capture:
 mov [wm_drag],eax
 mov [wm_dx],ecx
 mov [wm_dy],ebx
 jmp .redraw
.drag:
 mov eax,[wm_drag]
 test eax,eax
 jz .done
 mov ebx,[gfx_cursor_x]
 sub ebx,[wm_dx]
 jns .x
 xor ebx,ebx
.x: mov ecx,[gfx_cursor_y]
 sub ecx,[wm_dy]
 jns .y
 xor ecx,ecx
.y: call wm_get
 jc .release
 mov edx,800
 sub edx,[edi+WM_W]
 cmp ebx,edx
 jbe .xok
 mov ebx,edx
.xok: mov edx,600
 sub edx,[edi+WM_H]
 cmp ecx,edx
 jbe .yok
 mov ecx,edx
.yok: call wm_move
 jmp .redraw
.release: mov dword [wm_drag],0
 jmp .done
.key:
 cmp dword [edi],1
 jne .done
 cmp dword [edi+8],9
 jne .done
 mov eax,[wm_focus]
 test eax,eax
 jz .done
 xor eax,3
%if STAGE >= 28
 call sh_visible
%else
 call wm_get
%endif
 jc .done
 mov [wm_focus],eax
.redraw: call wm_paint
.done: popad
 ret
wm_button dd 0
wm_drag dd 0
wm_dx dd 0
wm_dy dd 0
wm_close_text db 'X',0
wm_body db 'HELLO FROM USER32!',0
