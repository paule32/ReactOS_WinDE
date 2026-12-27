; WordPad strikes are 16x16, one little-endian bit mask per source row.
; EAX x, EBX row y, EDX ink, EBP style, ESI character, ECX face/height.
ed_wordpad_glyph368:
 pushad
 mov [wp_ink368],dx
 mov [wp_style368],ebp
 mov [wp_x368],eax
 mov [wp_y368],ebx
 cmp esi,32
 jbe .done
 cmp esi,255
 ja .done
 mov eax,ecx
 and eax,63
 cmp eax,6
 jb .done
 cmp eax,48
 ja .done
 shr ecx,6
 cmp ecx,2
 ja .done
 sub esi,32
 imul ecx,224
 add ecx,esi
 shl ecx,5
 lea esi,[wp_strikes368+ecx]
 mov [wp_bitmap368],esi

 ; Align on the shared baseline. Sub/superscript glyphs are reduced
 ; before scaling and positioned relative to their original size.
 mov edi,[ed_px_line368]
 sub edi,4
 sub edi,eax
 add [wp_y368],edi
 test ebp,48
 jz .size
 mov edx,eax
 shr edx,2
 sub eax,edx
 test ebp,16
 jz .size
 add [wp_y368],edx
.size:
 mov [wp_h368],eax
 lea eax,[eax+eax*4+7]
 shr eax,3
 mov [wp_w368],eax
 mov ecx,eax
 mov eax,4096
 xor edx,edx
 div ecx
 mov [wp_dx368],eax
 mov eax,4096
 xor edx,edx
 div dword [wp_h368]
 mov [wp_dy368],eax

 xor ebp,ebp
 mov edi,wp_mask368
 mov ecx,[wp_h368]
 push ecx
.row:
 mov eax,ebp
 shr eax,8
 mov esi,[wp_bitmap368]
 movzx ebx,word [esi+eax*2]
 ; Keep one-pixel stems when a small preview cell samples fewer
 ; columns or rows than the original strike.
 cmp dword [wp_dy368],256
 jbe .vertical
 cmp eax,15
 jae .vertical
 or bx,word [esi+eax*2+2]
.vertical:
 mov esi,ebx
 cmp dword [wp_dx368],256
 jbe .base_weight
 shr ebx,1
 or esi,ebx
.base_weight:
 test dword [wp_style368],1
 jz .weight
 mov eax,esi
 shl eax,1
 or esi,eax
.weight:
 test dword [wp_style368],2
 jz .slant
 cmp ebp,2048
 jae .slant
 shl esi,1
.slant:
 xor edx,edx
 mov ecx,[wp_w368]
.pixel:
 mov eax,edx
 shr eax,8
 bt esi,eax
 sbb eax,eax
 stosb
 add edx,[wp_dx368]
 dec ecx
 jnz .pixel
 add ebp,[wp_dy368]
 dec dword [esp]
 jnz .row
 pop ecx

 mov eax,[wp_x368]
 mov ebx,[wp_y368]
 mov ecx,[wp_w368]
 mov esi,[wp_h368]
 mov dx,[wp_ink368]
 mov ebp,wp_mask368
 xor edi,edi
 cmp eax,9
 jge .ink372
 mov edi,9
 sub edi,eax
 mov eax,9
.ink372:
 call gfx_alpha_mask_skip372
 sub ecx,edi
 jle .done
 mov esi,1
 test dword [wp_style368],4
 jz .strike
 add ebx,[wp_h368]
 dec ebx
 call gfx_fillrect
 mov ebx,[wp_y368]
.strike:
 test dword [wp_style368],8
 jz .done
 mov edi,[wp_h368]
 shr edi,1
 add ebx,edi
 call gfx_fillrect
.done:
 popad
 ret

 ; EDI = validated WordPad snapshot. The application supplies the
 ; exact pen position and selection bounds for each visual row.
ed_wordpad_document372:
 pushad
 push dword [gfx_width]
 mov eax,[edi+ED_COLS161]
 add eax,9
 cmp eax,[gfx_width]
 jae .clip_ready
 mov [gfx_width],eax
.clip_ready:
 lea esi,[edi+ED_WP_ROWS372]
 mov ecx,[edi+ED_ROWS161]
 mov ebx,49
.row:
 push ecx
 push esi
 movzx eax,word [esi+8]
 movzx ecx,word [esi+10]
 sub ecx,eax
 jbe .text
 add eax,9
 mov esi,[ed_px_line368]
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 mov esi,[esp]
.text:
 mov ecx,[esi+4]
 test ecx,ecx
 jz .row_done
 mov esi,[esi]
 lea esi,[esi*8]
 add esi,[edi+ED_WP_DRAW372]
.glyph:
 push ecx
 push esi
 push edi
 movsx eax,word [esi]
 add eax,9
 movzx ebp,word [esi+4]
 mov edx,ebp
 shr edx,6
 and edx,7
 movzx edx,word [ed_palette215+edx*2]
 test ebp,512
 jz .ink
 mov dx,WIN95_HIGHLIGHT
.ink:
 movzx ecx,word [esi+2]
 test ecx,ecx
 jz .fallback
 cmp ecx,[edi+ED_WP_COUNT371]
 ja .fallback
 dec ecx
 imul ecx,[ed_px_cell368]
 imul ecx,[ed_px_line368]
 mov ebp,[edi+ED_WP_ATLAS371]
 add ebp,ecx
 sub eax,ED_WP_PAD372
 xor edi,edi
 cmp eax,9
 jge .raster
 mov edi,9
 sub edi,eax
 mov eax,9
.raster:
 mov ecx,[ed_px_cell368]
 mov esi,[ed_px_line368]
 call gfx_alpha_mask_skip372
 jmp .glyph_done
.fallback:
 movzx ecx,byte [esi+7]
 movzx esi,byte [esi+6]
 call ed_wordpad_glyph368
.glyph_done:
 pop edi
 pop esi
 pop ecx
 add esi,8
 dec ecx
 jnz .glyph
.row_done:
 pop esi
 pop ecx
 add esi,12
 add ebx,[ed_px_line368]
 dec ecx
 jnz .row
 pop dword [gfx_width]
 popad
 ret

align 4
wp_x368 dd 0
wp_y368 dd 0
wp_dx368 dd 0
wp_dy368 dd 0
wp_w368 dd 0
wp_h368 dd 0
wp_style368 dd 0
wp_bitmap368 dd 0
wp_ink368 dw 0
wp_mask368 times 30*48 db 0
; Raster derivatives of Liberation Serif, Sans and Mono. See the license
; in docs/licenses/wordpad-fonts.txt for the three source faces.
wp_strikes368:
 %include "wordpad_strikes368.inc"
