; 8x12 software cursor, save/restore exact underlying pixels.
; Only idle consumer touches live surface after demo; no IRQ drawing.
gfx_cursor_show:
 pushad
 cmp byte [gfx_cursor_visible],0
 jne .done
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call gfx_address
 jc .done
 mov esi,gfx_cursor_saved
 mov ecx,12
.row:
 push edi
 push ecx
 mov ecx,8
.save:
 mov ax,[edi]
 mov [esi],ax
 add esi,2
 add edi,2
 loop .save
 pop ecx
 pop edi
 add edi,[gfx_pitch]
 loop .row
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 xor esi,esi
.drawrow:
 push eax
 movzx edi,byte [gfx_cursor_mask+esi]
 mov ecx,8
.draw:
 test edi,128
 jz .skip
 mov dx,0xffff
 call gfx_setpixel
.skip:
 shl edi,1
 inc eax
 loop .draw
 pop eax
 inc ebx
 inc esi
 cmp esi,12
 jb .drawrow
 mov byte [gfx_cursor_visible],1
.done:
 popad
 ret
gfx_cursor_hide:
 pushad
 cmp byte [gfx_cursor_visible],1
 jne .done
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 mov ecx,8
 mov esi,12
 mov ebp,gfx_cursor_saved
 call gfx_bitblt
 mov byte [gfx_cursor_visible],0
.done:
 popad
 ret
; EDI points to input mouse event. Clamp cursor to surface.
gfx_mouse_event:
 pushad
 cmp byte [gfx_active],1
 jne .done
 mov ebp,[gfx_cursor_x]
 mov esi,[gfx_cursor_y]
 call gfx_cursor_hide
 mov eax,[gfx_cursor_x]
 add eax,[edi+4]
 jns .xpos
 xor eax,eax
.xpos:
 mov ebx,[gfx_width]
 sub ebx,8
 cmp eax,ebx
 jbe .xok
 mov eax,ebx
.xok:
 mov [gfx_cursor_x],eax
 mov eax,[gfx_cursor_y]
 add eax,[edi+8]
 jns .ypos
 xor eax,eax
.ypos:
 mov ebx,[gfx_height]
 sub ebx,12
 cmp eax,ebx
 jbe .yok
 mov eax,ebx
.yok:
 mov [gfx_cursor_y],eax
 call gfx_cursor_show
 cmp ebp,[gfx_cursor_x]
 jne .moved
 cmp esi,[gfx_cursor_y]
 je .done
.moved:
 cmp byte [gfx_mouse_seen],0
 jne .done
 mov byte [gfx_mouse_seen],1
 mov esi,gfx_mouse_ok
 call debug_string
.done:
 popad
 ret
gfx_cursor_x dd 0
gfx_cursor_y dd 0
gfx_cursor_visible db 0
gfx_active db 0
gfx_mouse_seen db 0
gfx_cursor_mask db 0x80,0xc0,0xe0,0xf0,0xf8,0xfc,0xfe,0xf0,0xd8,0x98,0x0c,0x0c
gfx_cursor_saved times 96 dw 0
gfx_mouse_ok db 'GFX CURSOR MOVE OK',10,0
