; Private process presentation protocol. Kernel draws validated snapshots only.
PN_MODE equ 24
PN_NET_CLOSED236 equ 4
PN_ADAPTER equ 28
PN_AVAILABLE equ 32
PN_AUTO equ 36
PN_FOCUS equ 40
PN_HELP equ 44
PN_SELECTED equ 48
PN_FIELDS equ 52
PN_STATUS equ 132
PN_LINES equ 228
; Bounded Display Settings menu descriptor follows the panel snapshot.
PN_DMENU358 equ 804
DM_HEAD358 equ PN_DMENU358+8
DM_LABEL358 equ DM_HEAD358+2*24
DM_KEY358 equ DM_LABEL358+2*24
DM_CMD358 equ DM_KEY358+2*24
; The FTP pages, account actions and close prompt use the same TButtons.
PN_FTP_PAGE234 equ PN_LINES+528
PN_FTP_BUTTON234 equ 0x10000
PN_FTP_LEFT234 equ 12
PN_FTP_STEP234 equ 76
PN_FTP_TOP234 equ 50
PN_FTP_BOTTOM234 equ 220
PN_FTP_PROMPT234 equ 130
DOS_COLS164 equ 804
DOS_ROWS164 equ 808
DOS_CARETX164 equ 812
DOS_CARETY164 equ 816
DOS_CELLS164 equ 820
DOS_SCROLL166 equ DOS_CELLS164+8192
DOS_MAX166 equ DOS_SCROLL166+4
DOS_CELL164 equ 7
DOS_LINE164 equ 10

panel_kind159:
 cmp eax,4
 jb .no
 cmp eax,WM_MAX155
 ja .no
 cmp byte [sm_window_kind155+eax-1],3
 jb .no
 cmp byte [sm_window_kind155+eax-1],14
 je .no
 cmp byte [sm_window_kind155+eax-1],20
 jbe .valid357
 cmp byte [sm_window_kind155+eax-1],22
 jne .no
.valid357:
 clc
 ret
.no: stc
 ret

panel_call159:
 cmp byte [comp_ready],1
 jne .bad
 push edi
 mov [panel_req159],eax
 mov [panel_req159+4],ebp
 mov [panel_req159+8],ecx
 mov [panel_req159+12],edx
 movzx eax,byte [sm_window_kind155+ebp-1]
 mov [panel_req159+16],eax
 mov edi,panel_req159
 call ul_panel159
 pop edi
 cmp byte [sm_window_kind155+ebp-1],10
 jne .paint_title247
 mov dword [display_menu358+ebp*4-4],0
 cmp eax,1
 jbe .paint_title247
 cmp eax,-1
 je .paint_title247
 cmp dword [eax+PN_HELP],1
 jne .paint_title247
 cmp byte [eax+DM_HEAD358],0
 je .paint_title247
 mov [display_menu358+ebp*4-4],eax
.paint_title247:
 cmp byte [sm_window_kind155+ebp-1],19
 jne .normal247
 cmp eax,1
 jb .normal247
 cmp eax,-1
 je .normal247
 pushad
 lea esi,[eax+PN_STATUS]
 mov eax,ebp
 call wm_get
 jc .title247
 mov [edi+WM_TITLE],esi
.title247:
 popad
.normal247:
 cmp eax,-1
 jne .done
.bad: xor eax,eax
.done: ret

panel_reset159:
 pushad
 call panel_kind159
 jc .done
 mov ebp,eax
 xor eax,eax
 xor ecx,ecx
 xor edx,edx
 call panel_call159
 test eax,eax
 jz .failed
 cmp byte [sm_window_kind155+ebp-1],10
 jne .done
 cmp dword [eax+PN_HELP],1
 jne .done
 ; The validated DISPLAY marker selects the taller properties dialog.
 mov eax,ebp
 call wm_get
 jc .done
 mov ecx,[comp_work_h352]
 cmp ecx,DP_HEIGHT356
 jb .done
 sub ecx,DP_HEIGHT356
 mov dword [edi+WM_H],DP_HEIGHT356
 cmp [edi+WM_Y],ecx
 jbe .done
 mov [edi+WM_Y],ecx
 jmp .done
.failed:
 mov eax,ebp
 call wm_destroy
.done: popad
 ret

panel_release159:
 pushad
 call panel_kind159
 jc .done
 mov ebp,eax
 mov byte [mdi_work242+ebp-1],0
 mov byte [mdi_limit242+ebp-1],0
 mov eax,7
 xor ecx,ecx
 xor edx,edx
 call panel_call159
.done: popad
 ret

panel_draw159:
 pushad
 mov [btn_paint167],ebp
 mov eax,ebp
 call panel_kind159
 jc .pass
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 cmp byte [sm_window_kind155+ebp-1],17
 jae .view237
 cmp byte [sm_window_kind155+ebp-1],8
 je .view237
 cmp byte [sm_window_kind155+ebp-1],6
 jne .not_exp168
.view237:
 mov ecx,[gfx_width]
 mov edx,[gfx_height]
 jmp .request164
.not_exp168:
 cmp byte [sm_window_kind155+ebp-1],7
 jne .request164
 ; Actual inner rectangle, not fixed 47x12. No unsigned underflow.
 mov eax,[gfx_width]
 sub eax,26
 jbe .used
 xor edx,edx
 mov ecx,DOS_CELL164
 div ecx
 push eax
 mov eax,[gfx_height]
 sub eax,66
 jbe .small164
 xor edx,edx
 mov ecx,DOS_LINE164
 div ecx
 test eax,eax
 jnz .rows164
.small164: mov eax,1
.rows164: mov edx,eax
 pop ecx
 test ecx,ecx
 jnz .request_dos164
 mov ecx,1
.request_dos164: mov eax,1
.request164:
 call panel_call159
 test eax,eax
 jz .used
 mov edi,eax
 cmp dword [gfx_height],48
 jbe .used
 mov eax,4
 mov ebx,44
 mov ecx,[gfx_width]
 sub ecx,8
 mov esi,[gfx_height]
 sub esi,48
 mov dx,WIN95_FACE
 call gfx_fillrect
 cmp byte [sm_window_kind155+ebp-1],6
 jae .app160
 cmp byte [sm_window_kind155+ebp-1],5
 je .registry
 cmp byte [sm_window_kind155+ebp-1],4
 je .help
 ; A completed close is never a live adapter overview.
 cmp dword [edi+PN_MODE],PN_NET_CLOSED236
 je .used
 cmp dword [edi+PN_MODE],1
 je .dialog
 cmp dword [edi+PN_MODE],3
 je .ftp233
 xor ebp,ebp
.card:
 imul eax,ebp,198
 add eax,12
 mov ebx,55
 mov ecx,184
 mov esi,76
 mov dx,WIN95_FACE
 call gfx_fillrect
 cmp ebp,[edi+PN_SELECTED]
 jne .icon
 call wm_sunken
.icon:
 add eax,12
 add ebx,8
 mov ecx,2
 mov edx,SM_ICON_NETWORK
 call sm_icon155
 add eax,40
 add ebx,5
 mov esi,panel_card1
 test ebp,ebp
 jz .name
 mov esi,panel_card2
.name: call ed_label158
 bt [edi+PN_AVAILABLE],ebp
 jc .nextcard
 add ebx,19
 mov esi,panel_unavailable
 call ed_label158
.nextcard: inc ebp
 cmp ebp,2
 jb .card
 mov eax,12
 mov ebx,148
 mov esi,ftp_title233
 call ed_button158
 jmp .status
.ftp233:
 ; GSET projects five values, five labels, title and page/focus.
 cmp byte [edi+PN_FTP_PAGE234],3
 jne .ftp_page234
 mov eax,PN_FTP_LEFT234
 mov ebx,76
 mov esi,ftp_close234
 call ed_label158
 mov ebx,99
 mov esi,ftp_question234
 call ed_label158
 xor ebp,ebp
.prompt234:
 imul eax,ebp,PN_FTP_STEP234
 add eax,PN_FTP_LEFT234
 mov ebx,PN_FTP_PROMPT234
 mov esi,[ftp_choices234+ebp*4]
 call ed_button158
 inc ebp
 cmp ebp,3
 jb .prompt234
 jmp .status
.ftp_page234:
 mov eax,12
 mov ebx,74
 lea esi,[edi+PN_LINES+480]
 call ed_label158
 xor ebp,ebp
.ftp_row:
 imul eax,ebp,PN_FTP_STEP234
 add eax,PN_FTP_LEFT234
 mov ebx,PN_FTP_TOP234
 mov esi,[ftp_tabs233+ebp*4]
 call ed_button158
 cmp byte [edi+PN_FTP_PAGE234],2
 jne .ftp_field
 cmp ebp,4
 jae .ftp_field
 mov ebx,PN_FTP_BOTTOM234
 mov esi,[ftp_users233+ebp*4]
 call ed_button158
.ftp_field:
 imul esi,ebp,48
 lea esi,[edi+PN_LINES+240+esi]
 cmp byte [esi],0
 je .ftp_next
 imul ebx,ebp,24
 add ebx,97
 mov eax,12
 call ed_label158
 movzx ecx,byte [edi+PN_LINES+529]
 cmp ecx,ebp
 jne .ftp_box
 mov eax,126
 mov ecx,3
 mov esi,14
 mov dx,0x0010
 call gfx_fillrect
.ftp_box:
 mov eax,132
 sub ebx,3
 mov ecx,260
 mov esi,20
 mov dx,WIN95_HIGHLIGHT
 cmp byte [edi+PN_FTP_PAGE234],0
 jne .ftp_fill
 cmp ebp,2
 jb .ftp_fill
 mov dx,WIN95_FACE
.ftp_fill:
 call gfx_fillrect
 call wm_sunken
 add eax,4
 add ebx,3
 imul esi,ebp,48
 lea esi,[edi+PN_LINES+esi]
 mov ecx,389
 xor edx,edx
 call ui_menu_normal
.ftp_next:
 inc ebp
 cmp ebp,5
 jb .ftp_row
 jmp .status
.dialog:
 mov ecx,31
 call net_fields222
 mov eax,16
 mov ebx,202
 mov edx,[edi+PN_AUTO]
 call ctlcheck158
 mov eax,34
 mov ebx,201
 mov esi,panel_auto
 call ed_label158
 mov eax,16
 mov ebx,228
 mov esi,panel_ok
 call ed_button158
 mov eax,90
 mov esi,panel_cancel
 call ed_button158
 mov eax,164
 mov esi,panel_help
 call ed_button158
 jmp .status
.app160:
 cmp byte [sm_window_kind155+ebp-1],10
 jne .regular354
 cmp dword [edi+PN_HELP],1
 jne .regular354
 call display_draw354
 jmp .status
.regular354:
 cmp byte [sm_window_kind155+ebp-1],17
 jb .classic240
 mov al,[edi+PN_HELP]
 mov [mdi_work242+ebp-1],al
 call mdi_draw240
 jmp .used
.classic240:
 cmp byte [sm_window_kind155+ebp-1],15
 jne .not_mixer190
 call mixer_draw190
 jmp .status
.not_mixer190:
 cmp byte [sm_window_kind155+ebp-1],9
 jne .not_cal168
 call cal_draw168
 jmp .status
.not_cal168:
 cmp byte [sm_window_kind155+ebp-1],6
 jne .not_exp_draw168
 mov eax,[edi+EX_SPLIT168]
 mov [exp_split168+ebp*4-4],eax
 call exp_draw168
 jmp .status
.not_exp_draw168:
 ; DOS uses a black fixed-cell client. Other applications use UI labels.
 cmp byte [sm_window_kind155+ebp-1],7
 jne .app_list160
 mov eax,6
 mov ebx,44
 mov ecx,[gfx_width]
 sub ecx,26
 mov esi,[gfx_height]
 sub esi,66
 jbe .status
 xor edx,edx
 cmp dword [edi+PN_AUTO],1
 jne .dos_bg296
 mov dx,0x0010
.dos_bg296:
 call gfx_fillrect
 xor ecx,ecx
.dosline160:
 cmp ecx,[edi+DOS_ROWS164]
 jae .dos_caret164
 mov eax,6
 imul ebx,ecx,DOS_LINE164
 add ebx,46
 imul esi,ecx,128
 lea esi,[edi+DOS_CELLS164+esi]
 mov dx,0xc618
 call dos_text164
 inc ecx
 jmp .dosline160
.dos_caret164:
 pushad
 mov eax,[gfx_width]
 sub eax,20
 mov ebx,44
 mov esi,[gfx_height]
 sub esi,66
 mov ecx,[edi+DOS_ROWS164]
 mov ebp,[edi+DOS_MAX166]
 add ebp,ecx
 mov edx,[edi+DOS_MAX166]
 sub edx,[edi+DOS_SCROLL166]
 call vbar_draw166
 popad
 mov ecx,[edi+DOS_CARETY164]
 cmp ecx,[edi+DOS_ROWS164]
 jae .status
 imul ebx,ecx,DOS_LINE164
 add ebx,46
 imul eax,[edi+DOS_CARETX164],DOS_CELL164
 add eax,6
 mov ecx,1
 mov esi,8
 mov dx,0xc618
 call gfx_fillrect
 jmp .status
.app_list160:
 cmp byte [sm_window_kind155+ebp-1],8
 jne .legacy_list237
 cmp dword [edi+PN_MODE],0
 jne .legacy_list237
 call font_list_draw237
 jmp .status
.legacy_list237:
 mov eax,8
 mov ebx,48
 mov ecx,[gfx_width]
 sub ecx,16
 mov esi,[gfx_height]
 sub esi,72
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 cmp byte [sm_window_kind155+ebp-1],8
 jne .app_rows160
 cmp dword [edi+804+4096],1
 jne .app_rows160
 push ebp
 lea ebp,[edi+804]
 mov eax,220
 mov ebx,62
 mov ecx,64
 mov esi,64
 xor edx,edx
 call gfx_alpha_mask
 pop ebp
.app_rows160:
 xor ecx,ecx
.approw160:
 mov eax,12
 imul ebx,ecx,16
 add ebx,50
 imul esi,ecx,48
 lea esi,[edi+PN_LINES+esi]
 push ecx
 xor edx,edx
 cmp byte [sm_window_kind155+ebp-1],6
 je .select160
 cmp byte [sm_window_kind155+ebp-1],16
 je .select160
 cmp byte [sm_window_kind155+ebp-1],8
 jne .ink160
.select160:
 cmp dword [edi+PN_MODE],0
 jne .ink160
 cmp ecx,[edi+PN_SELECTED]
 jne .ink160
 push esi
 mov ecx,[gfx_width]
 sub ecx,24
 mov esi,16
 mov dx,0x0010
 call gfx_fillrect
 pop esi
 mov dx,0xffff
.ink160:
 mov ecx,[gfx_width]
 sub ecx,8
 call ui_menu_normal
 pop ecx
 inc ecx
 cmp byte [sm_window_kind155+ebp-1],8
 jne .allrows168
 cmp dword [edi+PN_MODE],1
 jne .allrows168
 cmp ecx,4
 jb .approw160
 call font_samples_draw168
 jmp .status
.allrows168:
 cmp ecx,12
 jb .approw160
 jmp .status

.registry:
 mov eax,8
 mov ebx,48
 mov ecx,184
 mov esi,216
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 mov eax,196
 mov ecx,[gfx_width]
 sub ecx,204
 call gfx_fillrect
 mov eax,12
 mov ebx,50
 mov esi,reg_tree160
 call ed_label158
 mov eax,200
 mov esi,reg_values160
 call ed_label158
 xor ebp,ebp
.regline:
 imul ebx,ebp,16
 add ebx,68
 cmp ebp,[edi+PN_SELECTED]
 jne .regtext
 mov eax,9
 mov ecx,181
 mov esi,16
 mov dx,0x0010
 call gfx_fillrect
.regtext:
 mov eax,12
 mov ecx,190
 imul esi,ebp,48
 lea esi,[edi+PN_LINES+esi]
 xor edx,edx
 cmp ebp,[edi+PN_SELECTED]
 jne .regink
 mov dx,0xffff
.regink: call ui_menu_normal
 mov eax,200
 mov ecx,[gfx_width]
 sub ecx,8
 imul esi,ebp,48
 lea esi,[edi+PN_LINES+24+esi]
 xor edx,edx
 call ui_menu_normal
 inc ebp
 cmp ebp,12
 jb .regline
 jmp .status
.help:
 xor ebp,ebp
.line:
 mov eax,12
 imul ebx,ebp,16
 add ebx,54
 imul esi,ebp,48
 lea esi,[edi+PN_LINES+esi]
 call ed_label158
 inc ebp
 cmp ebp,12
 jb .line
 mov eax,16
 mov ebx,252
 mov esi,panel_prev
 call ed_button158
 mov eax,90
 mov esi,panel_next
 call ed_button158
.status:
 ; Classic recessed status line across the client width.
 mov eax,5
 mov ebx,[gfx_height]
 sub ebx,23
 mov ecx,[gfx_width]
 sub ecx,10
 jbe .used
 mov esi,19
 mov dx,WIN95_SHADOW
 call gfx_fillrect
 mov eax,6
 mov ebx,[gfx_height]
 sub ebx,22
 mov ecx,[gfx_width]
 sub ecx,12
 jbe .used
 mov esi,17
 mov dx,WIN95_FACE
 call gfx_fillrect
 mov eax,10
 mov ebx,[gfx_height]
 sub ebx,19
 lea esi,[edi+PN_STATUS]
 call ed_label158
.used: popad
 stc
 ret
.pass: popad
 clc
 ret
; EAX handle, EDI window record; only client clicks arrive here.
panel_click159:
 pushad
 call panel_kind159
 jc .pass
 mov ebp,eax
 cmp byte [sm_window_kind155+ebp-1],17
 jb .classic240
 mov eax,2
 call mdi_pointer240
 jmp .used
.classic240:
 mov esi,[gfx_cursor_x]
 sub esi,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 call panel_call159
 test eax,eax
 jz .used
 mov edi,eax
 cmp byte [sm_window_kind155+ebp-1],6
 jae .app160
 cmp byte [sm_window_kind155+ebp-1],5
 je .registry
 cmp byte [sm_window_kind155+ebp-1],4
 je .help
 ; A completed close is never a live adapter overview.
 cmp dword [edi+PN_MODE],PN_NET_CLOSED236
 je .used
 cmp dword [edi+PN_MODE],1
 je .dialog
 cmp dword [edi+PN_MODE],3
 jne .ftp_open
 ; Capture only live buttons. Use the very same local rectangle for
 ; drawing and tracking, including the ten-pixel gaps between columns.
 mov ecx,1
 mov edx,5
 mov eax,PN_FTP_TOP234
 cmp byte [edi+PN_FTP_PAGE234],3
 jne .ftp_normal234
 mov edx,3
 mov eax,PN_FTP_PROMPT234
 jmp .ftp_buttons234
.ftp_normal234:
 cmp ebx,PN_FTP_TOP234+20
 jb .ftp_buttons234
 cmp ebx,PN_FTP_BOTTOM234
 jb .ftp_fields234
 cmp byte [edi+PN_FTP_PAGE234],2
 jne .used
 mov eax,PN_FTP_BOTTOM234
 mov ecx,6
 mov edx,4
.ftp_buttons234:
 sub ebx,eax
 cmp ebx,20
 jae .used
 mov ebx,eax
 mov eax,esi
 sub eax,PN_FTP_LEFT234
 jb .used
 mov esi,edx
 xor edx,edx
 push ecx
 mov ecx,PN_FTP_STEP234
 div ecx
 pop ecx
 cmp eax,esi
 jae .used
 cmp edx,66
 jae .used
 add ecx,eax
 add ecx,PN_FTP_BUTTON234
 imul edx,eax,PN_FTP_STEP234
 add edx,PN_FTP_LEFT234
 mov eax,ebp
 jmp .arm167
.ftp_fields234:
 cmp esi,132
 jb .used
 cmp esi,392
 jae .used
 cmp ebx,94
 jb .used
 cmp ebx,190
 jb .ftp_text234
 cmp ebx,210
 jae .used
 cmp byte [edi+PN_LINES+432],0
 je .used
 mov eax,ebp
 mov edx,132
 mov ebx,190
 mov ecx,PN_FTP_BUTTON234+24
 mov esi,2
 call btn_arm167
 mov dword [btn_w168],260
 jmp .used
.ftp_text234:
 mov ecx,esi
 mov edx,ebx
 jmp .event233
.ftp_open:
 cmp ebx,148
 jb .adapter233
 cmp ebx,168
 jae .used
 cmp esi,12
 jb .used
 cmp esi,78
 jae .used
 mov ecx,12
 mov edx,12
 mov ebx,148
 mov eax,ebp
 jmp .arm167
.adapter233:
 cmp ebx,55
 jb .used
 cmp ebx,131
 jae .used
 cmp esi,12
 jb .used
 mov ecx,10
 cmp esi,196
 jb .send
 cmp esi,210
 jb .used
 cmp esi,394
 jae .used
 inc ecx
 jmp .send
.dialog:
 cmp ebx,52
 jb .used
 cmp ebx,192
 jae .check
 cmp esi,144
 jb .used
 cmp esi,364
 jae .used
 mov eax,ebx
 sub eax,52
 xor edx,edx
 mov ecx,28
 div ecx
 cmp edx,20
 jae .used
 lea ecx,[eax+20]
 jmp .send
.check:
 cmp ebx,201
 jb .used
 cmp ebx,222
 jae .buttons
 cmp esi,16
 jb .used
 cmp esi,122
 jae .used
 mov ecx,4
 mov eax,ebp
 mov edx,16
 mov ebx,201
 mov esi,2
 call btn_arm167
 mov dword [btn_w168],106
 mov dword [btn_h168],21
 jmp .used
.buttons:
 cmp ebx,228
 jb .used
 cmp ebx,248
 jae .used
 jmp .buttonx
.app160:
 cmp byte [sm_window_kind155+ebp-1],10
 jne .regular354
 cmp dword [edi+PN_HELP],1
 jne .regular354
 push edi
 mov eax,ebp
 call wm_get
 jc .invalid354
 mov ecx,[edi+WM_W]
 mov edx,[edi+WM_H]
 pop edi
 call display_hit354
 test ecx,ecx
 jz .used
 cmp ecx,323
 jne .display_action355
 mov eax,ebp
 call wm_destroy
 mov byte [comp_dirty],1
 jmp .used
.display_action355:
 mov eax,2
 xor edx,edx
 call panel_call159
 call panel_changed159
 jmp .used
.invalid354:
 pop edi
 jmp .used
.regular354:
 cmp byte [sm_window_kind155+ebp-1],15
 jne .not_mixer190
 ; x/y relative to window. Select row and edit left/right or mute.
 cmp ebx,70
 jb .used
 cmp ebx,268
 jae .used
 sub ebx,70
 mov eax,ebx
 xor edx,edx
 mov ecx,18
 div ecx
 imul ecx,eax,4
 xor edx,edx
 cmp esi,150
 jb .mix_send190
 cmp esi,250
 jb .mix_left190
 cmp esi,260
 jb .mix_send190
 cmp esi,360
 jb .mix_right190
 cmp esi,374
 jb .mix_send190
 cmp esi,398
 jae .mix_send190
 add ecx,3
 jmp .mix_send190
.mix_left190:
 inc ecx
 lea edx,[esi-150]
 jmp .mix_send190
.mix_right190:
 add ecx,2
 lea edx,[esi-260]
.mix_send190:
 mov eax,2
 call panel_call159
 call panel_changed159
 jmp .used
.not_mixer190:
 cmp byte [sm_window_kind155+ebp-1],7
 jne .not_dos166
 ; Local coordinates from the actual window, not the snapshot.
 mov eax,ebp
 call wm_get
 mov eax,[edi+WM_W]
 sub eax,20
 cmp esi,eax
 jb .used
 add eax,14
 cmp esi,eax
 jae .used
 cmp ebx,44
 jb .used
 mov eax,[edi+WM_H]
 sub eax,22
 cmp ebx,eax
 jae .used
 mov eax,ebp
 call dos_scroll_start166
 jmp .used
.not_dos166:
 cmp byte [sm_window_kind155+ebp-1],9
 jne .not_calc168
 call cal_click168
 jmp .used
.not_calc168:
 cmp byte [sm_window_kind155+ebp-1],6
 jne .not_explorer168
 call exp_click168
 jmp .used
.not_explorer168:
 cmp byte [sm_window_kind155+ebp-1],16
 je .list160
 cmp byte [sm_window_kind155+ebp-1],8
 jne .used
 cmp dword [edi+PN_MODE],0
 jne .used
 call font_click237
 jmp .used
.list160:
 cmp esi,8
 jb .used
 cmp ebx,50
 jb .used
 cmp ebx,242
 jae .used
 sub ebx,50
 shr ebx,4
 lea ecx,[ebx+10]
 jmp .send
.registry:
 cmp esi,8
 jb .used
 cmp esi,192
 jae .used
 cmp ebx,68
 jb .used
 cmp ebx,260
 jae .used
 sub ebx,68
 shr ebx,4
 lea ecx,[ebx+10]
 jmp .send
.help:
 cmp ebx,252
 jb .used
 cmp ebx,272
 jae .used
 cmp esi,156
 jae .used
.buttonx:
 cmp esi,16
 jb .used
 mov ecx,1
 cmp esi,82
 jb .capture167
 inc ecx
 cmp esi,90
 jb .used
 cmp esi,156
 jb .capture167
 inc ecx
 cmp esi,164
 jb .used
 cmp esi,230
 jae .used
.capture167:
 mov eax,ebp
 mov edx,ecx
 dec edx
 imul edx,74
 add edx,16
 mov ebx,228
 cmp byte [sm_window_kind155+ebp-1],4
 jne .arm167
 mov ebx,252
.arm167:
 mov esi,2
 call btn_arm167
 jmp .used
.send:
 mov edx,[timer_ticks]
.event233:
 mov eax,2
 call panel_call159
 call panel_changed159
.used: popad
 stc
 ret
.pass: popad
 clc
 ret

panel_key159:
 pushad
 mov eax,ebp
 call panel_kind159
 jc .pass
 ; A keyboard page change cannot turn a held button into another action.
 cmp byte [sm_window_kind155+ebp-1],3
 jne .send234
 call btn_cancel167
.send234:
 mov eax,3
 mov ecx,[edi+8]
 mov edx,[edi+4]
 cmp byte [sm_window_kind155+ebp-1],17
 jb .send_key242
 ; Swallow typematic keeps at the same end before crossing Ring 3.
 test dword [edi+12],16
 jz .send_allowed242
 cmp dl,[mdi_limit242+ebp-1]
 jne .send_allowed242
 test dl,dl
 jnz .consumed242
.send_allowed242:
 movzx ebx,byte [edi+12]
 shl ebx,8
 or edx,ebx
.send_key242:
 call panel_call159
 test eax,eax
 jz .changed242
 cmp byte [sm_window_kind155+ebp-1],17
 jb .changed242
 mov ebx,[edi+4]
 cmp ebx,[eax+PN_ADAPTER]
 jne .changed242
 cmp ebx,0x48
 je .prune242
 cmp ebx,0x50
 jne .changed242
.prune242:
 mov edx,[edi+12]
 pushfd
 cli
 call input_prune_repeat194
 popfd
.changed242:
 call panel_changed159
.consumed242:
 popad
 stc
 ret
.pass: popad
 clc
 ret

panel_changed159:
 test eax,eax
 jz .dirty
 cmp byte [sm_window_kind155+ebp-1],17
 jb .standard240
 cmp byte [sm_window_kind155+ebp-1],17
 jne .notify247
 cmp dword [eax+PN_MODE],3
 jne .notify247
 pushad
 mov eax,19
 call sm_action155
 popad
 jmp .dirty
.notify247:
 cmp byte [sm_window_kind155+ebp-1],19
 jne .normal254
 cmp dword [eax+PN_MODE],5
 jne .normal254
 pushad
 mov eax,5
 call sm_action155
 popad
 jmp .dirty
.normal254:
 cmp dword [eax+PN_MODE],4
 je .dirty
 cmp dword [eax+PN_MODE],1
 jne mdi_changed242
 mov eax,ebp
 call wm_destroy
 mov byte [comp_dirty],1
 ret
.standard240:
 cmp byte [sm_window_kind155+ebp-1],9
 jne .other239
 mov edx,0x40000000
 jmp cal_mark239
.other239:
 cmp byte [sm_window_kind155+ebp-1],6
 jne .not_scroll169
 cmp dword [panel_req159],2
 jne .not_scroll169
 mov ecx,[panel_req159+8]
 cmp ecx,200
 jb .not_scroll169
 cmp ecx,224
 jae .scroll_action238
 cmp dword [eax+PN_AVAILABLE],2
 je .not_scroll169
 mov ecx,301
 jmp exp_mark169
.scroll_action238:
 cmp ecx,301
 jb .not_scroll169
 cmp ecx,306
 ja .not_scroll169
 jmp exp_mark169
.not_scroll169:
 cmp byte [sm_window_kind155+ebp-1],8
 jne .not_font237
 call font_changed237
 ret
.not_font237:
 cmp byte [sm_window_kind155+ebp-1],3
 jne .not_net222
 cmp dword [eax+PN_MODE],PN_NET_CLOSED236
 jne .net_live234
 mov eax,ebp
 call wm_destroy
 mov byte [comp_dirty],1
 ret
.net_live234:
 cmp dword [eax+PN_MODE],1
 jne .not_net222
 movzx ecx,byte [eax+PN_LINES+1]
 test ecx,ecx
 jnz net_mark222
.not_net222:
 cmp byte [sm_window_kind155+ebp-1],7
 jne .launch_check160
 cmp dword [eax+PN_MODE],1
 jne .launch_check160
 mov eax,ebp
 call wm_destroy
 mov byte [comp_dirty],1
 ret
.launch_check160:
 cmp dword [eax+PN_MODE],2
 jne .help159
 push edi
 lea edi,[eax+PN_STATUS]
 call ul_launch160
 pop edi
 cmp eax,-2
 jne .not_text160
 call launch_message160
 jmp .clear160
.not_text160:
 test eax,eax
 jz .unknown160
 cmp eax,-1
 je .unknown160
 mov esi,eax
 mov eax,13
 call sm_action155
 jmp .clear160
.unknown160:
 cmp byte [sm_window_kind155+ebp-1],7
 jne .clear160
 mov eax,2
 mov ecx,99
 xor edx,edx
 call panel_call159
.clear160:
 push edi
 xor edi,edi
 call ul_launch160
 pop edi
 jmp .dirty
.help159:
 cmp dword [eax+PN_HELP],1
 jne .dirty
 ; DISPLAY uses this supervisor-owned marker to select its renderer.
 cmp byte [sm_window_kind155+ebp-1],10
 je .dirty
 mov eax,5
 call sm_action155
.dirty:
 mov eax,ebp
 cmp byte [sm_window_kind155+ebp-1],7
 jne .normal164
 call ed_mark161
 ret
.normal164:
 call wm_geometry_dirty
 ret
net_fields222:
 pushad
 mov [net_draw_mask222],ecx
 xor ebp,ebp
.field:
 bt dword [net_draw_mask222],ebp
 jnc .nextfield
 mov eax,12
 imul ebx,ebp,28
 add ebx,54
 mov esi,[panel_labels159+ebp*4]
 call ed_label158
 ; Clear the previous focus marker before painting the field.
 mov eax,140
 mov ecx,2
 mov esi,16
 mov dx,WIN95_FACE
 call gfx_fillrect
 mov eax,144
 sub ebx,2
 mov ecx,220
 mov esi,20
 mov dx,WIN95_HIGHLIGHT
 cmp dword [edi+PN_AUTO],0
 je .fill
 mov dx,WIN95_FACE
.fill: call gfx_fillrect
 call wm_sunken
 add eax,4
 add ebx,2
 mov esi,ebp
 shl esi,4
 lea esi,[edi+PN_FIELDS+esi]
 mov ecx,360
 xor edx,edx
 cmp dword [edi+PN_AUTO],0
 je .ink
 mov dx,WIN95_SHADOW
.ink: call ui_menu_normal
 cmp dword [edi+PN_AUTO],0
 jne .nextfield
 cmp ebp,[edi+PN_FOCUS]
 jne .nextfield
 mov eax,[btn_paint167]
 cmp eax,[wm_focus]
 jne .nextfield
 ; Show selected input with a blue marker beside its left border.
 mov eax,140
 mov ecx,2
 mov esi,16
 mov dx,0x0010
 call gfx_fillrect
 ; Use the same font advance as the text, not a fixed pixel width.
 movzx ecx,byte [edi+PN_LINES]
 cmp ecx,15
 jbe .count
 mov ecx,15
.count:
 mov esi,ebp
 shl esi,4
 lea esi,[edi+PN_FIELDS+esi]
 xor eax,eax
.copy:
 cmp eax,ecx
 jae .endprefix
 mov dl,[esi+eax]
 test dl,dl
 jz .endprefix
 mov [net_caret_buf222+eax],dl
 inc eax
 jmp .copy
.endprefix:
 mov byte [net_caret_buf222+eax],0
 mov esi,net_caret_buf222
 call ui_menu_width153
 add eax,148
 cmp eax,360
 jae .nextfield
 mov ecx,1
 mov esi,16
 xor edx,edx
 call gfx_fillrect
.nextfield: inc ebp
 cmp ebp,5
 jb .field
 popad
 ret
%include "netfields222.asm"
align 4
ftp_choices234 dd ftp_save233,ftp_discard234,ftp_back234
ftp_close234 db 'FTP Server  /  Unsaved changes',0
ftp_question234 db 'Save changes to the registry before closing?',0
ftp_discard234 db 'Discard',0
ftp_back234 db 'Back',0
ftp_tabs233 dd ftp_main233,ftp_pasv233,ftp_accounts233,ftp_save233,panel_cancel
ftp_users233 dd panel_prev,panel_next,ftp_add233,ftp_delete233
ftp_title233 db 'FTP Server',0
ftp_main233 db 'Server',0
ftp_pasv233 db 'PASV',0
ftp_accounts233 db 'Users',0
ftp_save233 db 'Save',0
ftp_add233 db 'Add',0
ftp_delete233 db 'Delete',0
panel_req159 times 5 dd 0
display_menu358 times WM_MAX155 dd 0
panel_labels159 dd panel_ip,panel_mask,panel_gateway,panel_dns1,panel_dns2
panel_title159 db 'Network Settings',0
panel_card1 db 'Network adapter 1',0
panel_card2 db 'Network adapter 2',0
panel_unavailable db 'Unavailable',0
panel_ip db 'IP address',0
panel_mask db 'Network mask',0
panel_gateway db 'Gateway',0
panel_dns1 db 'Primary DNS',0
panel_dns2 db 'Secondary DNS',0
panel_auto db 'Automatic',0
panel_ok db 'OK',0
panel_cancel db 'Cancel',0
panel_help db 'Help',0
panel_prev db 'Previous',0
panel_next db 'Next',0

reg_tree160 db "Registry tree",0
reg_values160 db "Name : Data",0

; 6x8 raster of the original 5x7 console glyph, 7px advance.
; All input and target registers are preserved; clipping is per pixel.
dos_text164:
 pushad
 ; Every cell is completely inside the target; direct row stores avoid
 ; one gfx_setpixel/pushad per set pixel.
 lea ecx,[ebx+8]
 cmp ecx,[gfx_height]
 ja .done
.char:
 lea ecx,[eax+6]
 cmp ecx,[gfx_width]
 ja .done
 movzx edi,byte [esi]
 inc esi
 test edi,edi
 jz .done
 cmp edi,32
 je .space
 push esi
 push ebx
 xor ecx,ecx
.find:
 cmp byte [gfx_font_chars+ecx],0
 je .skip
 movzx ebp,byte [gfx_font_chars+ecx]
 cmp ebp,edi
 je .glyph
 inc ecx
 jmp .find
.glyph:
 imul ecx,7
 lea esi,[gfx_font_rows+ecx]
 xor ebp,ebp
.row:
 mov ecx,ebp
 cmp ecx,4
 jb .source
 dec ecx
.source:
 movzx ecx,byte [esi+ecx]
 call gfx_address
 jc .skip
 test ecx,16
 jz .p1
 mov [edi],dx
.p1: test ecx,8
 jz .p2
 mov [edi+2],dx
.p2: test ecx,4
 jz .p3
 mov [edi+4],dx
 mov [edi+6],dx
.p3: test ecx,2
 jz .p4
 mov [edi+8],dx
.p4: test ecx,1
 jz .nextrow
 mov [edi+10],dx
.nextrow:
 inc ebx
 inc ebp
 cmp ebp,8
 jb .row
.skip:
 pop ebx
 pop esi
.space:
 add eax,DOS_CELL164
 jmp .char
.done: popad
 ret

; Win95 face, sunken stereo tracks and checked mute boxes.
mixer_draw190:
 pushad
 mov eax,12
 mov ebx,50
 mov esi,mixer_head190
 call ed_label158
 xor ebp,ebp
.row:
 imul esi,ebp,48
 lea esi,[edi+PN_LINES+esi]
 cmp byte [esi],0
 je .next
 mov eax,12
 imul ebx,ebp,18
 add ebx,70
 call ed_label158
 push edi
 imul edi,ebp,48
 add edi,[esp]
 add edi,PN_LINES
 mov eax,150
 mov ecx,100
 mov esi,12
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 movzx ecx,byte [edi+44]
 test ecx,ecx
 jz .right
 add eax,1
 add ebx,2
 mov esi,8
 mov dx,0x0010
 call gfx_fillrect
 sub ebx,2
.right:
 mov eax,260
 mov ecx,100
 mov esi,12
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 movzx ecx,byte [edi+45]
 test ecx,ecx
 jz .mute
 add eax,1
 add ebx,2
 mov esi,8
 mov dx,0x0010
 call gfx_fillrect
 sub ebx,2
.mute:
 mov eax,380
 mov ecx,12
 mov esi,12
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 cmp byte [edi+46],0
 je .muted
 add eax,3
 add ebx,3
 mov ecx,6
 mov esi,6
 xor edx,edx
 call gfx_fillrect
.muted:
 pop edi
 cmp ebp,[edi+PN_SELECTED]
 jne .next
 mov eax,5
 imul ebx,ebp,18
 add ebx,70
 mov ecx,4
 mov esi,12
 mov dx,0x0010
 call gfx_fillrect
.next:
 inc ebp
 cmp ebp,11
 jb .row
 popad
 ret
mixer_head190 db 'Source / application             Left                  Right          Mute',0

%include "display_tabs354.asm"
