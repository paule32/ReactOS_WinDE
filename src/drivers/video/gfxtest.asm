; Test on padded RAM surface even in text mode; actual VESA readback in graphics.
gfx_selftest:
 pushad
 mov dword [gfx_base],gfx_test_surface
 mov dword [gfx_width],8
 mov dword [gfx_height],8
 mov dword [gfx_pitch],20
 mov edi,gfx_test_surface
 mov ecx,80
 mov ax,0xaaaa
 cld
 rep stosw
 xor eax,eax
 xor ebx,ebx
 mov ecx,8
 mov esi,8
 xor edx,edx
 call gfx_fillrect
 cmp word [gfx_test_surface+16],0xaaaa
 jne .bad
 mov eax,7
 mov ebx,7
 mov dx,0xf800
 call gfx_setpixel
 call gfx_getpixel
 jc .bad
 cmp eax,0xf800
 jne .bad
 mov eax,8
 call gfx_setpixel
 call gfx_getpixel
 jnc .bad
 mov eax,-1
 call gfx_getpixel
 jnc .bad
 xor eax,eax
 xor ebx,ebx
 mov ecx,7
 mov esi,7
 mov dx,0x07e0
 call gfx_line
 cmp word [gfx_test_surface+3*20+6],0x07e0
 jne .bad
 mov eax,1
 mov ebx,1
 mov ecx,3
 mov esi,3
 mov dx,0x001f
 call gfx_rectangle
 cmp word [gfx_test_surface+20+2],0x001f
 jne .bad
 cmp word [gfx_test_surface+2*20+4],0x07e0
 jne .bad
 mov eax,6
 mov ebx,6
 mov ecx,2
 mov esi,2
 mov ebp,gfx_test_bitmap
 call gfx_bitblt
 cmp word [gfx_test_surface+7*20+14],4
 jne .bad
 cmp word [gfx_test_surface+7*20+16],0xaaaa
 jne .bad
 xor eax,eax
 xor ebx,ebx
 mov esi,gfx_test_letter
 mov dx,0xffff
 call gfx_textout
 cmp word [gfx_test_surface+2],0xffff
 jne .bad
%if STAGE >= 28
 ; Coverage 0/128/255 over a black row, white ink.
 xor eax,eax
 mov ebx,7
 mov ecx,3
 mov esi,1
 xor edx,edx
 call gfx_fillrect
 mov dx,0xffff
 mov ebp,gfx_test_alpha
 call gfx_alpha_mask
 cmp word [gfx_test_surface+7*20],0
 jne .bad
 cmp word [gfx_test_surface+7*20+2],0x7bef
 jne .bad
 cmp word [gfx_test_surface+7*20+4],0xffff
 jne .bad
%endif
 mov esi,gfx_ok
 call debug_string
 popad
 clc
 ret
.bad:
 mov esi,gfx_error
 call debug_string
 popad
 stc
 ret
; Called only after graphics bootinfo flag is set, before ready marker.
gfx_init:
 pushad
 cmp dword [BI+BI_WIDTH],800
 jne .bad
 cmp dword [BI+BI_HEIGHT],600
 jne .bad
 mov eax,[BI+BI_PITCH]
 cmp eax,1600
 jb .bad
 mov [gfx_pitch],eax
 mov eax,[BI+BI_FB]
 test eax,eax
 jz .bad
 mov [gfx_base],eax
 mov dword [gfx_width],800
 mov dword [gfx_height],600
%if STAGE >= 30
 ; Do not display the old GDI demo during desktop startup. The loader
 ; cleared the real LFB. Verify its black endpoints without colored writes.
 xor eax,eax
 xor ebx,ebx
 call gfx_getpixel
 jc .bad
 test eax,eax
 jnz .bad
 mov eax,799
 mov ebx,599
 call gfx_getpixel
 jc .bad
 test eax,eax
 jnz .bad
 mov dword [gfx_cursor_x],400
 mov dword [gfx_cursor_y],300
 mov byte [gfx_cursor_visible],0
%else
 xor eax,eax
 xor ebx,ebx
 mov dx,0x1234
 call gfx_setpixel
 call gfx_getpixel
 jc .bad
 cmp eax,0x1234
 jne .bad
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov dx,0xc71f
 call gfx_fillrect
 mov eax,40
 mov ebx,40
 mov ecx,720
 mov esi,480
 mov dx,0xffff
 call gfx_fillrect
 mov dx,0x001f
 call gfx_rectangle
 mov esi,40
 call gfx_fillrect
 mov eax,55
 mov ebx,55
 mov esi,gfx_title
 mov dx,0xffff
 call gfx_textout
 mov eax,80
 mov ebx,120
 mov ecx,160
 mov esi,120
 mov dx,0xf800
 call gfx_fillrect
 mov eax,320
 mov dx,0x07e0
 call gfx_fillrect
 mov eax,560
 mov dx,0x001f
 call gfx_fillrect
 mov eax,80
 mov ebx,300
 mov ecx,240
 mov esi,420
 mov dx,0
 call gfx_line
 mov eax,240
 mov ecx,80
 call gfx_line
 mov eax,320
 mov ebx,320
 mov esi,gfx_hello
 call gfx_textout
 mov dword [gfx_cursor_x],400
 mov dword [gfx_cursor_y],300
 mov eax,400
 mov ebx,300
 call gfx_getpixel
 jc .bad
 mov ebp,eax
 call gfx_cursor_show
 mov eax,400
 call gfx_getpixel
 jc .bad
%if STAGE >= 28
 cmp eax,0
 jne .bad
 mov eax,401
 mov ebx,301
 call gfx_getpixel
 jc .bad
 cmp eax,CUR_COLOR
 jne .bad
 mov ebx,300
%else
 cmp eax,0xffff
 jne .bad
%endif
 call gfx_cursor_hide
 mov eax,400
 call gfx_getpixel
 jc .bad
 cmp eax,ebp
 jne .bad
 call gfx_cursor_show
%endif
 mov byte [gfx_active],1
 mov esi,gfx_vesa_ok
 call debug_string
 popad
 clc
 ret
.bad:
 mov esi,gfx_error
 call debug_string
 popad
 stc
 ret
gfx_test_surface times 80 dw 0
%if STAGE >= 28
gfx_test_alpha db 0,128,255
%endif
gfx_test_bitmap dw 1,2,3,4
gfx_test_letter db "A",0
gfx_title db 'REACTOS DE GDI TEST',0
gfx_hello db 'HELLO GDI!',0
gfx_ok db 'GFX SELFTEST OK',10,0
gfx_vesa_ok db 'GFX VESA OK',10,0
gfx_error db 'GFX SELFTEST ERROR',10,0
