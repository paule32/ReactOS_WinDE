; WINDOW 2: fixed client controls, drawn in its cached window surface.
; All hitboxes share the following geometry. Existing TButton/checkbox
; still use the original capture and command queue.
D158_COMBO_X equ 20
D158_COMBO_Y equ 196
D158_COMBO_W equ 176
D158_COMBO_H equ 20
; Stage 165: reduce left padding and row spacing by three pixels.
; The first checklist row retains its original Y and 13px checkbox height.
D158_RADIO_X equ 217
D158_RADIO_Y equ 81
D158_RADIO_STEP equ 21
D158_RADIO_H equ 18
D158_CHECK_X equ 217
D158_CHECK_Y equ 166
D158_CHECK_STEP equ 17
D158_CHECK_ROWS equ 3
%macro ctlrect158 5
 mov eax,%1
 mov ebx,%2
 mov ecx,%3
 mov esi,%4
 mov dx,%5
 call gfx_fillrect
%endmacro
%macro ctllabel158 3
 mov eax,%1
 mov ebx,%2
 mov esi,%3
 call ed_label158
%endmacro
; EAX x, EBX y, EDX 0/1 selected. 13px recessed radio indicator.
ctlradio158:
 pushad
 mov ebp,edx
 mov ecx,9
 mov esi,13
 add eax,2
 mov dx,WIN95_SHADOW
 call gfx_fillrect
 sub eax,2
 add ebx,2
 mov ecx,13
 mov esi,9
 call gfx_fillrect
 add eax,2
 sub ebx,1
 mov ecx,9
 mov esi,11
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 sub eax,1
 add ebx,1
 mov ecx,11
 mov esi,9
 call gfx_fillrect
 test ebp,ebp
 jz .done
 add eax,3
 add ebx,2
 mov ecx,5
 mov esi,5
 xor edx,edx
 call gfx_fillrect
.done: popad
 ret
; EAX x EBX y EDX checked.
ctlcheck158:
 pushad
 mov ebp,edx
 mov ecx,13
 mov esi,13
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 test ebp,ebp
 jz .done
 add eax,3
 add ebx,6
 lea ecx,[eax+2]
 lea esi,[ebx+2]
 xor edx,edx
 call gfx_line
 inc ebx
 inc esi
 call gfx_line
 mov eax,ecx
 mov ebx,esi
 add ecx,5
 sub esi,5
 call gfx_line
 inc ebx
 inc esi
 call gfx_line
.done: popad
 ret

dlg_extra_draw158:
 pushad
 ; Fixed layouts may be clipped while old boot fixtures are being resized.
 cmp dword [gfx_width],368
 jb .status
 cmp dword [gfx_height],276
 jb .status
 ; TPanel with caption and combo box.
 ctlrect158 12,174,192,84,WIN95_FACE
 call wm_bevel
 ctllabel158 20,176,d158_panel
 ; TGroupBox.
 ctlrect158 210,70,154,70,WIN95_FACE
 call wm_sunken
 ctlrect158 220,64,76,15,WIN95_FACE
 ctllabel158 222,63,d158_group
 mov eax,D158_RADIO_X
 mov ebx,D158_RADIO_Y
 xor edx,edx
 cmp byte [d158_radio],0
 sete dl
 call ctlradio158
 ctllabel158 D158_RADIO_X+18,D158_RADIO_Y-1,d158_radio_a
 mov eax,D158_RADIO_X
 mov ebx,D158_RADIO_Y+D158_RADIO_STEP
 xor edx,edx
 cmp byte [d158_radio],1
 sete dl
 call ctlradio158
 ctllabel158 D158_RADIO_X+18,D158_RADIO_Y+D158_RADIO_STEP-1,d158_radio_b
 ; TCheckList with three independent checked items.
 ctllabel158 210,145,d158_checklist
 ctlrect158 210,162,154,68,WIN95_HIGHLIGHT
 call wm_sunken
 xor ebp,ebp
.checks:
 mov eax,D158_CHECK_X
 imul ebx,ebp,D158_CHECK_STEP
 add ebx,D158_CHECK_Y
 xor edx,edx
 bt dword [d158_checks],ebp
 setc dl
 call ctlcheck158
 add eax,18
 dec ebx
 mov esi,[d158_checklabels+ebp*4]
 call ed_label158
 inc ebp
 cmp ebp,D158_CHECK_ROWS
 jb .checks
 ; TComboBox with independent popup painted last inside the panel.
 ctlrect158 D158_COMBO_X,D158_COMBO_Y,D158_COMBO_W,D158_COMBO_H,WIN95_HIGHLIGHT
 call wm_sunken
 ctlrect158 D158_COMBO_X+D158_COMBO_W-18,D158_COMBO_Y+1,17,18,WIN95_FACE
 call wm_bevel
 ctlrect158 D158_COMBO_X+D158_COMBO_W-13,D158_COMBO_Y+8,7,1,WIN95_DARK
 ctlrect158 D158_COMBO_X+D158_COMBO_W-12,D158_COMBO_Y+9,5,1,WIN95_DARK
 ctlrect158 D158_COMBO_X+D158_COMBO_W-11,D158_COMBO_Y+10,3,1,WIN95_DARK
 ctlrect158 D158_COMBO_X+D158_COMBO_W-10,D158_COMBO_Y+11,1,1,WIN95_DARK
  movzx ecx,byte [d158_combo]
 mov esi,[d158_combolabels+ecx*4]
 mov eax,D158_COMBO_X+4
 mov ebx,D158_COMBO_Y+2
 mov ecx,D158_COMBO_X+D158_COMBO_W-19
 xor edx,edx
 call ui_menu_normal
 cmp byte [d158_combo_open],0
 je .status
 ctlrect158 D158_COMBO_X,D158_COMBO_Y+D158_COMBO_H,D158_COMBO_W,34,WIN95_HIGHLIGHT
 call wm_sunken
 xor ebp,ebp
.combo_rows:
 mov eax,D158_COMBO_X+1
 imul ebx,ebp,16
 add ebx,D158_COMBO_Y+D158_COMBO_H+1
 movzx ecx,byte [d158_hover168]
 cmp ebp,ecx
 jne .plain167
 mov ecx,D158_COMBO_W-2
 mov esi,16
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 mov dx,WIN95_HIGHLIGHT
 jmp .ink167
.plain167: xor edx,edx
.ink167:
 mov eax,D158_COMBO_X+4
 mov esi,[d158_combolabels+ebp*4]
 mov ecx,D158_COMBO_X+D158_COMBO_W-2
 call ui_menu_normal
 inc ebp
 cmp ebp,2
 jb .combo_rows
.status:
 ; TStatusBar stretches across the current window width.
 cmp dword [gfx_height],68
 jb .done
 mov eax,4
 mov ebx,[gfx_height]
 sub ebx,20
 mov ecx,[gfx_width]
 sub ecx,8
 mov esi,16
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_sunken
 add eax,4
 mov esi,[d158_status]
 call ed_label158
.done: popad
 ret
; EDI record (live WINDOW 2), EAX handle. CF when a new control consumes click.
dlg_extra_click158:
 pushad
 cmp dword [edi+WM_W],368
 jb .pass
 cmp dword [edi+WM_H],276
 jb .pass
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp eax,D158_COMBO_X
 jb .outside
 cmp eax,D158_COMBO_X+D158_COMBO_W
 jae .outside
 cmp ebx,D158_COMBO_Y
 jb .outside
 cmp ebx,D158_COMBO_Y+D158_COMBO_H
 jb .combo
 cmp byte [d158_combo_open],1
 jne .outside
 cmp ebx,D158_COMBO_Y+D158_COMBO_H+32
 jae .outside
 sub ebx,D158_COMBO_Y+D158_COMBO_H
 shr ebx,4
 mov [d158_combo],bl
 mov byte [d158_combo_open],0
 mov byte [d158_hover168],255
 mov esi,d158_combo_status
 jmp .used
.combo:
 xor byte [d158_combo_open],1
 mov byte [d158_hover168],255
 mov esi,d158_combo_status
 jmp .used
.outside:
 cmp byte [d158_combo_open],0
 je .radio
 mov byte [d158_combo_open],0
 call dlg_button_dirty154
.radio:
 cmp eax,D158_RADIO_X
 jb .pass
 cmp eax,364
 jae .pass
 cmp ebx,D158_RADIO_Y
 jb .pass
 cmp ebx,D158_RADIO_Y+D158_RADIO_H
 jb .radio_a
 cmp ebx,D158_RADIO_Y+D158_RADIO_STEP
 jb .pass
 cmp ebx,D158_RADIO_Y+D158_RADIO_STEP+D158_RADIO_H
 jb .radio_b
 cmp ebx,D158_CHECK_Y
 jb .pass
 cmp ebx,D158_CHECK_Y+D158_CHECK_STEP*D158_CHECK_ROWS
 jae .pass
 sub ebx,D158_CHECK_Y
 mov eax,ebx
 xor edx,edx
 mov ecx,D158_CHECK_STEP
 div ecx
 btc dword [d158_checks],eax
 mov esi,d158_check_status
 jmp .used
.radio_a: mov byte [d158_radio],0
 jmp .radio_status
.radio_b: mov byte [d158_radio],1
.radio_status: mov esi,d158_radio_status
.used:
 mov [d158_status],esi
 call dlg_button_dirty154
 popad
 stc
 ret
.pass: popad
 clc
 ret
align 4
d158_status dd d158_ready
d158_checks dd 1
d158_radio db 0
d158_combo db 0
d158_combo_open db 0
d158_hover168 db 255
d158_panel db 'Display options',0
d158_group db 'Mode',0
d158_radio_a db 'Standard',0
d158_radio_b db 'Advanced',0
d158_checklist db 'Features',0
d158_checklabels dd d158_check_a,d158_check_b,d158_check_c
d158_check_a db 'Desktop',0
d158_check_b db 'Sounds',0
d158_check_c db 'Network',0
d158_combolabels dd d158_combo_a,d158_combo_b
d158_combo_a db 'Default',0
d158_combo_b db 'Classic',0
d158_ready db 'Ready',0
d158_combo_status db 'ComboBox selection',0
d158_radio_status db 'RadioButton selection',0
d158_check_status db 'CheckList changed',0
%unmacro ctlrect158 5
%unmacro ctllabel158 3

; MouseMove selects only the row under the pointer, never the collapsed field.
dlg_combo_hover168:
 pushad
 cmp byte [d158_combo_open],1
 jne .done
 mov ecx,255
 cmp dword [wm_focus],2
 jne .set
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call wm_hit
 cmp eax,2
 jne .set
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 cmp eax,D158_COMBO_X+1
 jb .set
 cmp eax,D158_COMBO_X+D158_COMBO_W-1
 jae .set
 mov eax,[gfx_cursor_y]
 sub eax,[edi+WM_Y]
 sub eax,D158_COMBO_Y+D158_COMBO_H+1
 cmp eax,32
 jae .set
 shr eax,4
 mov ecx,eax
.set: cmp cl,[d158_hover168]
 je .done
 mov [d158_hover168],cl
 call dlg_button_dirty154
.done: popad
 ret
