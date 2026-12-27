; Private RGB565 surface. All drawing is synchronous, kernel-only.
; EAX=x, EBX=y, DX=color; coordinates are signed, clipped per pixel.
gfx_setpixel:
 pushad
 call gfx_address
 jc .done
 mov [edi],dx
.done:
 popad
 ret
; EAX=x, EBX=y -> EDI address, CF invalid. Preserves EAX/EBX/EDX.
gfx_address:
 cmp eax,[gfx_width]
 jae .bad
 cmp ebx,[gfx_height]
 jae .bad
 mov edi,ebx
 imul edi,[gfx_pitch]
 lea edi,[edi+eax*2]
 add edi,[gfx_base]
 clc
 ret
.bad:
 stc
 ret
; EAX=x EBX=y -> EAX=RGB565, CF invalid.
gfx_getpixel:
 push edi
 call gfx_address
 jc .done
 movzx eax,word [edi]
.done:
 pop edi
 ret
; EAX=x EBX=y ECX=width ESI=height DX=color.
; Reject negative origins; clip right/bottom, no overflow in extents.
gfx_fillrect:
 pushad
 cmp eax,[gfx_width]
 jae .done
 cmp ebx,[gfx_height]
 jae .done
 mov ebp,[gfx_width]
 sub ebp,eax
 cmp ecx,ebp
 jbe .width
 mov ecx,ebp
.width:
 mov ebp,[gfx_height]
 sub ebp,ebx
 cmp esi,ebp
 jbe .height
 mov esi,ebp
.height:
 test ecx,ecx
 jz .done
 test esi,esi
 jz .done
 call gfx_address
 jc .done
 mov eax,edx
 cld
.row:
 push edi
 push ecx
 rep stosw
 pop ecx
 pop edi
 add edi,[gfx_pitch]
 dec esi
 jnz .row
.done:
 popad
 ret
; EAX=x EBX=y ECX=w ESI=h DX=color. Entire outline must fit.
gfx_rectangle:
 pushad
 test ecx,ecx
 jz .done
 test esi,esi
 jz .done
 cmp eax,[gfx_width]
 jae .done
 cmp ebx,[gfx_height]
 jae .done
 mov edi,[gfx_width]
 sub edi,eax
 cmp ecx,edi
 ja .done
 mov edi,[gfx_height]
 sub edi,ebx
 cmp esi,edi
 ja .done
 push esi
 mov esi,1
 call gfx_fillrect
 pop esi
 add ebx,esi
 dec ebx
 push esi
 mov esi,1
 call gfx_fillrect
 pop esi
 sub ebx,esi
 inc ebx
 push ecx
 mov ecx,1
 call gfx_fillrect
 pop ecx
 add eax,ecx
 dec eax
 mov ecx,1
 call gfx_fillrect
.done:
 popad
 ret
; EAX=x0 EBX=y0 ECX=x1 ESI=y1 DX=color. Bounded Bresenham.
; Reject out-of-range endpoints; all octants, inclusive endpoints.
gfx_line:
 pushad
 cmp eax,[gfx_width]
 jae .done
 cmp ecx,[gfx_width]
 jae .done
 cmp ebx,[gfx_height]
 jae .done
 cmp esi,[gfx_height]
 jae .done
 ; local stack: x1,y1,dx,negative dy,sx,sy,error,color
 sub esp,32
 mov [esp],ecx
 mov [esp+4],esi
 mov [esp+28],edx
 sub ecx,eax
 mov edi,1
 jns .x
 neg ecx
 mov edi,-1
.x:
 mov [esp+8],ecx
 mov [esp+16],edi
 sub esi,ebx
 mov edi,1
 jns .y
 neg esi
 mov edi,-1
.y:
 neg esi
 mov [esp+12],esi
 mov [esp+20],edi
 add ecx,esi
 mov [esp+24],ecx
.next:
 mov edx,[esp+28]
 call gfx_setpixel
 cmp eax,[esp]
 jne .step
 cmp ebx,[esp+4]
 je .end
.step:
 mov ecx,[esp+24]
 add ecx,ecx
 cmp ecx,[esp+12]
 jl .stepy
 mov edi,[esp+12]
 add [esp+24],edi
 add eax,[esp+16]
.stepy:
 cmp ecx,[esp+8]
 jg .next
 mov edi,[esp+8]
 add [esp+24],edi
 add ebx,[esp+20]
 jmp .next
.end:
 add esp,32
.done:
 popad
 ret
; EAX=x EBX=y ECX=w ESI=h EBP=packed RGB565 source.
; Non-overlapping source; reject out-of-range destination.
gfx_bitblt:
 pushad
 test ecx,ecx
 jz .done
 test esi,esi
 jz .done
 cmp eax,[gfx_width]
 jae .done
 cmp ebx,[gfx_height]
 jae .done
 mov edi,[gfx_width]
 sub edi,eax
 cmp ecx,edi
 ja .done
 mov edi,[gfx_height]
 sub edi,ebx
 cmp esi,edi
 ja .done
 call gfx_address
 mov edx,esi
 mov esi,ebp
 cld
.row:
 push edi
 push ecx
 rep movsw
 pop ecx
 pop edi
 add edi,[gfx_pitch]
 dec edx
 jnz .row
.done:
 popad
 ret
; 5x7 uppercase test font, EAX=x EBX=y ESI=zero-terminated text DX=color.
; Unsupported characters render as blank. Maximum 128 characters.
gfx_textout:
 pushad
 mov ecx,128
.char:
 movzx edi,byte [esi]
 inc esi
 test edi,edi
 jz .done
 push ecx
 push esi
 push eax
 push ebx
 mov esi,gfx_font_chars
 xor ecx,ecx
.find:
 cmp byte [esi+ecx],0
 je .skip
 movzx ebp,byte [esi+ecx]
 cmp ebp,edi
 je .glyph
 inc ecx
 jmp .find
.glyph:
 imul ecx,7
 lea esi,[gfx_font_rows+ecx]
 mov ebp,7
.row:
 movzx edi,byte [esi]
 inc esi
 push eax
 mov ecx,5
.bit:
 test edi,16
 jz .blank
 call gfx_setpixel
.blank:
 shl edi,1
 inc eax
 loop .bit
 pop eax
 inc ebx
 dec ebp
 jnz .row
.skip:
 pop ebx
 pop eax
 pop esi
 pop ecx
 add eax,6
 loop .char
.done:
 popad
 ret

%if STAGE >= 28
; Alpha mask text primitive: EAX=x EBX=y ECX=width ESI=height,
; DX=RGB565 ink, EBP=packed 8-bit coverage (trusted kernel source).
; Clip right/bottom, preserve original mask stride. 32 alpha levels.
; The skip entry starts EDI bytes into each source row, preserving stride.
gfx_alpha_mask_skip372:
 pushad
 jmp gfx_alpha_mask.clipped372
gfx_alpha_mask:
 pushad
 xor edi,edi
.clipped372:
 cmp edi,ecx
 jae .done
 cmp eax,[gfx_width]
 jae .done
 cmp ebx,[gfx_height]
 jae .done
 test ecx,ecx
 jz .done
 test esi,esi
 jz .done
 sub esp,28
 mov [esp],ecx
 sub ecx,edi
 add ebp,edi
 movzx edi,dx
 mov [esp+12],edi
 mov [esp+16],ebp
 mov edi,[gfx_width]
 sub edi,eax
 cmp ecx,edi
 jbe .width
 mov ecx,edi
.width:
 mov [esp+4],ecx
 mov edi,[gfx_height]
 sub edi,ebx
 cmp esi,edi
 jbe .height
 mov esi,edi
.height:
 mov [esp+8],esi
 call gfx_address
 mov [esp+20],edi
.row:
 mov esi,[esp+16]
 mov edi,[esp+20]
 mov ecx,[esp+4]
.pixel:
 movzx eax,byte [esi]
 add eax,4
 shr eax,3
 test eax,eax
 jz .next157
 cmp eax,32
 jne .blend157
 mov ebx,[esp+12]
 mov [edi],bx
 jmp .next157
.blend157:
 mov ebp,32
 sub ebp,eax
 mov ebx,[esp+12]
 and ebx,0xf81f
 imul ebx,eax
 movzx edx,word [edi]
 and edx,0xf81f
 imul edx,ebp
 add ebx,edx
 shr ebx,5
 and ebx,0xf81f
 mov [esp+24],ebx
 mov ebx,[esp+12]
 and ebx,0x07e0
 imul ebx,eax
 movzx edx,word [edi]
 and edx,0x07e0
 imul edx,ebp
 add ebx,edx
 shr ebx,5
 and ebx,0x07e0
 or ebx,[esp+24]
 mov [edi],bx
.next157:
 inc esi
 add edi,2
 dec ecx
 jnz .pixel
 mov eax,[esp]
 add [esp+16],eax
 mov eax,[gfx_pitch]
 add [esp+20],eax
 dec dword [esp+8]
 jnz .row
 add esp,28
.done:
 popad
 ret
%endif

gfx_base dd 0
gfx_pitch dd 0
gfx_width dd 0
gfx_height dd 0
gfx_font_chars db 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!'
%if STAGE >= 28
 db 'eact'
%endif
%if STAGE >= 30
 db 32,34,35,36,37,38,39,40,41,42,43,44,45,46,47,58,59,60,61,62,63,64,91,92,93,94,95,96,98,100,102,103,104,105,106,107,108,109,110,111,112,113,114,115,117,118,119,120,121,122,123,124,125,126 ; printable ASCII additions
 db 0xc4,0xd6,0xdc,0xdf,0xe4,0xf6,0xfc ; CP1252 German glyphs
%endif
 db 0

gfx_font_rows:
 db 14,17,17,31,17,17,17 ; A
 db 30,17,17,30,17,17,30
 db 14,17,16,16,16,17,14
 db 30,17,17,17,17,17,30
 db 31,16,16,30,16,16,31
 db 31,16,16,30,16,16,16
 db 14,17,16,23,17,17,15
 db 17,17,17,31,17,17,17
 db 14,4,4,4,4,4,14
 db 7,2,2,2,18,18,12
 db 17,18,20,24,20,18,17
 db 16,16,16,16,16,16,31
 db 17,27,21,21,17,17,17
 db 17,25,21,19,17,17,17
 db 14,17,17,17,17,17,14
 db 30,17,17,30,16,16,16
 db 14,17,17,17,21,18,13
 db 30,17,17,30,20,18,17
 db 15,16,16,14,1,1,30
 db 31,4,4,4,4,4,4
 db 17,17,17,17,17,17,14
 db 17,17,17,17,17,10,4
 db 17,17,17,21,21,21,10
 db 17,17,10,4,10,17,17
 db 17,17,10,4,4,4,4
 db 31,1,2,4,8,16,31
 db 14,17,19,21,25,17,14
 db 4,12,4,4,4,4,14
 db 14,17,1,2,4,8,31
 db 30,1,1,14,1,1,30
 db 2,6,10,18,31,2,2
 db 31,16,16,30,1,1,30
 db 14,16,16,30,17,17,14
 db 31,1,2,4,8,8,8
 db 14,17,17,14,17,17,14
 db 14,17,17,15,1,1,14
 db 4,4,4,4,4,0,4

%if STAGE >= 28
 db 0,0,14,17,31,16,14 ; e
 db 0,0,14,1,15,17,15 ; a
 db 0,0,14,16,16,16,14 ; c
 db 4,4,31,4,4,4,3 ; t
%endif

%if STAGE >= 30
; Console and Explorer printable ASCII glyphs, in the same order as above.
 db 0,0,0,0,0,0,0 ; ASCII 32
 db 10,10,10,0,0,0,0 ; ASCII 34
 db 10,10,31,10,31,10,10 ; ASCII 35
 db 4,15,20,14,5,30,4 ; ASCII 36
 db 24,25,2,4,8,19,3 ; ASCII 37
 db 12,18,20,8,21,18,13 ; ASCII 38
 db 4,4,8,0,0,0,0 ; ASCII 39
 db 2,4,8,8,8,4,2 ; ASCII 40
 db 8,4,2,2,2,4,8 ; ASCII 41
 db 0,4,21,14,21,4,0 ; ASCII 42
 db 0,4,4,31,4,4,0 ; ASCII 43
 db 0,0,0,0,4,4,8 ; ASCII 44
 db 0,0,0,31,0,0,0 ; ASCII 45
 db 0,0,0,0,0,12,12 ; ASCII 46
 db 1,1,2,4,8,16,16 ; ASCII 47
 db 0,12,12,0,12,12,0 ; ASCII 58
 db 0,12,12,0,4,4,8 ; ASCII 59
 db 2,4,8,16,8,4,2 ; ASCII 60
 db 0,0,31,0,31,0,0 ; ASCII 61
 db 8,4,2,1,2,4,8 ; ASCII 62
 db 14,17,1,2,4,0,4 ; ASCII 63
 db 14,17,23,21,23,16,14 ; ASCII 64
 db 14,8,8,8,8,8,14 ; ASCII 91
 db 16,16,8,4,2,1,1 ; ASCII 92
 db 14,2,2,2,2,2,14 ; ASCII 93
 db 4,10,17,0,0,0,0 ; ASCII 94
 db 0,0,0,0,0,0,31 ; ASCII 95
 db 8,4,2,0,0,0,0 ; ASCII 96
 db 16,16,22,25,17,17,30 ; ASCII 98
 db 1,1,13,19,17,17,15 ; ASCII 100
 db 6,9,8,28,8,8,8 ; ASCII 102
 db 0,0,15,17,15,1,14 ; ASCII 103
 db 16,16,22,25,17,17,17 ; ASCII 104
 db 4,0,12,4,4,4,14 ; ASCII 105
 db 2,0,6,2,2,18,12 ; ASCII 106
 db 16,16,18,20,24,20,18 ; ASCII 107
 db 12,4,4,4,4,4,14 ; ASCII 108
 db 0,0,26,21,21,21,21 ; ASCII 109
 db 0,0,22,25,17,17,17 ; ASCII 110
 db 0,0,14,17,17,17,14 ; ASCII 111
 db 0,0,30,17,30,16,16 ; ASCII 112
 db 0,0,15,17,15,1,1 ; ASCII 113
 db 0,0,22,25,16,16,16 ; ASCII 114
 db 0,0,15,16,14,1,30 ; ASCII 115
 db 0,0,17,17,17,19,13 ; ASCII 117
 db 0,0,17,17,17,10,4 ; ASCII 118
 db 0,0,17,17,21,21,10 ; ASCII 119
 db 0,0,17,10,4,10,17 ; ASCII 120
 db 0,0,17,17,15,1,14 ; ASCII 121
 db 0,0,31,2,4,8,31 ; ASCII 122
 db 2,4,4,8,4,4,2 ; ASCII 123
 db 4,4,4,4,4,4,4 ; ASCII 124
 db 8,4,4,2,4,4,8 ; ASCII 125
 db 0,0,9,22,0,0,0 ; ASCII 126
 db 10,0,14,17,31,17,17 ; A umlaut
 db 10,14,17,17,17,17,14 ; O umlaut
 db 10,17,17,17,17,17,14 ; U umlaut
 db 12,18,18,28,18,18,28 ; sharp s
 db 10,0,14,1,15,17,15 ; a umlaut
 db 10,0,14,17,17,17,14 ; o umlaut
 db 10,0,17,17,17,19,13 ; u umlaut
%endif
