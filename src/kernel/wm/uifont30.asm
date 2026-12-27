; Microsoft Sans Serif: loaded once from ISO by desktop_font156.
UI_STRIDE equ 257
UI_STYLE equ 95*UI_STRIDE

ui_font_init:
 mov byte [ui_font_ready],0
 mov byte [COMP_UI_ATLAS+3*UI_STYLE],0
 mov byte [COMP_ARIAL221+3*UI_STYLE],0
 mov byte [COMP_ICONS_READY157],0
 mov byte [COMP_BRAND_READY157],0
 mov byte [ED_MONO_READY158],0
 ret
; Called after ISO mount and before the first normal desktop redraw.
ui_font_finish156:
 pushad
 cmp byte [COMP_UI_ATLAS+3*UI_STYLE],1
 jne .assets157
 mov byte [ui_font_ready],1
 jmp .redraw157
.assets157:
 cmp byte [COMP_ARIAL221+3*UI_STYLE],1
 je .redraw157
 cmp byte [COMP_ICONS_READY157],1
 je .redraw157
 cmp byte [COMP_BRAND_READY157],1
 jne .done
.redraw157:
 mov dword [comp_valid],0
 mov dword [comp_valid+4],0
 mov dword [comp_valid+8],0
 mov byte [comp_dirty],1
 call wm_paint
.done:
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
 jmp ui_draw

ui_arial_normal221:
 cmp byte [COMP_ARIAL221+3*UI_STYLE],1
 jne ui_menu_normal
 pushad
 mov ebp,COMP_ARIAL221+2*UI_STYLE

ui_draw:
 push dword [gfx_width]
 cmp ecx,[gfx_width]
 jbe .bounded
 mov ecx,[gfx_width]
.bounded:
 mov [gfx_width],ecx
 mov edi,ecx
 cmp ebp,COMP_ARIAL221+2*UI_STYLE
 je .font221
 cmp byte [ui_font_ready],1
 jne .fallback
.font221:
 cmp eax,edi
 jae .done
.next:
 movzx ecx,byte [esi]
 inc esi
 test ecx,ecx
 jz .done
 sub ecx,32
 cmp ecx,95
 jae .outside_atlas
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
.outside_atlas:
 push ebp
 push esi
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
ui_regular_bold_msg db 'UI MICROSOFT SANS SERIF READY',10,0
ui_synth_msg db 'UI MICROSOFT SANS SERIF (SYNTHETIC BOLD)',10,0
ui_fallback_msg db 'UI MICROSOFT SANS SERIF UNAVAILABLE - BITMAP FALLBACK',10,0

; ESI zero-terminated caption, EAX measured width (Microsoft Sans Serif/fallback).
ui_title_width164:
 pushad
 mov ebp,COMP_UI_ATLAS
 jmp ui_width164

ui_menu_width153:
 pushad
 mov ebp,COMP_UI_ATLAS+2*UI_STYLE
 jmp ui_width164

ui_arial_width221:
 cmp byte [COMP_ARIAL221+3*UI_STYLE],1
 jne ui_menu_width153
 pushad
 mov ebp,COMP_ARIAL221+2*UI_STYLE

ui_width164:
 xor eax,eax
.next:
 movzx ecx,byte [esi]
 inc esi
 test ecx,ecx
 jz .done
 cmp ebp,COMP_ARIAL221+2*UI_STYLE
 je .font221
 cmp byte [ui_font_ready],1
 jne .bitmap
.font221:
 sub ecx,32
 cmp ecx,95
 jae .bitmap
 imul ecx,UI_STRIDE
 movzx ecx,byte [ebp+ecx]
 test ecx,ecx
 jnz .advance
.bitmap: mov ecx,6
.advance: add eax,ecx
 jmp .next
.done: mov [esp+28],eax
 popad
 ret

; Existing bitmap-caption ABI, with a 16px proportional line in Stage 30.
ui_control_text156:
 pushad
 mov ecx,[gfx_width]
 call ui_menu_normal
 popad
 ret
