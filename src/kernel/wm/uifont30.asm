; 96dpi: 10pt ~13px, 9pt =12px. One-time FAT32 load into compositor atlas.
UI_STRIDE equ 257
UI_STYLE equ 95*UI_STRIDE
ui_font_init:
 pushad
%ifdef NATIVE28
 cmp byte [native_ready],1
 jne .fallback
 cmp dword [NATIVE_LOAD_BASE+0x9c],0x31464e55
 jne .fallback
 pushad
 mov ebp,esp
 mov esp,NATIVE_STACK_TOP
 cld
 push dword COMP_UI_ATLAS
 call [NATIVE_LOAD_BASE+0xa0]
 mov esp,ebp
 mov [esp+28],eax
 popad
 test eax,eax
 jle .fallback
 mov byte [ui_font_ready],1
 mov esi,ui_regular_bold_msg
 cmp eax,2
 je .log
 mov esi,ui_synth_msg
 jmp .log
%endif
.fallback:
 mov esi,ui_fallback_msg
.log:
 call debug_string
 popad
 ret

; EAX x, EBX top of 16px line, ESI text, DX ink, ECX exclusive right.
; All registers preserved. Never read FAT or rasterize outlines during paint.
ui_title_text:
 pushad
 mov ebp,COMP_UI_ATLAS
 jmp ui_draw
ui_menu_bold:
 pushad
 mov ebp,COMP_UI_ATLAS+UI_STYLE
 jmp ui_draw
ui_menu_normal:
 pushad
 mov ebp,COMP_UI_ATLAS+2*UI_STYLE
ui_draw:
 push dword [gfx_width]
 cmp ecx,[gfx_width]
 jbe .bounded
 mov ecx,[gfx_width]
.bounded:
 mov [gfx_width],ecx
 mov edi,ecx
 cmp byte [ui_font_ready],1
 jne .fallback
 cmp eax,edi
 jae .done
.next:
 movzx ecx,byte [esi]
 inc esi
 test ecx,ecx
 jz .done
 sub ecx,32
 cmp ecx,95
 jae .done
 imul ecx,UI_STRIDE
 add ecx,ebp
 ; Unsupported/composite glyphs use the existing bitmap font for that cell.
 push ebp
 push esi
 movzx esi,byte [ecx]
 test esi,esi
 jz .missing
 lea ebp,[ecx+1]
 push esi
 mov ecx,16
 mov esi,16
 call gfx_alpha_mask
 pop esi
 add eax,esi
 jmp .advance
.missing:
 mov esi,[esp]
 mov cl,[esi-1]
 mov [ui_fallback_char],cl
 mov esi,ui_fallback_char
 add ebx,4
 call gfx_textout
 sub ebx,4
 add eax,6
.advance:
 pop esi
 pop ebp
 cmp eax,edi
 jb .next
 jmp .done
.fallback:
 add ebx,4
 call gfx_textout
.done:
 pop dword [gfx_width]
 popad
 ret
ui_font_ready db 0
ui_fallback_char db 0,0
ui_regular_bold_msg db 'UI ARIAL REGULAR AND BOLD READY',10,0
ui_synth_msg db 'UI ARIAL READY (SYNTHETIC BOLD)',10,0
ui_fallback_msg db 'UI ARIAL UNAVAILABLE - BITMAP FALLBACK',10,0
