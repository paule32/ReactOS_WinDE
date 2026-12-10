%if STAGE >= 28
CUR_W equ 15
CUR_H equ 19
CUR_COLOR equ 0x9e66 ; RGB565 yellow-green (#9ACD32)
%else
CUR_W equ 8
CUR_H equ 12
CUR_COLOR equ 0xffff
%endif
; Software cursor (15x19 from Stage 28), save/restore underlying pixels.
; Only idle consumer touches live surface after demo; no IRQ drawing.
gfx_cursor_show:
 pushad
 cmp byte [gfx_cursor_visible],0
 jne .done
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
%if STAGE >= 28
 mov [gfx_cursor_draw_x],eax
 mov [gfx_cursor_draw_y],ebx
%endif
 call gfx_address
 jc .done
 mov esi,gfx_cursor_saved
 mov ecx,CUR_H
.row:
 push edi
 push ecx
 mov ecx,CUR_W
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
%if STAGE >= 28
 movzx edi,word [gfx_cursor_outline+esi*2]
 movzx ebp,word [gfx_cursor_mask+esi*2]
 mov ecx,CUR_W
.draw:
 test edi,16384
 jz .skip
 xor edx,edx
 test ebp,16384
 jz .pixel
 mov dx,CUR_COLOR
.pixel:
 call gfx_setpixel
.skip:
 shl ebp,1
%else
 movzx edi,byte [gfx_cursor_mask+esi]
 mov ecx,CUR_W
.draw:
 test edi,128
 jz .skip
 mov dx,CUR_COLOR
 call gfx_setpixel
.skip:
%endif
 shl edi,1
 inc eax
 loop .draw
 pop eax
 inc ebx
 inc esi
 cmp esi,CUR_H
 jb .drawrow
 mov byte [gfx_cursor_visible],1
.done:
 popad
 ret

gfx_cursor_hide:
 pushad
 cmp byte [gfx_cursor_visible],1
 jne .done
%if STAGE >= 28
 mov eax,[gfx_cursor_draw_x]
 mov ebx,[gfx_cursor_draw_y]
%else
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
%endif
 mov ecx,CUR_W
 mov esi,CUR_H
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
%if STAGE < 28
 call gfx_cursor_hide
%endif
 mov eax,[gfx_cursor_x]
 add eax,[edi+4]
 jns .xpos
 xor eax,eax
.xpos:
 mov ebx,[gfx_width]
%if STAGE >= 30
 cmp byte [comp_ready],1
 jne .legacy_x
 dec ebx
 jmp .clamp_x
.legacy_x:
%endif
 sub ebx,CUR_W
%if STAGE >= 30
.clamp_x:
%endif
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
%if STAGE >= 30
 cmp byte [comp_ready],1
 jne .legacy_y
 dec ebx
 jmp .clamp_y
.legacy_y:
%endif
 sub ebx,CUR_H
%if STAGE >= 30
.clamp_y:
%endif
 cmp eax,ebx
 jbe .yok
 mov eax,ebx
.yok:
 mov [gfx_cursor_y],eax
%if STAGE < 28
 call gfx_cursor_show
%endif
 cmp ebp,[gfx_cursor_x]
 jne .moved
 cmp esi,[gfx_cursor_y]
 je .done
.moved:
%if STAGE >= 28
 mov byte [comp_cursor_dirty],1
%endif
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
%if STAGE >= 28
gfx_cursor_draw_x dd 0
gfx_cursor_draw_y dd 0
%endif
gfx_cursor_visible db 0
gfx_active db 0
gfx_mouse_seen db 0
%if STAGE >= 28
gfx_cursor_outline dw 0x7000,0x7800,0x7c00,0x7e00,0x7f00,0x7f80,0x7fc0,0x7fe0,0x7ff0,0x7ff8,0x7ffc,0x7ffe,0x7fff,0x7fff,0x7fff,0x7ff8,0x79f8,0x71f8,0xe0
gfx_cursor_mask dw 0x0,0x2000,0x3000,0x3800,0x3c00,0x3e00,0x3f00,0x3f80,0x3fc0,0x3fe0,0x3ff0,0x3ff8,0x3ffc,0x3ffe,0x3de0,0x30e0,0x20f0,0x40,0x0
%else
gfx_cursor_mask db 0x80,0xc0,0xe0,0xf0,0xf8,0xfc,0xfe,0xf0,0xd8,0x98,0x0c,0x0c
%endif
gfx_cursor_saved times CUR_W*CUR_H dw 0
gfx_mouse_ok db 'GFX CURSOR MOVE OK',10,0
