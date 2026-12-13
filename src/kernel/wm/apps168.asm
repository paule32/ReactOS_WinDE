; Shared presentation of private PE32 application snapshots. No application
; arithmetic, file enumeration or font outline parsing in this module.
EX_SPLIT168 equ 804
EX_ROWS168 equ 808
EX_TOP168 equ 812
EX_TOTAL168 equ 820
EX_LEFT168 equ 828
EX_MAXLEFT168 equ 836
EX_SEL168 equ 844
EX_PANES168 equ 852
EX_ROW168 equ 104
EX_PANE168 equ 2496
EX_Y168 equ 66
EX_BAR168 equ 14
; calculator button table, 6 columns x 5 rows. All capture uses btn_event167.
cal_geo168:
 ; ECX index -> EAX x, EBX y
 push ecx
 push edx
 mov eax,ecx
 xor edx,edx
 mov ecx,6
 div ecx
 imul ebx,eax,28
 add ebx,94
 imul eax,edx,40
 add eax,8
 pop edx
 pop ecx
 ret

cal_draw168:
 pushad
 cmp dword [cal_mask239],0
 je .display239
 test dword [cal_mask239],0x40000000
 jz .buttons239
.display239:
 mov eax,8
 mov ebx,49
 mov ecx,[gfx_width]
 sub ecx,16
 jbe .done
 mov esi,36
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 lea esi,[edi+PN_LINES]
 call ui_menu_width153
 mov ecx,[gfx_width]
 sub ecx,13
 sub ecx,eax
 jns .right
 mov ecx,12
.right: mov eax,ecx
 mov ebx,59
 mov ecx,[gfx_width]
 sub ecx,10
 xor edx,edx
 call ui_menu_normal
 ; The memory indicator occupies the otherwise empty first button cell.
 mov eax,8
 mov ebx,94
 mov ecx,36
 mov esi,24
 mov dx,WIN95_FACE
 call gfx_fillrect
 mov eax,8
 mov ebx,99
 lea esi,[edi+PN_LINES+48]
 call ed_label158
.buttons239:
 xor ecx,ecx
.loop:
 cmp dword [cal_mask239],0
 je .button239
 bt dword [cal_mask239],ecx
 jnc .next
.button239:
 mov esi,[cal_labels168+ecx*4]
 test esi,esi
 jz .next
 call cal_geo168
 push ecx
 push esi
 mov ecx,36
 mov esi,24
 mov dx,WIN95_FACE
 call gfx_fillrect
 call btn_pressed167
 jc .pressed
 call wm_bevel
 jmp .border
.pressed: call wm_sunken
.border:
 pop esi
 push eax
 call ui_menu_width153
 mov ecx,36
 sub ecx,eax
 jns .center
 xor ecx,ecx
.center: shr ecx,1
 pop eax
 push eax
 add eax,ecx
 add ebx,6
 push eax
 mov eax,[esp+4]
 sub ebx,6
 call btn_pressed167
 pop eax
 jnc .normal
 inc eax
 inc ebx
.normal: add ebx,6
 pop ecx
 add ecx,35
 push eax
 mov eax,[esp+4]
 xor edx,edx
 cmp eax,6
 jb .red
 xor edx,edx
 push ecx
 xor edx,edx
 mov ecx,6
 div ecx
 pop ecx
 test edx,edx
 jz .red
 cmp edx,4
 je .red
 mov dx,WIN95_ACTIVE_TITLE
 jmp .color
.red: mov dx,0xa000
.color: pop eax
 ; Restore centered X.
 call ui_menu_normal
 pop ecx
.next: inc ecx
 cmp ecx,30
 jb .loop
.done: popad
 ret
; EBP owner, ESI local x, EBX local y (snapshot in EDI).
cal_click168:
 pushad
 sub esi,8
 cmp esi,240
 jae .done
 sub ebx,94
 cmp ebx,140
 jae .done
 mov eax,ebx
 xor edx,edx
 mov ecx,28
 div ecx
 cmp edx,24
 jae .done
 imul ebx,eax,6
 mov eax,esi
 xor edx,edx
 mov ecx,40
 div ecx
 cmp edx,36
 jae .done
 lea ecx,[ebx+eax]
 cmp dword [cal_labels168+ecx*4],0
 je .done
 call cal_geo168
 mov edx,eax
 add ecx,100
 mov eax,ebp
 mov esi,3
 call btn_arm167
.done: popad
 ret
align 4
cal_mask239 dd 0
cal_labels168 dd 0,0,0,cal_back168,cal_ce168,cal_c168
 dd cal_mc168,cal_7_168,cal_8_168,cal_9_168,cal_div168,cal_sqrt168
 dd cal_mr168,cal_4_168,cal_5_168,cal_6_168,cal_mul168,cal_percent168
 dd cal_ms168,cal_1_168,cal_2_168,cal_3_168,cal_sub168,cal_inv168
 dd cal_mp168,cal_0_168,cal_sign168,cal_dot168,cal_add168,cal_eq168
cal_back168 db 'Back',0
cal_ce168 db 'CE',0
cal_c168 db 'C',0
cal_mc168 db 'MC',0
cal_mr168 db 'MR',0
cal_ms168 db 'MS',0
cal_mp168 db 'M+',0
cal_0_168 db '0',0
cal_1_168 db '1',0
cal_2_168 db '2',0
cal_3_168 db '3',0
cal_4_168 db '4',0
cal_5_168 db '5',0
cal_6_168 db '6',0
cal_7_168 db '7',0
cal_8_168 db '8',0
cal_9_168 db '9',0
cal_div168 db '/',0
cal_mul168 db '*',0
cal_sub168 db '-',0
cal_add168 db '+',0
cal_eq168 db '=',0
cal_sqrt168 db 'sqrt',0
cal_percent168 db '%',0
cal_inv168 db '1/x',0
cal_sign168 db '+/-',0
cal_dot168 db '.',0

; Font samples are rasterized by FONTVIEW.EXE, packed 1-bit, fixed stride.
; Only visible pixels are emitted. Never wrap the samples.
font_samples_draw168:
 pushad
 lea esi,[edi+4904]
 xor ebp,ebp
.line:
 xor ecx,ecx
.row:
 imul ebx,ebp,38
 add ebx,145
 add ebx,ecx
 mov eax,[gfx_height]
 sub eax,22
 cmp ebx,eax
 jae .done
 xor eax,eax
.pixel:
 mov edx,[gfx_width]
 sub edx,16
 jbe .nextrow
 cmp eax,edx
 jae .nextrow
 cmp eax,896
 jae .nextrow
 bt [esi],eax
 jnc .skip
 add eax,8
 xor edx,edx
 call gfx_setpixel
 sub eax,8
.skip: inc eax
 jmp .pixel
.nextrow: add esi,112
 inc ecx
 cmp ecx,32
 jb .row
 inc ebp
 cmp ebp,3
 jb .line
.done: popad
 ret

; Snapshot geometry in local coords. The 5px divider is vertical; its drag
; direction is horizontal. Both panes reserve 14px scrollbars.
exp_draw168:
 pushad
 cmp dword [gfx_width],184
 jb .done
 cmp dword [gfx_height],108
 jb .done
 mov eax,[edi+EX_SPLIT168]
 mov [exp_split_draw168],eax
 mov eax,[gfx_height]
 sub eax,38
 mov [exp_bottom168],eax
 xor ebp,ebp
.pane:
 cmp byte [exp_draw_mask169],0
 je .pane_geom169
 bt dword [exp_draw_mask169],ebp
 jnc .nextpane
.pane_geom169:
 mov eax,8
 mov ecx,[exp_split_draw168]
 sub ecx,8
 test ebp,ebp
 jz .geom
 mov eax,[exp_split_draw168]
 add eax,5
 mov ecx,[gfx_width]
 sub ecx,eax
 sub ecx,8
.geom:
 cmp ecx,30
 jb .nextpane
 mov [exp_x168],eax
 mov [exp_w168],ecx
 cmp byte [exp_draw_mask169],0
 jne .content169
 mov ebx,48
 mov esi,18
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 add eax,4
 add ebx,2
 mov esi,exp_folders168
 test ebp,ebp
 jz .heading
 mov esi,exp_contents168
.heading: call ed_label158
.content169:
 mov eax,[exp_x168]
 mov ebx,EX_Y168
 mov ecx,[exp_w168]
 mov esi,[exp_bottom168]
 sub esi,EX_Y168
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 mov eax,[exp_x168]
 add eax,[exp_w168]
 sub eax,14
 mov ebx,EX_Y168
 mov esi,[exp_bottom168]
 sub esi,EX_Y168
 sub esi,14
 mov ecx,[edi+EX_ROWS168]
 mov edx,[edi+EX_TOP168+ebp*4]
 push ebp
 mov ebp,[edi+EX_TOTAL168+ebp*4]
 call vbar_draw166
 pop ebp
 ; horizontal bar with arrows and proportional thumb
 mov eax,[exp_x168]
 mov ebx,[exp_bottom168]
 sub ebx,14
 mov ecx,[exp_w168]
 sub ecx,14
 call exp_hbar168
 xor ecx,ecx
.rows:
 cmp ecx,[edi+EX_ROWS168]
 jae .nextpane
 mov eax,[edi+EX_TOP168+ebp*4]
 add eax,ecx
 cmp eax,[edi+EX_TOTAL168+ebp*4]
 jae .nextpane
 imul ebx,ecx,18
 add ebx,EX_Y168+1
 mov edx,[exp_bottom168]
 sub edx,14
 lea esi,[ebx+18]
 cmp esi,edx
 ja .nextpane
 mov esi,ebp
 imul esi,EX_PANE168
 imul edx,ecx,EX_ROW168
 lea esi,[edi+EX_PANES168+esi]
 add esi,edx
 push ecx
 push esi
 mov eax,[exp_x168]
 inc eax
 mov ecx,[exp_w168]
 sub ecx,16
 mov esi,18
 mov dx,WIN95_HIGHLIGHT
 mov edx,[esp+4]
 add edx,[edi+EX_TOP168+ebp*4]
 cmp edx,[edi+EX_SEL168+ebp*4]
 jne .plain
 mov dx,WIN95_ACTIVE_TITLE
 jmp .fill
.plain: mov dx,WIN95_HIGHLIGHT
.fill: call gfx_fillrect
 pop esi
 ; icon + indentation. Horizontal scrolling uses character units.
 mov eax,[exp_x168]
 add eax,2
 mov ecx,[esi+100]
 shl ecx,3
 add eax,ecx
 mov edx,[edi+EX_LEFT168+ebp*4]
 shl edx,3
 sub eax,edx
 cmp eax,[exp_x168]
 jb .text
 mov ecx,[exp_x168]
 add ecx,[exp_w168]
 sub ecx,30
 cmp eax,ecx
 ja .text
 mov edx,SM_ICON_TEXT
 test dword [esi+96],16
 jz .icon
 mov edx,SM_ICON_DOCUMENTS
.icon: mov ecx,1
 call sm_icon155
.text:
 add eax,18
 cmp eax,[exp_x168]
 jge .ink
 mov edx,[exp_x168]
 sub edx,eax
 shr edx,3
 cmp edx,95
 jae .row_next
.skipchar:
 test edx,edx
 jz .clipleft
 cmp byte [esi],0
 je .row_next
 inc esi
 dec edx
 jmp .skipchar
.clipleft:
 mov eax,[exp_x168]
 add eax,2
.ink: mov ecx,[exp_x168]
 add ecx,[exp_w168]
 sub ecx,15
 xor edx,edx
 push eax
 mov eax,[esp+4]
 add eax,[edi+EX_TOP168+ebp*4]
 cmp eax,[edi+EX_SEL168+ebp*4]
 pop eax
 jne .label
 mov dx,WIN95_HIGHLIGHT
.label: add ebx,2
 call ui_menu_normal
.row_next: pop ecx
 inc ecx
 jmp .rows
.nextpane: inc ebp
 cmp ebp,2
 jb .pane
 cmp byte [exp_draw_mask169],0
 jne .done
 mov eax,[exp_split_draw168]
 mov ebx,48
 mov ecx,5
 mov esi,[exp_bottom168]
 sub esi,48
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
.done: popad
 ret
; Horizontal bar: EAX x, EBX y, ECX width, EBP pane, EDI snapshot.
exp_hbar168:
 pushad
 cmp ecx,36
 jb .done
 mov [exp_hx168],eax
 mov [exp_hw168],ecx
 mov esi,14
 mov dx,WIN95_LIGHT
 call gfx_fillrect
 call wm_sunken
 push edi
 mov edi,2
 call ed_arrow_draw162
 add eax,ecx
 sub eax,14
 mov edi,3
 call ed_arrow_draw162
 pop edi
 mov eax,[exp_hw168]
 xor edx,edx
 mov ecx,8
 div ecx
 mov ecx,eax
 mov ebx,[edi+EX_MAXLEFT168+ebp*4]
 add ebx,ecx
 mov edx,[edi+EX_LEFT168+ebp*4]
 mov eax,[exp_hw168]
 call ed_scroll_geometry162
 jnc .thumb
 mov eax,[exp_hw168]
 sub eax,28
 xor edx,edx
.thumb: mov ecx,eax
 mov eax,[exp_hx168]
 add eax,14
 add eax,edx
 mov ebx,[exp_bottom168]
 sub ebx,14
 mov esi,14
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
.done: popad
 ret

; Cache the latest trusted split at each physical window for hit testing.
; EAX handle -> EDI live window, EDX splitter left, CF invalid.
exp_target168:
 cmp eax,4
 jb .bad
 cmp eax,WM_MAX155
 ja .bad
 cmp byte [sm_window_kind155+eax-1],6
 jne .bad
 call wm_get
 jc .bad
 mov edx,[exp_split168+eax*4-4]
 cmp edx,80
 jb .bad
 cmp dword [edi+WM_W],184
 jb .bad
 cmp dword [edi+WM_H],108
 jb .bad
 clc
 ret
.bad: stc
 ret
; Click on either pane or the vertical divider. EBP owner, local ESI/EBX.
exp_click168:
 pushad
 mov eax,ebp
 call exp_target168
 jc .done
 cmp ebx,48
 jb .done
 mov eax,[edi+WM_H]
 sub eax,38
 cmp ebx,eax
 jae .done
 cmp esi,edx
 jb .left
 lea ecx,[edx+5]
 cmp esi,ecx
 jae .right
 mov [exp_capture_handle168],ebp
 mov dword [exp_capture_axis168],0
 jmp .done
.left: xor ecx,ecx
 mov eax,8
 mov edx,[exp_split168+ebp*4-4]
 jmp .pane
.right: mov ecx,1
 lea eax,[edx+5]
 mov edx,[edi+WM_W]
 sub edx,8
.pane:
 cmp esi,eax
 jb .done
 cmp esi,edx
 jae .done
 cmp ebx,EX_Y168
 jb .done
 mov [exp_click_pane168],ecx
 mov [exp_bar_start168],eax
 mov [exp_bar_end168],edx
 mov eax,[edi+WM_H]
 sub eax,52
 cmp ebx,eax
 jae .horizontal
 sub edx,14
 cmp esi,edx
 jae .vertical
 mov eax,ebx
 sub eax,EX_Y168
 xor edx,edx
 mov ecx,18
 div ecx
 cmp eax,24
 jae .done
 mov ecx,[exp_click_pane168]
 imul ecx,40
 lea ecx,[ecx+eax+200]
 mov edx,[timer_ticks]
 jmp .send
.vertical: mov ecx,[exp_click_pane168]
 add ecx,1
 mov [exp_capture_axis168],ecx
 mov [exp_capture_handle168],ebp
 call exp_scroll168
 jmp .done
.horizontal:
 mov ecx,[exp_click_pane168]
 add ecx,3
 mov [exp_capture_axis168],ecx
 mov [exp_capture_handle168],ebp
 call exp_scroll168
 jmp .done
.send: mov eax,2
 call panel_call159
 call panel_changed159
.done: popad
 ret
; Scrollbar capture. Click arrows by one item, track by proportional offset;
; dragging uses the same range and clamps, without file-system I/O.
exp_scroll168:
 pushad
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 call panel_call159
 test eax,eax
 jz .done
 mov esi,eax
 mov eax,ebp
 call wm_get
 jc .done
 mov ecx,[exp_capture_axis168]
 cmp ecx,3
 jae .horizontal
 dec ecx
 mov edx,[esi+EX_TOTAL168+ecx*4]
 sub edx,[esi+EX_ROWS168]
 jbe .done
 mov eax,[gfx_cursor_y]
 sub eax,[edi+WM_Y]
 sub eax,EX_Y168
 mov ebx,[edi+WM_H]
 sub ebx,52+EX_Y168
 mov esi,[esi+EX_TOP168+ecx*4]
 jmp .range
.horizontal: sub ecx,3
 mov edx,[esi+EX_MAXLEFT168+ecx*4]
 test edx,edx
 jz .done
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 sub eax,[exp_bar_start168]
 mov ebx,[exp_bar_end168]
 sub ebx,[exp_bar_start168]
 sub ebx,14
 mov esi,[esi+EX_LEFT168+ecx*4]
.range:
 cmp ebx,36
 jb .done
 cmp eax,14
 jl .decrement
 sub ebx,14
 cmp eax,ebx
 jge .increment
 sub eax,14
 sub ebx,14
 mul edx
 div ebx
 mov edx,eax
 jmp .send
.decrement: test esi,esi
 jz .done
 lea edx,[esi-1]
 jmp .send
.increment: cmp esi,edx
 jae .done
 lea edx,[esi+1]
.send: cmp edx,esi
 je .done
 mov ecx,[exp_capture_axis168]
 add ecx,300
 mov eax,2
 call panel_call159
 call panel_changed159
.done: popad
 ret

exp_capture168:
 pushad
 mov eax,[exp_capture_handle168]
 test eax,eax
 jz .pass
 test dword [edi+12],1
 jz .release
 cmp eax,[wm_focus]
 jne .release
 call exp_target168
 jc .release
 mov ebp,eax
 cmp dword [exp_capture_axis168],0
 jne .scroll
 mov edx,[gfx_cursor_x]
 sub edx,[edi+WM_X]
 jns .split
 xor edx,edx
.split: cmp edx,[exp_split168+ebp*4-4]
 je .used
 mov eax,2
 mov ecx,300
 call panel_call159
 call panel_changed159
 jmp .used
.scroll: call exp_scroll168
.used: popad
 stc
 ret
.release: mov dword [exp_capture_handle168],0
 mov dword [wm_button],0
 popad
 stc
 ret
.pass: popad
 clc
 ret
; EAX handle under mouse, EBP signed wheel delta.
exp_wheel168:
 pushad
 call exp_target168
 jc .pass
 mov ecx,[gfx_cursor_y]
 sub ecx,[edi+WM_Y]
 cmp ecx,EX_Y168
 jb .pass
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 cmp ecx,8
 jb .pass
 cmp ecx,[edi+WM_W]
 jae .pass
 mov ecx,[edi+WM_H]
 sub ecx,38
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,ecx
 jae .pass
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,305
 cmp ecx,edx
 jb .send
 inc ebx
.send: imul edx,ebp,-3
 mov ebp,eax
 mov ecx,ebx
 mov eax,2
 call panel_call159
 call panel_changed159
 popad
 stc
 ret
.pass: popad
 clc
 ret
exp_folders168 db 'All Folders',0
exp_contents168 db 'Contents',0
align 4
exp_draw_mask169 dd 0 ; zero = full client, bits 0/1 = dirty panes
exp_split168 times WM_MAX155 dd 0
exp_split_draw168 dd 0
exp_bottom168 dd 0
exp_x168 dd 0
exp_w168 dd 0
exp_hx168 dd 0
exp_hw168 dd 0
exp_capture_handle168 dd 0
exp_capture_axis168 dd 0
exp_click_pane168 dd 0
exp_bar_start168 dd 0
exp_bar_end168 dd 0
