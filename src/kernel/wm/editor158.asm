; Private native editor ABI: no I/O from the raster path. Stage 30 only.
ED_LEN158 equ 0
ED_CURSOR158 equ 4
ED_DIRTY158 equ 8
ED_MODE158 equ 12
ED_CLOSED158 equ 20
ED_ND158 equ 24
ED_NF158 equ 28
ED_PATH158 equ 40
ED_DIR158 equ 168
ED_NAME158 equ 296
ED_STATUS158 equ 312
ED_DIRS158 equ 376
ED_FILES158 equ 456
ED_DATA158 equ 536
ED_VIEW158 equ ED_DATA158+4096
ED_ROW158 equ ED_VIEW158+4
ED_COL158 equ ED_VIEW158+8
ED_POS159 equ ED_COL158+4
ED_FLAGS161 equ ED_POS159+32
ED_FIRST161 equ ED_FLAGS161+4
ED_LEFT161 equ ED_FIRST161+4
ED_TOTALROWS161 equ ED_LEFT161+4
ED_TOTALCOLS161 equ ED_TOTALROWS161+4
ED_COLS161 equ ED_TOTALCOLS161+4
ED_ROWS161 equ ED_COLS161+4
ED_SELLO161 equ ED_ROWS161+4
ED_SELHI161 equ ED_SELLO161+34
ED_DP166 equ 32
ED_FP166 equ 36
ED_DRIVES166 equ ED_SELHI161+34
ED_DRIVE166 equ ED_DRIVES166+4
ED_DROWS166 equ ED_DRIVE166+4
ED_DT166 equ ED_DROWS166+4
ED_FT166 equ ED_DT166+4
ED_DLIST166 equ ED_FT166+4
ED_FLIST166 equ ED_DLIST166+24*48
ED_DNAME166 equ ED_FLIST166+24*48
ED_NAMECUR193 equ ED_DNAME166+128
ED_NAMEFOCUS193 equ ED_NAMECUR193+4
ED_DIRSELECT193 equ ED_NAMEFOCUS193+4
ED_STYLES215 equ ED_DIRSELECT193+4
%ifdef SHELL54
ED_WP_CELL368 equ ED_STYLES215+8192+4
ED_WP_LINE368 equ ED_WP_CELL368+4
ED_WP_ATLAS371 equ ED_WP_LINE368+4
ED_WP_COUNT371 equ ED_WP_ATLAS371+4
ED_WP_DRAW372 equ ED_WP_COUNT371+4
ED_WP_ROWS372 equ ED_WP_DRAW372+8
ED_WP_PAD372 equ 16
ED_WP_MAX372 equ 4096
ED_CELL161 equ 9
ED_LINE161 equ 17
%else
ED_CELL161 equ 8
ED_LINE161 equ 16
%endif
ED_MONO158 equ COMP_CTL+0x79000
ED_MONO_READY158 equ ED_MONO158+95*257
; EAX handle -> carry if not a graphical text editor.
ed_is158:
 cmp eax,4
 jb .no
 cmp eax,WM_MAX155
 ja .no
 cmp byte [sm_window_kind155+eax-1],1
 jne .no
 clc
 ret
.no: stc
 ret
%ifdef SHELL54
; EAX window handle -> CF for a live WordPad editor.
ed_wordpad368:
 call ed_is158
 jc .no
 push edx
 mov edx,[ed_views161+eax*4-4]
 test edx,edx
 jz .pop_no
 cmp dword [edx+ED_WP_CELL368],0
 je .pop_no
 pop edx
 stc
 ret
.pop_no: pop edx
.no: clc
 ret

; EAX editor snapshot. Set the current drawing and hit-test metrics.
ed_metrics368:
 push edx
 mov dword [ed_px_cell368],ED_CELL161
 mov dword [ed_px_line368],ED_LINE161
 test eax,eax
 jz .done
 mov edx,[eax+ED_WP_CELL368]
 test edx,edx
 jz .done
 mov [ed_px_cell368],edx
 mov edx,[eax+ED_WP_LINE368]
 mov [ed_px_line368],edx
.done:
 pop edx
 ret
%endif
; EAX operation, EBP window, ECX and EDX parameters. Return EAX state pointer.
ed_call158:
 cmp byte [comp_ready],1
 jne .bad
%ifdef SHELL54
 push edi
 mov [ed_req159],eax
 mov [ed_req159+4],ebp
 mov [ed_req159+8],ecx
 mov [ed_req159+12],edx
 mov edi,ed_req159
 call ul_editor159
 pop edi
 cmp eax,-1
 jne .result161
 xor eax,eax
.result161:
 mov [ed_views161+ebp*4-4],eax
 cmp dword [ed_req159],0
 jne .not_reset161
 mov dword [ed_grid161+ebp*4-4],0
 mov dword [ed_base161+ebp*4-4],0
 mov dword [ed_used_metrics368+ebp*4-4],0
 mov byte [ed_bars161+ebp-1],0
 mov byte [ed_child166+ebp-1],0
 mov byte [ed_combo166+ebp-1],0
 mov dword [ed_name_left193+ebp*4-4],0
 mov dword [ed_hoverrow166+ebp*4-4],-1
.not_reset161:
 test eax,eax
 jz .empty161
 push ecx
 mov ecx,[eax+ED_FLAGS161]
 mov [ed_flags161+ebp*4-4],ecx
 shr ecx,4
 and ecx,3
 mov [ed_bars161+ebp-1],cl
 mov ecx,[eax+ED_ROWS161]
 shl ecx,16
 or ecx,[eax+ED_COLS161]
 mov [ed_grid161+ebp*4-4],ecx
 pop ecx
 ret
.empty161:
 mov dword [ed_flags161+ebp*4-4],0
 ret
%else
 cmp dword [NATIVE_BASE],0x344e4452
 jne .bad
 cmp dword [NATIVE_BASE+0xd0],0x38354445
 jne .bad
 cmp dword [NATIVE_BASE+0xd4],NATIVE_BASE
 jb .bad
 cmp dword [NATIVE_BASE+0xd4],NATIVE_CODE_END
 jae .bad
 push ebx
 mov ebx,ebp
 NC_ENTER
 push edx
 push ecx
 push ebx
 push eax
 call [NATIVE_BASE+0xd4]
 NC_EXIT
 pop ebx
 ret
%endif
.bad: xor eax,eax
 ret
; Called on creation, after kind is set.
ed_reset158:
 pushad
 call ed_is158
 jc .done
 mov ebp,eax
 xor eax,eax
 xor ecx,ecx
 xor edx,edx
 call ed_call158
%ifdef SHELL54
 test eax,eax
 jz .failed
 cmp dword [eax+ED_CLOSED158],0
 je .done
.failed: mov eax,ebp
 call wm_destroy
%endif
.done: popad
 ret
; EAX handle, ECX command (new/open/save/save as/close = 1..5).
ed_command158:
 pushad
 mov ebp,eax
 mov eax,3
 xor edx,edx
 call ed_call158
 call ed_changed158
 popad
 ret
; EAX returned state; EBP handle. Commit modal ownership only after op.
ed_changed158:
 test eax,eax
 jz .done
 cmp dword [eax+ED_CLOSED158],0
 je .live
 mov dword [ed_owner158],0
%ifdef SHELL54
 call ed_dialog_detach166
%endif
 mov eax,ebp
 call wm_destroy
 mov byte [comp_dirty],1
 ret
.live:
%ifdef SHELL54
 mov edx,[eax+ED_FLAGS161]
 shr edx,8
 test edx,edx
 jz .legacy_dialog364
 mov dword [ed_owner158],0
 push edx
 call wm_menu_close
 pop edx
 call file_dialog_open364
 jmp .dirty
.legacy_dialog364:
 cmp dword [eax+ED_MODE158],1
 je .file166
 cmp dword [eax+ED_MODE158],2
 je .file166
 cmp byte [ed_child166+ebp-1],0
 je .legacy166
 cmp dword [eax+ED_MODE158],4
 je .file166
 call ed_dialog_detach166
.legacy166:
%endif
 mov dword [ed_owner158],0
 cmp dword [eax+ED_MODE158],0
 je .dirty
 mov [ed_owner158],ebp
 call wm_menu_close
 mov dword [wm_system_menu],0
 mov byte [sh_menu],0
.dirty:
 mov eax,ebp
%ifdef SHELL54
 call ed_mark161
%else
 call wm_geometry_dirty
%endif
.done: ret
%ifdef SHELL54
.file166:
 mov dword [ed_owner158],0
 call ed_dialog_open166
 movzx eax,byte [ed_child166+ebp-1]
 test eax,eax
 jnz .paint166
 ; No spare window handle: still nonmodal, use editor client.
 mov eax,ebp
.paint166:
 call ed_mark161
 ret
%endif
; Drop-in for user initiated close; internal wm_destroy remains primitive.
ed_close158:
%ifdef SHELL54
 ; Caption X, system menu and Alt+F4 all pass this point. Let GSET
 ; resolve any pending FTP edits before destroying its private process.
 cmp eax,4
 jb .alias234
 cmp eax,WM_MAX155
 ja .alias234
 ; The MDI app also owns its pending schema dialog.
 cmp byte [sm_window_kind155+eax-1],17
 jae .close_panel240
 cmp byte [sm_window_kind155+eax-1],3
 jne .alias234
.close_panel240:
 pushad
 mov ebp,eax
 call btn_cancel167
 mov eax,2
 mov ecx,-1
 xor edx,edx
 call panel_call159
 test eax,eax
 jz .unavailable234
 call panel_changed159
 popad
 clc
 ret
.unavailable234:
 popad
 jmp wm_destroy
.alias234:
 call ed_alias166
 jc .normal166
 pushad
 mov ebp,edx
 mov eax,4
 mov ecx,3
 xor edx,edx
 call ed_call158
 call ed_changed158
 popad
 clc
 ret
.normal166:
%endif
 call ed_is158
 jc wm_destroy
 cmp byte [comp_ready],1
 jne wm_destroy
 cmp dword [NATIVE_BASE+0xd0],0x38354445
 jne wm_destroy
 push ecx
 mov ecx,5
 call ed_command158
 pop ecx
 clc
 ret
; EDI key event. Modal dialogs consume client keys after global shortcuts.
ed_modal_key158:
 cmp dword [ed_owner158],0
 je .pass
 pushad
 mov ebp,[ed_owner158]
 jmp ed_key158.handle
.pass: clc
 ret
; EDI key event. Called before ordinary scratchpad handler.
ed_key158:
 pushad
 mov eax,[wm_focus]
%ifdef SHELL54
 call ed_alias166
 jc .editor166
 mov ebp,edx
 jmp .handle
.editor166:
%endif
 call ed_is158
 jc .pass
 mov ebp,eax
%ifdef SHELL54
 cmp byte [ed_child166+ebp-1],0
 je .handle
 ; The document retains its state while its nonmodal file chooser is open.
 jmp .used
%endif
.handle:
 test dword [edi+12],1
 jnz .used
%ifdef SHELL54
 cmp dword [edi+4],0x3b
 jne .normal_key379
 mov eax,ebp
 call ed_wordpad368
 jnc .normal_key379
 mov eax,5
 call sm_action155
 jmp .used
.normal_key379:
%endif
 cmp dword [edi+4],0x3e
 jne .normal
 test dword [edi+12],4
 jz .normal
 mov eax,ebp
 mov ecx,5
 call ed_command158
 jmp .used
.normal:
 mov ecx,[edi+8]
 mov edx,[edi+4]
%ifdef SHELL54
 ; Ctrl+I shares ASCII 9 with Tab; distinguish by scan code.
 cmp ecx,9
 jne .not_italic215
 cmp edx,0x17
 jne .not_italic215
 mov eax,3
 mov ecx,14
 xor edx,edx
 call ed_call158
 call ed_changed158
 jmp .used
.not_italic215:

 test dword [edi+12],8
 jz .no_shift161
 or edx,0x100
.no_shift161:
%endif
 mov eax,2
 call ed_call158
 test eax,eax
 jz .pass
%ifdef SHELL54
 cmp dword [eax+ED_MODE158],1
 jb .changed166
 cmp dword [eax+ED_MODE158],2
 ja .changed166
 mov ecx,[edi+8]
 cmp ecx,8
 je .name166
 cmp ecx,32
 jb .changed166
 cmp ecx,126
 ja .changed166
.name166: call ed_fast_name166
 jc .used
.changed166:
%endif
 call ed_changed158
.used: popad
 stc
 ret
.pass: popad
 clc
 ret
; Alt+F4 must bypass active menu handler. Otherwise F10 still opens menus.
ed_alt_close158:
 test dword [edi+12],1
 jnz .pass
%ifdef SHELL54
 cmp dword [edi+8],2
 je .edit161
 cmp dword [edi+8],21
 je .edit161
 cmp dword [edi+8],16
 je .edit161
 cmp dword [edi+8],9
 jne .not_italic215
 cmp dword [edi+4],0x17
 je .edit161
.not_italic215:
 cmp dword [edi+8],1
 je .edit161
 cmp dword [edi+8],3
 je .edit161
 cmp dword [edi+8],22
 je .edit161
 cmp dword [edi+8],24
 je .edit161
 cmp dword [edi+8],25
 je .edit161
 cmp dword [edi+8],26
 je .edit161
%endif
 cmp dword [edi+8],15
 je .edit161
 cmp dword [edi+8],19
 je .edit161
 cmp dword [edi+8],14
 je .edit161
 cmp dword [edi+4],0x3e
 jne .pass
 test dword [edi+12],4
 jz .pass
.edit161:
 push eax
 mov eax,[wm_focus]
 call ed_is158
 pop eax
 jc .pass
 call wm_menu_close
 jmp ed_key158
.pass: clc
 ret
; Modal mouse click: capture the whole desktop while a file dialog is open.
; All coordinates are window-relative, with fixed buttons in the client.
ed_modal_mouse158:
 cmp dword [ed_owner158],0
 je .pass
 pushad
 mov eax,[edi+12]
 and eax,1
 xchg eax,[wm_button]
 test eax,eax
 jnz .used
 cmp dword [wm_button],0
 je .used
 mov ebp,[ed_owner158]
 mov eax,ebp
 call wm_get
 jc .stale
 mov ebx,[gfx_cursor_x]
 sub ebx,[edi+WM_X]
 mov esi,[gfx_cursor_y]
 sub esi,[edi+WM_Y]
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 call ed_call158
 test eax,eax
 jz .stale
 mov edx,[eax+ED_MODE158]
 cmp edx,3
 jae .confirm
 cmp esi,218
 jae .used
 cmp esi,198
 jae .buttons
 cmp esi,96
 jb .used
 cmp esi,176
 jae .pages
 sub esi,96
 shr esi,4
 cmp ebx,12
 jb .used
 cmp ebx,154
 jb .dir
 cmp ebx,164
 jb .used
 cmp ebx,306
 jae .used
 lea ecx,[esi+20]
 jmp .action
.dir: lea ecx,[esi+10]
 jmp .action
.pages:
 cmp ebx,12
 jb .used
 cmp ebx,154
 jb .dirpage
 cmp ebx,164
 jb .used
 cmp ebx,306
 jae .used
 mov ecx,32
 cmp ebx,235
 jb .action
 inc ecx
 jmp .action
.dirpage:
 mov ecx,30
 cmp ebx,83
 jb .action
 inc ecx
 jmp .action
.buttons:
 cmp ebx,12
 jb .used
 cmp ebx,78
 jb .up
 cmp ebx,164
 jb .used
 cmp ebx,230
 jb .yes
 cmp ebx,240
 jb .used
 cmp ebx,306
 jae .used
 jmp .cancel
.up: mov ecx,4
 jmp .action
.confirm:
 cmp esi,100
 jb .used
 cmp esi,120
 jae .used
 cmp ebx,12
 jb .used
 cmp ebx,78
 jb .yes
 cmp ebx,88
 jb .used
 cmp ebx,154
 jb .no
 cmp ebx,164
 jb .used
 cmp ebx,230
 jae .used
.cancel: mov ecx,3
 jmp .maybe_arm167
.yes: mov ecx,1
 jmp .maybe_arm167
.no: mov ecx,2
.maybe_arm167:
%ifdef SHELL54
 cmp edx,3
 jb .action
 mov eax,ebp
 mov edx,ecx
 dec edx
 imul edx,76
 add edx,12
 mov ebx,100
 mov esi,1
 call btn_arm167
 jmp .used
%endif
.action:
 mov eax,4
 xor edx,edx
 call ed_call158
 call ed_changed158
 jmp .used
.stale: mov dword [ed_owner158],0
.used: popad
 stc
 ret
.pass: clc
 ret
; Fixed-cell Consolas/Courier New atlas, bold bitmap fallback.
; EAX x, EBX y, ESI NUL text, ECX exclusive right.
ed_mono158:
 pushad
 push dword [gfx_width]
 cmp ecx,[gfx_width]
 jbe .bound
 mov ecx,[gfx_width]
.bound: mov [gfx_width],ecx
 mov edi,ecx
.next:
 cmp eax,edi
 jae .done
 movzx ecx,byte [esi]
 inc esi
 test ecx,ecx
 jz .done
 cmp ecx,9
 jne .tab
 mov ecx,32
.tab:
 cmp byte [ED_MONO_READY158],1
 jne .fallback
 sub ecx,32
 cmp ecx,95
 jae .missing
 imul ecx,257
 lea ebp,[ED_MONO158+ecx+1]
 cmp byte [ebp-1],0
 je .missing
 push esi
 mov ecx,ED_CELL161
 mov esi,16
 ; Mask stride is 16, gfx_alpha_mask expects packed stride, so render 16
 ; with the right edge clipped to this cell.
 push dword [gfx_width]
 lea ecx,[eax+ED_CELL161]
 cmp ecx,[gfx_width]
 jae .full
 mov [gfx_width],ecx
.full: mov ecx,16
 call gfx_alpha_mask
 pop dword [gfx_width]
 pop esi
 jmp .advance
.missing: add ecx,32
.fallback:
 mov [ed_char158],cl
 push esi
 mov esi,ed_char158
 add ebx,4
 call gfx_textout
 inc eax
 cmp eax,[gfx_width]
 jae .fallback_done163
 call gfx_textout
.fallback_done163: dec eax
 sub ebx,4
 pop esi
.advance: add eax,ED_CELL161
 jmp .next
.done: pop dword [gfx_width]
 popad
 ret
%ifdef SHELL54
; Fixed 9-pixel cells; same Consolas atlas, per-character ink and attributes.
ed_rich_line215:
 pushad
 xor edi,edi
.next:
 cmp edi,[ed_cols158]
 jae .done
 mov al,[ed_line158+edi]
 test al,al
 jz .done
 mov [ed_char158],al
 mov esi,[ed_style_line215]
 movzx ebp,word [esi+edi*2]
 and ebp,511
 mov edx,ebp
 shr edx,6
 and edx,7
 movzx edx,word [ed_palette215+edx*2]
 cmp edi,[ed_sel_start161]
 jb .ink
 cmp edi,[ed_sel_end161]
 jae .ink
 mov dx,WIN95_HIGHLIGHT
.ink:
 mov eax,edi
 imul eax,[ed_px_cell368]
 add eax,9
 mov ecx,[gfx_width]
 sub ecx,8
 test byte [ed_calc_bars161],1
 jz .bound
 sub ecx,14
.bound:
 cmp eax,ecx
 jae .done
 push edi
 mov esi,ed_char158
 call ed_glyph215
 pop edi
 inc edi
 jmp .next
.done:
 popad
 ret

; EAX x, EBX y, ECX right, EDX RGB565, EBP style, ESI one-char string.
; Transform atlas into a bounded mask, not the desktop itself.
ed_glyph215:
 pushad
 mov [ed_style215],ebp
 mov [ed_ink215],dx
 push dword [gfx_width]
 cmp ecx,[gfx_width]
 jbe .clip
 mov ecx,[gfx_width]
.clip:
 lea edi,[eax+ED_CELL161]
 cmp ecx,edi
 jbe .clip2
 mov ecx,edi
.clip2:
 mov [gfx_width],ecx
 ; Plain and color-only cells reuse the existing cached glyph path.
 test dword [ed_style215],51
 jz .fallback
 movzx ecx,byte [esi]
 cmp ecx,9
 jne .char
 mov ecx,32
.char:
 sub ecx,32
 cmp ecx,95
 jae .fallback
 cmp byte [ED_MONO_READY158],1
 jne .fallback
 imul ecx,257
 lea edi,[ED_MONO158+ecx+1]
 cmp byte [edi-1],0
 je .fallback
 mov [ed_src215],edi
 push eax
 push ebx
 mov edi,ed_mask215
 xor eax,eax
 mov ecx,64
 rep stosd
 xor ebx,ebx
.row:
 xor ecx,ecx
 mov eax,ebx
 test dword [ed_style215],48
 jz .source_y
 test dword [ed_style215],16
 jz .sup
 sub eax,5
.sup:
 cmp eax,11
 jae .nextrow
 imul eax,16
 xor edx,edx
 mov esi,11
 div esi
.source_y:
 shl eax,4
 add eax,[ed_src215]
 mov [ed_row_src215],eax
.column:
 mov eax,ecx
 test dword [ed_style215],2
 jz .not_italic
 cmp ebx,8
 jae .not_italic
 dec eax
.not_italic:
 test dword [ed_style215],48
 jz .sample
 cmp eax,6
 jae .nextcol
 imul eax,9
 xor edx,edx
 mov esi,6
 div esi
.sample:
 cmp eax,ED_CELL161
 jae .nextcol
 mov esi,[ed_row_src215]
 movzx edx,byte [esi+eax]
 test dword [ed_style215],1
 jz .write
 test eax,eax
 jz .write
 movzx eax,byte [esi+eax-1]
 cmp eax,edx
 jbe .write
 mov edx,eax
.write:
 mov eax,ebx
 shl eax,4
 add eax,ecx
 mov [ed_mask215+eax],dl
.nextcol:
 inc ecx
 cmp ecx,ED_CELL161
 jb .column
.nextrow:
 inc ebx
 cmp ebx,16
 jb .row
 pop ebx
 pop eax
 mov ebp,ed_mask215
 mov ecx,16
 mov esi,16
 mov dx,[ed_ink215]
 call gfx_alpha_mask
 jmp .decor
.fallback:
 ; Built-in fallback font (normal glyph; bold and lines still available).
 mov dx,[ed_ink215]
 mov ecx,[gfx_width]
 mov ebp,[ed_style215]
 call ed_mono158
.decor:
 mov dx,[ed_ink215]
 test dword [ed_style215],4
 jz .strike
 add ebx,15
 mov ecx,ED_CELL161
 mov esi,1
 call gfx_fillrect
 sub ebx,15
.strike:
 test dword [ed_style215],8
 jz .done
 add ebx,8
 mov ecx,ED_CELL161
 mov esi,1
 call gfx_fillrect
.done:
 pop dword [gfx_width]
 popad
 ret
ed_style_line215 dd 0
ed_style215 dd 0
ed_ink215 dw 0
ed_src215 dd 0
ed_row_src215 dd 0
ed_palette215 dw 0x0000,0xf800,0x0400,0x001f,0x4208,0x8010,0xfc00,0x0410
ed_mask215 times 256 db 0
ed_px_cell368 dd ED_CELL161
ed_px_line368 dd ED_LINE161
%include "wordpad368.asm"
%endif

; Common text and raised button helpers; EAX/EBX x/y, ESI caption.
ed_label158:
 pushad
 mov ecx,[gfx_width]
 sub ecx,4
 xor edx,edx
 call ui_menu_normal
 popad
 ret

ed_button158:
 pushad
 push esi
 mov ecx,66
 mov esi,20
 mov dx,WIN95_FACE
 call gfx_fillrect
%ifdef SHELL54
 call btn_pressed167
 jc .sunken167
%endif
 call wm_bevel
 jmp .border167
%ifdef SHELL54
.sunken167:
 call wm_sunken
%endif
.border167:
 pop esi
 push eax
 call ui_menu_width153
 mov ecx,66
 sub ecx,eax
 jns .center166
 xor ecx,ecx
.center166: shr ecx,1
 pop eax
 push eax
 add eax,ecx
 add ebx,3
%ifdef SHELL54
 ; Recheck using the original rectangle, not the centered caption.
 push eax
 mov eax,[esp+4]
 sub ebx,3
 call btn_pressed167
 pop eax
 jnc .normal167
 inc eax
 inc ebx
.normal167: add ebx,3
%endif
 pop ecx
 add ecx,64
 xor edx,edx
 call ui_menu_normal
 popad
 ret
; EBP live handle, local packed surface. CF if native editor rendered.
ed_draw158:
 pushad
%ifdef SHELL54
 mov [btn_paint167],ebp
%endif
 mov eax,ebp
 call ed_is158
 jc .pass
%ifdef SHELL54
 mov eax,[ed_views161+ebp*4-4]
%else
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 call ed_call158
%endif
 test eax,eax
 jz .pass
 mov edi,eax
 cmp dword [gfx_height],76
 jb .status
 mov eax,4
 mov ebx,44
 mov ecx,[gfx_width]
 sub ecx,8
 mov esi,[gfx_height]
 sub esi,48
 mov dx,WIN95_FACE
 call gfx_fillrect
%ifdef SHELL54
 cmp byte [ed_child166+ebp-1],0
 jne .document166
%endif
 cmp dword [edi+ED_MODE158],3
 jae .confirm
 cmp dword [edi+ED_MODE158],0
 jne .dialog
.document166:
 ; White client and narrow status bar.
 mov eax,6
 mov ebx,46
 mov ecx,[gfx_width]
 sub ecx,12
 mov esi,[gfx_height]
 sub esi,68
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
%ifdef SHELL54
 ; Only resize invokes a layout PE entry. The app computes both
 ; scrollbar visibility and the actual grid in a single request.
 mov eax,edi
 call ed_metrics368
 mov eax,[gfx_height]
 shl eax,16
 or eax,[gfx_width]
 mov ecx,[ed_px_cell368]
 shl ecx,8
 or ecx,[ed_px_line368]
 cmp eax,[ed_base161+ebp*4-4]
 jne .apply_grid368
 cmp ecx,[ed_used_metrics368+ebp*4-4]
 je .grid_ready161
.apply_grid368:
 mov [ed_used_metrics368+ebp*4-4],ecx
 mov [ed_base161+ebp*4-4],eax
 mov eax,[gfx_width]
 sub eax,17
 jbe .status
 mov esi,100
 mov ecx,[ed_px_cell368]
 cmp dword [edi+ED_WP_CELL368],0
 je .width_unit372
 mov ecx,1
 mov esi,ED_WP_MAX372
.width_unit372:
 xor edx,edx
 div ecx
 test eax,eax
 jz .status
 cmp eax,esi
 jbe .base_cols368
 mov eax,esi
.base_cols368:
 mov [ed_cols158],eax
 mov eax,[gfx_width]
 sub eax,31
 jbe .smallx161
 xor edx,edx
 div ecx
 test eax,eax
 jnz .packx161
.smallx161: mov eax,1
.packx161:
 cmp eax,esi
 jbe .small_cols368
 mov eax,esi
.small_cols368:
 shl eax,16
 or [ed_cols158],eax
 mov eax,[gfx_height]
 sub eax,72
 jbe .status
 xor edx,edx
 mov ecx,[ed_px_line368]
 div ecx
 test eax,eax
 jz .status
 cmp eax,34
 jbe .base_rows368
 mov eax,34
.base_rows368:
 mov [ed_rows158],eax
 mov eax,[gfx_height]
 sub eax,86
 jbe .smally161
 xor edx,edx
 div ecx
 test eax,eax
 jnz .packy161
.smally161: mov eax,1
.packy161:
 cmp eax,34
 jbe .small_rows368
 mov eax,34
.small_rows368:
 shl eax,16
 or eax,[ed_rows158]
 mov edx,eax
 mov ecx,[ed_cols158]
 mov eax,5
 call ed_call158
 test eax,eax
 jz .pass
 mov edi,eax
.grid_ready161:
 mov eax,[edi+ED_COLS161]
 mov [ed_cols158],eax
 test eax,eax
 jz .status
 mov eax,[edi+ED_ROWS161]
 mov [ed_rows158],eax
 test eax,eax
 jz .status
 mov al,[ed_bars161+ebp-1]
 mov [ed_calc_bars161],al
 cmp dword [edi+ED_WP_CELL368],0
 je .grid_text372
 call ed_wordpad_document372
 jmp .caret161
.grid_text372:
 mov esi,edi
 add esi,ED_DATA158
 mov ebx,49
 mov dword [ed_row161],0
.line161:
 mov eax,[ed_row161]
 cmp eax,[ed_rows158]
 jae .caret161
 mov eax,esi
 sub eax,edi
 sub eax,ED_DATA158
 lea eax,[edi+ED_STYLES215+eax*2]
 mov [ed_style_line215],eax
 push edi
 mov edi,ed_line158
 xor ecx,ecx
.copy161:
 lodsb
 test al,al
 jz .last161
 cmp al,10
 je .line_ready161
 cmp ecx,[ed_cols158]
 jae .copy161
 stosb
 inc ecx
 jmp .copy161
.last161:
 dec esi
.line_ready161:
 mov byte [edi],0
 push edi
 inc edi
 mov ecx,ed_line158+101
 sub ecx,edi
 xor eax,eax
 rep stosb
 pop edi
 pop edi
 push esi
 mov eax,[ed_row161]
 movzx ecx,byte [edi+ED_SELLO161+eax]
 movzx esi,byte [edi+ED_SELHI161+eax]
 cmp esi,[ed_cols158]
 jbe .sel_bound161
 mov esi,[ed_cols158]
.sel_bound161:
 cmp ecx,esi
 jae .normal161
 mov [ed_sel_start161],ecx
 mov [ed_sel_end161],esi
 mov eax,ecx
 imul eax,[ed_px_cell368]
 add eax,9
 sub esi,ecx
 imul esi,[ed_px_cell368]
 mov ecx,esi
 mov esi,[ed_px_line368]
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 jmp .styled161
.normal161:
 mov dword [ed_sel_start161],0
 mov dword [ed_sel_end161],0
.styled161:
 call ed_rich_line215
 pop esi
 inc dword [ed_row161]
 add ebx,[ed_px_line368]
 cmp byte [esi],0
 jne .line161
.caret161:
 cmp dword [edi+ED_ROW158],-1
 je .scroll161
 mov eax,[edi+ED_COL158]
 cmp dword [edi+ED_WP_CELL368],0
 jne .caret_pixels372
 imul eax,[ed_px_cell368]
.caret_pixels372:
 add eax,9
 mov ebx,[edi+ED_ROW158]
 imul ebx,[ed_px_line368]
 add ebx,49
 mov ecx,1
 mov esi,[ed_px_line368]
 sub esi,2
 xor edx,edx
 call gfx_fillrect
.scroll161:
 call ed_scroll_draw161
 jmp .status
%else
 mov ecx,[gfx_width]
 sub ecx,16
 shr ecx,3
 mov edx,[gfx_height]
 sub edx,70
 shr edx,4
 test ecx,ecx
 jz .status
 test edx,edx
 jz .status
 mov [ed_cols158],ecx
 mov [ed_rows158],edx
 mov eax,5
 call ed_call158
 test eax,eax
 jz .pass
 mov edi,eax
 mov esi,[edi+ED_VIEW158]
 add esi,edi
 add esi,ED_DATA158
 mov ebx,49
 mov eax,[ed_rows158]
 mov [ed_remaining158],eax
.line:
 push edi
 mov edi,ed_line158
 xor ecx,ecx
.copy:
 lodsb
 test al,al
 jz .last
 cmp al,10
 je .render
 stosb
 inc ecx
 cmp ecx,[ed_cols158]
 jb .copy
 jmp .render
.last: dec esi
.render:
 mov byte [edi],0
 pop edi
 push esi
 mov esi,ed_line158
 mov eax,9
 mov ecx,[gfx_width]
 sub ecx,8
 xor edx,edx
 call ed_mono158
 pop esi
 cmp byte [esi],0
 je .caret
 dec dword [ed_remaining158]
 jz .caret
 add ebx,16
 jmp .line
.caret:
 cmp dword [edi+ED_ROW158],-1
 je .status
 mov eax,[edi+ED_COL158]
 shl eax,3
 add eax,9
 mov ebx,[edi+ED_ROW158]
 shl ebx,4
 add ebx,49
 mov ecx,1
 mov esi,14
 xor edx,edx
 call gfx_fillrect
 jmp .status
%endif
.confirm:
 mov eax,12
 mov ebx,56
 mov esi,ed_save_question158
 cmp dword [edi+ED_MODE158],4
 jne .question158
 mov esi,ed_overwrite158
.question158:
 call ed_label158
 mov eax,12
 mov ebx,100
 mov esi,ed_yes158
 call ed_button158
 mov eax,88
 mov esi,ed_no158
 call ed_button158
 mov eax,164
 mov esi,ed_cancel158
 call ed_button158
 jmp .status
.dialog:
%ifdef SHELL54
 mov [ed_dialog_handle166],ebp
 call ed_dialog_draw166
 jmp .status
%else
 mov eax,12
 mov ebx,46
 mov esi,ed_open_title158
 cmp dword [edi+ED_MODE158],1
 je .dialog_title
 mov esi,ed_save_title158
.dialog_title:
 call ed_label158
 mov eax,12
 mov ebx,62
 mov esi,ed_c158
 call ed_label158
 mov eax,36
 lea esi,[edi+ED_DIR158]
 call ed_label158
 mov eax,12
 mov ebx,78
 mov esi,ed_dirs158
 call ed_label158
 mov eax,164
 mov esi,ed_files158
 call ed_label158
 ; Recessed list panels (5 rows each).
 mov eax,12
 mov ebx,95
 mov ecx,142
 mov esi,81
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 mov eax,164
 call gfx_fillrect
 call wm_sunken
 push edi
 lea esi,[edi+ED_DIRS158]
 mov ebx,96
 mov edi,5
.dirs:
 mov eax,16
 call ed_label158
 add esi,16
 add ebx,16
 dec edi
 jnz .dirs
 pop edi
 push edi
 lea esi,[edi+ED_FILES158]
 mov ebx,96
 mov edi,5
.files:
 mov eax,168
 call ed_label158
 add esi,16
 add ebx,16
 dec edi
 jnz .files
 pop edi
 mov eax,12
 mov ebx,176
 mov esi,ed_prev_next158
 call ed_label158
 mov eax,164
 call ed_label158
 mov eax,12
 mov ebx,198
 mov esi,ed_up158
 call ed_button158
 mov eax,164
 mov esi,ed_open158
 cmp dword [edi+ED_MODE158],1
 je .go
 mov esi,ed_save158
.go: call ed_button158
 mov eax,240
 mov esi,ed_cancel158
 call ed_button158
 mov eax,12
 mov ebx,222
 mov esi,ed_name158
 call ed_label158
 mov eax,78
 mov ecx,228
 mov esi,18
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 add eax,4
 lea esi,[edi+ED_NAME158]
 call ed_label158
%endif
.status:
 mov eax,8
 mov ebx,[gfx_height]
 sub ebx,20
 mov ecx,[gfx_width]
 sub ecx,16
 mov esi,16
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_sunken
 add eax,4
 lea esi,[edi+ED_STATUS158]
 call ed_label158
%ifdef SHELL54
 mov eax,[gfx_width]
 sub eax,112
 lea esi,[edi+ED_POS159]
 call ed_label158
%endif
 popad
 stc
 ret
.pass: popad
 clc
 ret
%ifdef SHELL54
ed_req159 times 4 dd 0
%endif
ed_owner158 dd 0
ed_cols158 dd 0
ed_rows158 dd 0
ed_remaining158 dd 0
ed_char158 db 0,0
ed_line158 times 101 db 0
ed_yes158 db 'Yes',0
ed_no158 db 'No',0
ed_cancel158 db 'Cancel',0
ed_open158 db 'Open',0
ed_save158 db 'Save',0
ed_up158 db 'Up',0
ed_c158 db 'C:/',0
ed_dirs158 db 'Directories',0
ed_files158 db 'Files',0
ed_prev_next158 db '< Prev        Next >',0
ed_name158 db 'File name:',0
ed_open_title158 db 'Open File',0
ed_save_title158 db 'Save File',0
ed_save_question158 db 'Save changes before continuing?',0
ed_overwrite158 db 'Overwrite existing file?',0

%ifdef SHELL54
; Dirty focused window: no lower windows, desktop icons or taskbar render.
; All competing overlays/geometry changes fall back to the full compositor.
ed_safe161:
 cmp byte [comp_first],1
 jne .bad
 cmp byte [comp_ready],1
 jne .bad
 cmp byte [gfx_active],1
 jne .bad
 cmp dword [app_menu_owner],0
 jne .bad
 cmp byte [sh_menu],0
 jne .bad
 cmp dword [wm_system_menu],0
 jne .bad
 cmp byte [console_menu],0
 jne .bad
 cmp byte [wm_switch_active154],0
 jne .bad
 cmp byte [launch_modal160],0
 jne .bad
 cmp dword [wm_drag],0
 jne .bad
 cmp dword [wm_resize_id],0
 jne .bad
 cmp byte [app_menu_cache161],0
 jne .bad
 cmp byte [app_menu_uncached161],0
 jne .bad
 clc
 ret
.bad: stc
 ret

ed_mark161:
 mov byte [comp_valid+eax-1],0
 cmp eax,[wm_focus]
 jne .full
 call ed_safe161
 jc .full
 cmp byte [comp_dirty],0
 je .fast
 cmp byte [comp_dirty],6
 jne .full
.fast: mov byte [comp_dirty],6
 mov [ed_paint_owner161],eax
 ret
.full: mov byte [comp_dirty],1
 ret

ed_fast_paint161:
 pushad
 call ed_safe161
 jc .full
 mov eax,[ed_paint_owner161]
 cmp eax,[wm_focus]
 jne .full
 call sh_visible
 jc .full
 mov ebx,[edi+WM_Y]
 mov [comp_move_y0],ebx
 add ebx,[edi+WM_H]
 cmp ebx,[comp_work_h352]
 jbe .end161
 mov ebx,[comp_work_h352]
.end161: mov [comp_move_y1],ebx
 call comp_target
 call comp_window
 call wm_cursor_update
 mov byte [comp_only_cursor],2
 call comp_publish
 inc dword [ed_fast_frames161]
 popad
 ret
.full: popad
 jmp wm_paint
; EDI editor snapshot, EBP window. Draw only overflow axes. Track and
; proportional thumb share the same dimensions with mouse hit testing.
ED_ARROW162 equ 14
; EAX total bar length, ECX visible units, EBX total units, EDX position.
; EAX thumb length, ECX thumb travel, EDX thumb offset; CF for invalid track.
ed_scroll_geometry162:
 push ebx
 push esi
 push edi
 sub eax,2*ED_ARROW162
 cmp eax,8
 jb .bad
 cmp ebx,ecx
 jbe .bad
 mov esi,eax
 mov edi,edx
 push ecx
 mul ecx
 div ebx
 cmp eax,8
 jae .size
 mov eax,8
.size:
 pop ecx
 sub ebx,ecx
 cmp edi,ebx
 jbe .pos
 mov edi,ebx
.pos:
 sub esi,eax
 push eax
 mov eax,edi
 mul esi
 div ebx
 mov edx,eax
 mov ecx,esi
 pop eax
 pop edi
 pop esi
 pop ebx
 clc
 ret
.bad:
 pop edi
 pop esi
 pop ebx
 stc
 ret
; EAX x, EBX y, EDI direction (0 up,1 down,2 left,3 right).
; Solid 7-pixel triangle, independent of bitmap/TTF availability.
ed_arrow_draw162:
 pushad
 mov ecx,ED_ARROW162
 mov esi,ED_ARROW162
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 add eax,4
 add ebx,4
 xor ebp,ebp
.row:
 push eax
 push ebx
 mov ecx,ebp
 shl ecx,1
 inc ecx
 mov esi,3
 sub esi,ebp
 test edi,2
 jnz .horizontal
 add eax,esi
 test edi,1
 jz .vup
 add ebx,3
 sub ebx,ebp
 jmp .vdraw
.vup: add ebx,ebp
.vdraw: mov esi,1
 jmp .draw
.horizontal:
 add ebx,esi
 test edi,1
 jz .hleft
 add eax,3
 sub eax,ebp
 jmp .hdraw
.hleft: add eax,ebp
.hdraw: mov esi,ecx
 mov ecx,1
.draw:
 xor edx,edx
 call gfx_fillrect
 pop ebx
 pop eax
 inc ebp
 cmp ebp,4
 jb .row
 popad
 ret

ed_scroll_draw161:
 pushad
 test byte [ed_bars161+ebp-1],1
 jz .h
 mov eax,[gfx_height]
 sub eax,69
 test byte [ed_bars161+ebp-1],2
 jz .vlen164
 sub eax,14
.vlen164:
 test eax,eax
 jle .h
 mov [ed_tracklen164],eax
 mov ecx,[ed_rows158]
 mov ebx,[edi+ED_TOTALROWS161]
 mov edx,[edi+ED_FIRST161]
 call ed_scroll_geometry162
 jc .h
 mov [ed_thumb161],eax
 push edx
 mov eax,[gfx_width]
 sub eax,21
 mov ebx,47
 mov ecx,ED_ARROW162
 mov esi,[ed_tracklen164]
 mov dx,WIN95_LIGHT
 call gfx_fillrect
 call wm_sunken
 push edi
 xor edi,edi
 call ed_arrow_draw162
 add ebx,esi
 sub ebx,ED_ARROW162
 mov edi,1
 call ed_arrow_draw162
 pop edi
 pop ebx
 add ebx,47+ED_ARROW162
 mov esi,[ed_thumb161]
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
.h:
 test byte [ed_bars161+ebp-1],2
 jz .done
 mov eax,[gfx_width]
 sub eax,15
 test byte [ed_bars161+ebp-1],1
 jz .hlen164
 sub eax,14
.hlen164:
 test eax,eax
 jle .done
 mov [ed_tracklen164],eax
 mov ecx,[ed_cols158]
 mov ebx,[edi+ED_TOTALCOLS161]
 mov edx,[edi+ED_LEFT161]
 call ed_scroll_geometry162
 jc .done
 mov [ed_thumb161],eax
 push edx
 mov eax,8
 mov ebx,[gfx_height]
 sub ebx,36
 mov ecx,[ed_tracklen164]
 mov esi,ED_ARROW162
 mov dx,WIN95_LIGHT
 call gfx_fillrect
 call wm_sunken
 push edi
 mov edi,2
 call ed_arrow_draw162
 add eax,ecx
 sub eax,ED_ARROW162
 mov edi,3
 call ed_arrow_draw162
 pop edi
 pop eax
 add eax,8+ED_ARROW162
 mov ecx,[ed_thumb161]
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
.done:
 cmp byte [ed_bars161+ebp-1],3
 jne .exit164
 mov eax,[gfx_width]
 sub eax,21
 mov ebx,[gfx_height]
 sub ebx,36
 mov ecx,14
 mov esi,14
 mov dx,WIN95_FACE
 call gfx_fillrect
.exit164: popad
 ret

 ; Folder context menu: right-button down edge, including empty list area.
ed_folder_mouse193:
 pushad
 mov eax,[edi+12]
 and eax,2
 xchg eax,[ed_folder_right193]
 test eax,eax
 jnz .pass193
 cmp dword [ed_folder_right193],0
 je .pass193
 cmp dword [wm_button],0
 jne .pass193
 cmp byte [sh_menu],0
 jne .pass193
 cmp dword [wm_system_menu],0
 jne .pass193
 cmp byte [console_menu],0
 jne .pass193
 cmp byte [wm_switch_active154],0
 jne .pass193
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call wm_hit
 test eax,eax
 jz .pass193
 mov [ed_clickhandle166],eax
 call ed_dtarget166
 jc .pass193
 cmp dword [esi+ED_MODE158],2
 ja .pass193
 mov eax,[edi+WM_W]
 mov edx,[edi+WM_H]
 call ed_dgeom166
 jc .pass193
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 call ed_lhit166
 jc .pass193
 test edx,edx
 jnz .pass193
 mov edx,[ed_lw166]
 sub edx,3
 cmp ecx,edx
 jae .pass193
 mov ecx,eax
 add eax,[esi+ED_DP166]
 cmp eax,[esi+ED_DT166]
 jb .row193
 mov ecx,407
 jmp .select193
.row193: add ecx,300
.select193:
 push ecx
 call wm_menu_close
 mov eax,[ed_clickhandle166]
 call wm_raise
 mov byte [comp_dirty],1
 pop ecx
 mov eax,4
 xor edx,edx
 call ed_call158
 call ed_changed158
 mov eax,[gfx_cursor_x]
 mov [app_menu_context_x161],eax
 mov eax,[gfx_cursor_y]
 mov [app_menu_context_y161],eax
 mov eax,[ed_clickhandle166]
 mov ecx,APP_MENU_CONTEXT168
 call wm_menu_open
 popad
 stc
 ret
.pass193:
 popad
 clc
 ret

; Mouse selection and scrollbar capture; consume only editor client events.
; Event flags use bit0 left, bit1 right. No kernel document pointers.
ed_mouse161:
 pushad
 mov eax,[edi+12]
 and eax,3
 mov edx,eax
 and edx,2
 xchg edx,[ed_right161]
 mov [ed_old_right161],edx
 mov [ed_buttons161],eax
 mov ebp,[ed_capture161]
 test ebp,ebp
 jnz .capture
 cmp dword [wm_button],0
 jne .pass
 cmp dword [app_menu_owner],0
 jne .pass
 cmp byte [sh_menu],0
 jne .pass
 cmp dword [wm_system_menu],0
 jne .pass
 cmp byte [console_menu],0
 jne .pass
 cmp byte [wm_switch_active154],0
 jne .pass
 cmp byte [comp_ready],1
 jne .pass
 test eax,eax
 jz .pass
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call wm_hit
 call ed_is158
 jc .pass
 mov ebp,eax
 call sh_visible
 jc .pass
 mov eax,[ed_views161+ebp*4-4]
 test eax,eax
 jz .pass
 cmp dword [eax+ED_MODE158],0
 jne .pass
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,46
 jb .pass
 mov ecx,[edi+WM_H]
 sub ecx,22
 cmp ebx,ecx
 jae .pass
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 cmp ecx,6
 jb .pass
 mov edx,[edi+WM_W]
 sub edx,6
 cmp ecx,edx
 jae .pass
 ; The corner joining the two bars is not a scroll or selection target.
 cmp byte [ed_bars161+ebp-1],3
 jne .not_corner164
 mov edx,[edi+WM_W]
 sub edx,21
 cmp ecx,edx
 jb .not_corner164
 mov edx,[edi+WM_H]
 sub edx,36
 cmp ebx,edx
 jae .used
.not_corner164:
 test dword [ed_buttons161],2
 jz .left
 cmp dword [ed_old_right161],0
 jne .used
 test dword [eax+ED_FLAGS161],8
 jz .used
 call .focus
 mov eax,[gfx_cursor_x]
 mov [app_menu_context_x161],eax
 mov eax,[gfx_cursor_y]
 mov [app_menu_context_y161],eax
 mov eax,ebp
 mov ecx,APP_MENU_CONTEXT168
 call wm_menu_open
 jmp .used
.left:
 test dword [ed_buttons161],1
 jz .pass
 call .focus
 mov dword [wm_button],1
 mov [ed_capture161],ebp
 mov byte [ed_capture_kind161],0
 mov [ed_mouse_x161],ecx
 mov [ed_mouse_y161],ebx
 test byte [ed_bars161+ebp-1],1
 jz .tryh
 mov edx,[edi+WM_W]
 sub edx,21
 cmp ecx,edx
 jb .tryh
 mov byte [ed_capture_kind161],1
 jmp .scroll_press162
.tryh:
 test byte [ed_bars161+ebp-1],2
 jz .select
 mov edx,[edi+WM_H]
 sub edx,36
 cmp ebx,edx
 jb .select
 mov byte [ed_capture_kind161],2
 jmp .scroll_press162
.select:
 xor esi,esi
 jmp .point
.capture:
 test dword [ed_buttons161],1
 jz .release
 cmp byte [ed_capture_kind161],3
 je .used
 mov eax,ebp
 call sh_visible
 jc .release
 cmp eax,[wm_focus]
 jne .release
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ecx,[ed_mouse_x161]
 jne .changed
 cmp ebx,[ed_mouse_y161]
 je .finish
.changed:
 mov [ed_mouse_x161],ecx
 mov [ed_mouse_y161],ebx
 cmp byte [ed_capture_kind161],0
 jne .scroll
 mov esi,0x10000
.point:
 sub ecx,9
 jns .xpos
 xor ecx,ecx
.xpos:
 sub ebx,49
 jns .ypos
 xor ebx,ebx
.ypos:
 mov eax,[ed_views161+ebp*4-4]
 call ed_metrics368
 mov edx,eax
 mov eax,ecx
 test edx,edx
 jz .point_grid372
 cmp dword [edx+ED_WP_CELL368],0
 jne .point_pixels372
.point_grid372:
 xor edx,edx
 mov ecx,[ed_px_cell368]
 div ecx
.point_pixels372:
 mov ecx,[ed_grid161+ebp*4-4]
 and ecx,0xffff
 cmp eax,ecx
 jbe .cx
 mov eax,ecx
.cx: push eax
 mov eax,ebx
 xor edx,edx
 mov ecx,[ed_px_line368]
 div ecx
 mov ecx,[ed_grid161+ebp*4-4]
 shr ecx,16
 test ecx,ecx
 jz .discard
 dec ecx
 cmp eax,ecx
 jbe .cy
 mov eax,ecx
.cy: mov ecx,eax
 or ecx,esi
 pop edx
 mov eax,8
 jmp .dispatch
.discard: pop eax
 jmp .finish
.scroll_press162:
 mov byte [ed_arrow_press162],1
 jmp .scroll_common162
.scroll:
 mov byte [ed_arrow_press162],0
.scroll_common162:
 mov esi,[ed_views161+ebp*4-4]
 test esi,esi
 jz .release
 cmp byte [ed_capture_kind161],1
 jne .horizontal
 mov eax,[ed_mouse_y161]
 sub eax,47
 mov ecx,[ed_grid161+ebp*4-4]
 shr ecx,16
 mov ebx,[esi+ED_TOTALROWS161]
 mov edx,[esi+ED_FIRST161]
 push eax
 mov eax,ebp
 call wm_get
 mov edi,[edi+WM_H]
 pop eax
 sub edi,69
 test byte [ed_bars161+ebp-1],2
 jz .vscale164
 sub edi,14
.vscale164:
 xor esi,esi
 jmp .scale
.horizontal:
 mov eax,[ed_mouse_x161]
 sub eax,8
 mov ecx,[ed_grid161+ebp*4-4]
 and ecx,0xffff
 mov ebx,[esi+ED_TOTALCOLS161]
 mov edx,[esi+ED_LEFT161]
 push eax
 mov eax,ebp
 call wm_get
 mov edi,[edi+WM_W]
 pop eax
 sub edi,15
 test byte [ed_bars161+ebp-1],1
 jz .hscale164
 sub edi,14
.hscale164:
 mov esi,1
.scale:
 mov [ed_axis162],esi
 mov [ed_pos162],edx
 mov [ed_range162],ebx
 sub [ed_range162],ecx
 jbe .finish
 cmp edi,2*ED_ARROW162+8
 jb .finish
 mov [ed_hit162],eax
 cmp byte [ed_arrow_press162],1
 jne .track162
 cmp eax,0
 jl .finish
 cmp eax,edi
 jae .finish
 cmp eax,ED_ARROW162
 jb .minus162
 mov esi,edi
 sub esi,ED_ARROW162
 cmp eax,esi
 jae .plus162
 jmp .track162
.minus162:
 mov byte [ed_capture_kind161],3
 mov ecx,[ed_pos162]
 test ecx,ecx
 jz .finish
 dec ecx
 jmp .send162
.plus162:
 mov byte [ed_capture_kind161],3
 mov ecx,[ed_pos162]
 cmp ecx,[ed_range162]
 jae .finish
 inc ecx
 jmp .send162
.track162:
 mov eax,edi
 call ed_scroll_geometry162
 jc .finish
 test ecx,ecx
 jz .finish
 ; Preserve the grab offset for a thumb press. Track clicks jump to
 ; a centered thumb; subsequent motion uses the same offset.
 cmp byte [ed_arrow_press162],1
 jne .grab162
 mov ebx,[ed_hit162]
 sub ebx,ED_ARROW162
 sub ebx,edx
 js .center162
 cmp ebx,eax
 jae .center162
 mov [ed_grab162],ebx
 jmp .finish
.center162:
 shr eax,1
 mov [ed_grab162],eax
.grab162:
 mov ebx,[ed_hit162]
 sub ebx,ED_ARROW162
 sub ebx,[ed_grab162]
 jns .scale_pos
 xor ebx,ebx
.scale_pos:
 cmp ebx,ecx
 jbe .scale_bound
 mov ebx,ecx
.scale_bound:
 mov eax,ebx
 mul dword [ed_range162]
 div ecx
 mov ecx,eax
.send162:
 mov edx,[ed_axis162]
 mov eax,9
.dispatch:
 call ed_call158
 call ed_changed158
.finish:
 test dword [ed_buttons161],1
 jnz .used
.release:
 mov dword [ed_capture161],0
 mov dword [wm_button],0
.used: popad
 stc
 ret
.pass: popad
 clc
 ret
.focus:
 cmp ebp,[wm_focus]
 je .focus_done
 push eax
 mov eax,ebp
 call wm_raise
 mov byte [comp_dirty],1
 pop eax
.focus_done: ret
; Stage 166: a file chooser owns a normal window handle but uses its editor's
; PE process. The dialog is nonmodal to the desktop; no global mouse capture
; except while actually dragging a scrollbar. All list I/O stays in Ring 3.
; EAX handle -> EDX owner, CF if not a file chooser.
ed_alias166:
 cmp eax,4
 jb .bad
 cmp eax,WM_MAX155
 ja .bad
 cmp byte [sm_window_kind155+eax-1],14
 jne .bad
 movzx edx,byte [ed_parent166+eax-1]
 cmp edx,4
 jb .bad
 cmp edx,WM_MAX155
 ja .bad
 cmp byte [ed_child166+edx-1],al
 jne .bad
 clc
 ret
.bad: stc
 ret
; EBP owner, EAX snapshot, preserve all regs.
ed_dialog_open166:
 pushad
 cmp byte [ed_child166+ebp-1],0
 jne .done
 cmp dword [eax+ED_MODE158],4
 je .done
 mov esi,ed_open_title158
 cmp dword [eax+ED_MODE158],1
 je .create
 mov esi,ed_save_title158
.create:
 push esi
 call wm_menu_close
 pop esi
 mov eax,100
 mov ebx,90
 mov ecx,440
 mov edx,350
 call wm_create
 jc .done
 mov byte [sm_window_kind155+eax-1],14
 mov edx,ebp
 mov [ed_parent166+eax-1],dl
 mov [ed_child166+ebp-1],al
 mov byte [ed_combo166+eax-1],0
 mov byte [ed_combo_top166+eax-1],0
 mov dword [ed_name_left193+eax*4-4],0
 mov dword [ed_hoverrow166+eax*4-4],-1
 call wm_geometry_dirty
 mov eax,ebp
 call wm_geometry_dirty
.done: popad
 ret

ed_dialog_detach166:
 pushad
 movzx eax,byte [ed_child166+ebp-1]
 test eax,eax
 jz .done
 mov byte [ed_child166+ebp-1],0
 mov byte [ed_parent166+eax-1],0
 mov byte [sm_window_kind155+eax-1],0
 cmp eax,[scroll_handle166]
 jne .drop
 mov dword [scroll_handle166],0
.drop: call wm_destroy
 mov eax,ebp
 call wm_geometry_dirty
.done: popad
 ret
; Geometry shared by drawing, hit testing, wheel and drag. EAX width, EDX
; height; top is 88, each row 16 px. Dialog remains resizable below usable
; client size; controls are hidden rather than drawing beyond the frame.
ed_dgeom166:
 cmp eax,300
 jb .bad
 cmp edx,180
 jb .bad
 mov [ed_dw166],eax
 sub eax,32
 shr eax,1
 mov [ed_lw166],eax
 add eax,20
 mov [ed_fx166],eax
 mov eax,edx
 sub eax,164
 shr eax,4
 cmp eax,24
 jbe .rows
 mov eax,24
.rows: test eax,eax
 jz .bad
 mov [ed_lrows166],eax
 shl eax,4
 add eax,90
 mov [ed_lend166],eax
 mov eax,edx
 sub eax,68
 mov [ed_namey166],eax
 add eax,24
 mov [ed_buttony166],eax
 clc
 ret
.bad: stc
 ret
; Alias painter: EBP dialog handle, EDI window record.
ed_alias_draw166:
 pushad
 mov [btn_paint167],ebp
 mov eax,ebp
 call ed_alias166
 jc .pass
 mov [ed_dialog_handle166],ebp
 mov ebp,edx
 mov edi,[ed_views161+ebp*4-4]
 test edi,edi
 jz .used
 ; Clear the whole client (including the old demo label position).
 cmp dword [gfx_height],44
 jb .used
 mov eax,4
 mov ebx,44
 mov ecx,[gfx_width]
 sub ecx,8
 mov esi,[gfx_height]
 sub esi,44
 mov dx,WIN95_FACE
 call gfx_fillrect
 cmp dword [edi+ED_MODE158],3
 jae .confirm
 call ed_dialog_draw166
 jmp .status
.confirm:
 mov eax,12
 mov ebx,56
 mov esi,ed_overwrite158
 call ed_label158
 mov eax,12
 mov ebx,100
 mov esi,ed_yes158
 call ed_button158
 mov eax,88
 mov esi,ed_no158
 call ed_button158
 mov eax,164
 mov esi,ed_cancel158
 call ed_button158
.status:
 mov eax,8
 mov ebx,[gfx_height]
 sub ebx,20
 mov ecx,[gfx_width]
 sub ecx,16
 mov esi,16
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_sunken
 add eax,4
 lea esi,[edi+ED_STATUS158]
 call ed_label158
.used: popad
 stc
 ret
.pass: popad
 clc
 ret
; Only the filename rectangle is modified on a normal keystroke. A cache
; miss or any competing overlay falls back to ed_mark161 and normal paint.
ed_name_paint166:
 pushad
 mov eax,78
 mov ebx,[ed_namey166]
 mov ecx,[ed_dw166]
 sub ecx,90
 mov esi,20
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 ; Keep a per-window first visible character, advance only as needed.
 lea esi,[edi+ED_DNAME166]
 xor ecx,ecx
.len193:
 cmp ecx,127
 jae .length193
 cmp byte [esi+ecx],0
 je .length193
 inc ecx
 jmp .len193
.length193:
 mov edx,[edi+ED_NAMECUR193]
 cmp edx,ecx
 jbe .cursor193
 mov edx,ecx
.cursor193:
 mov eax,[ed_dialog_handle166]
 cmp eax,1
 jb .no_handle193
 cmp eax,WM_MAX155
 jbe .handle193
.no_handle193:
 mov eax,ebp
.handle193:
 mov ecx,[ed_name_left193+eax*4-4]
 cmp ecx,edx
 jbe .left193
 mov ecx,edx
.left193:
 ; Measure exactly the proportional-font prefix up to the caret.
 push eax
 push edx
 mov bl,[esi+edx]
 mov byte [esi+edx],0
 push ebx
 add esi,ecx
.fit193:
 call ui_menu_width153
 mov ebx,[ed_dw166]
 sub ebx,100
 cmp eax,ebx
 jb .fit_ok193
 inc esi
 inc ecx
 jmp .fit193
.fit_ok193:
 mov [ed_name_caret193],eax
 pop ebx
 pop edx
 mov [edi+ED_DNAME166+edx],bl
 pop eax
 mov [ed_name_left193+eax*4-4],ecx
 mov eax,82
 mov ebx,[ed_namey166]
 add ebx,2
 mov ecx,[ed_dw166]
 sub ecx,15
 xor edx,edx
 call ui_menu_normal
 cmp dword [edi+ED_NAMEFOCUS193],0
 je .done193
 mov eax,[ed_dialog_handle166]
 cmp eax,[wm_focus]
 jne .done193
 mov eax,[ed_name_caret193]
 add eax,82
 mov ebx,[ed_namey166]
 add ebx,3
 mov ecx,1
 mov esi,14
 xor edx,edx
 call gfx_fillrect
.done193:
 popad
 ret
; EAX editor snapshot, EBP owner. CF if the direct update was published.
ed_fast_name166:
 pushad
 mov [ed_name_view166],eax
 cmp byte [comp_dirty],0
 jne .fallback
 call ed_safe161
 jc .fallback
 movzx eax,byte [ed_child166+ebp-1]
 test eax,eax
 jnz .physical
 mov eax,ebp
.physical:
 cmp eax,[wm_focus]
 jne .fallback
 cmp byte [ed_combo166+eax-1],0
 jne .fallback
 cmp byte [comp_valid+eax-1],1
 jne .fallback
 cmp [comp_focus+eax*4-4],eax
 jne .fallback
 call sh_visible
 jc .fallback
 mov ecx,[edi+WM_W]
 imul ecx,[edi+WM_H]
 mov ebx,COMP_EXTRA155
 cmp ecx,0x20000
 ja .large
 cmp dword [comp_extra_large157],0
 jne .fallback
 mov ecx,eax
 sub ecx,4
 and ecx,3
 cmp [comp_extra_slots157+ecx*4],eax
 jne .fallback
 shl ecx,18
 add ebx,ecx
 jmp .cache
.large:
 cmp [comp_extra_large157],eax
 jne .fallback
.cache:
 mov [ed_dialog_handle166],eax
 mov [ed_name_cache166],ebx
 mov [ed_name_win166],edi
 mov eax,[edi+WM_W]
 mov edx,[edi+WM_H]
 call ed_dgeom166
 jc .fallback
 ; Window-local render using the live cache's stride.
 mov [gfx_base],ebx
 mov eax,[edi+WM_W]
 mov [gfx_width],eax
 shl eax,1
 mov [gfx_pitch],eax
 mov [ed_name_pitch166],eax
 mov eax,[edi+WM_H]
 mov [gfx_height],eax
 mov edi,[ed_name_view166]
 call ed_name_paint166
 ; Publish only the affected rows, clipping against the desktop work area.
 mov edi,[ed_name_win166]
 mov eax,[edi+WM_X]
 add eax,78
 cmp eax,[comp_width259]
 jae .restored
 mov ecx,[comp_width259]
 sub ecx,eax
 mov ebx,[ed_dw166]
 sub ebx,90
 cmp ecx,ebx
 jbe .width
 mov ecx,ebx
.width:
 mov ebx,[edi+WM_Y]
 add ebx,[ed_namey166]
 cmp ebx,[comp_work_h352]
 jae .restored
 mov [comp_move_y0],ebx
 mov edx,[comp_work_h352]
 sub edx,ebx
 cmp edx,20
 jbe .height
 mov edx,20
.height:
 lea esi,[ebx+edx]
 mov [comp_move_y1],esi
 imul ebx,[comp_pitch259]
 lea edi,[COMP_DESK+ebx+eax*2]
 mov esi,[ed_namey166]
 imul esi,[ed_name_pitch166]
 add esi,[ed_name_cache166]
 add esi,156
 cld
.copy:
 push ecx
 push esi
 push edi
 rep movsw
 pop edi
 pop esi
 pop ecx
 add esi,[ed_name_pitch166]
 add edi,[comp_pitch259]
 dec edx
 jnz .copy
 call comp_target
 call wm_cursor_update
 mov byte [comp_only_cursor],2
 call comp_publish
 inc dword [ed_name_fast_frames166]
 popad
 stc
 ret
.restored:
 call comp_target
 popad
 stc
 ret
.fallback:
 popad
 clc
 ret
ed_name_win166 dd 0
ed_name_view166 dd 0
ed_name_cache166 dd 0
ed_name_pitch166 dd 0
ed_name_fast_frames166 dd 0
; Render normal file chooser from a validated presentation snapshot. EBP
; editor handle, EDI snapshot, ed_dialog_handle166 physical view handle.
ed_dialog_draw166:
 pushad
 mov eax,[gfx_width]
 mov edx,[gfx_height]
 call ed_dgeom166
 jc .done
 mov ecx,[ed_lrows166]
 cmp ecx,[edi+ED_DROWS166]
 je .ready
 mov eax,11
 xor edx,edx
 call ed_call158
 test eax,eax
 jz .done
 mov edi,eax
.ready:
 mov eax,12
 mov ebx,46
 mov esi,ed_drive_label166
 call ed_label158
 mov eax,64
 mov ebx,44
 mov ecx,96
 mov esi,20
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 mov eax,[edi+ED_DRIVE166]
 mov [ed_drive_text166],al
 mov eax,70
 mov ebx,46
 mov esi,ed_drive_text166
 mov ecx,143
 xor edx,edx
 call ui_menu_normal
 mov eax,144
 mov ebx,47
 push edi
 mov edi,1
 call ed_arrow_draw162
 pop edi
 mov eax,168
 mov ebx,46
 lea esi,[edi+ED_DIR158]
 call ed_label158
 mov eax,12
 mov ebx,70
 mov esi,ed_dirs158
 call ed_label158
 mov eax,[ed_fx166]
 mov esi,ed_files158
 call ed_label158
 xor eax,eax
 call .list
 mov eax,1
 call .list
 mov eax,12
 mov ebx,[ed_namey166]
 add ebx,2
 mov esi,ed_name158
 call ed_label158
 call ed_name_paint166
 mov eax,12
 mov ebx,[ed_buttony166]
 mov esi,ed_prev166
 call ed_button158
 mov eax,82
 mov esi,ed_next166
 call ed_button158
 mov eax,[ed_dw166]
 sub eax,148
 mov esi,ed_open158
 cmp dword [edi+ED_MODE158],1
 je .action
 mov esi,ed_save158
.action: call ed_button158
 mov eax,[ed_dw166]
 sub eax,78
 mov esi,ed_cancel158
 call ed_button158
 mov eax,[ed_dialog_handle166]
 cmp byte [ed_combo166+eax-1],0
 je .done
 call ed_combo_draw166
.done: popad
 ret
.list:
 pushad
 mov [ed_axisdraw166],eax
 mov eax,12
 cmp dword [ed_axisdraw166],0
 je .lx
 mov eax,[ed_fx166]
.lx: mov [ed_lx166],eax
 mov ebx,88
 mov ecx,[ed_lw166]
 mov esi,[ed_lend166]
 sub esi,ebx
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 mov dword [ed_listrow166],0
.row:
 mov eax,[ed_listrow166]
 cmp eax,[ed_lrows166]
 jae .bar
 imul esi,eax,48
 add esi,ED_DLIST166
 cmp dword [ed_axisdraw166],0
 je .ptr
 add esi,24*48
.ptr: add esi,edi
 cmp byte [esi],0
 je .bar
 mov ebx,eax
 shl ebx,4
 add ebx,90
 mov ecx,[ed_dialog_handle166]
 mov edx,[ed_axisdraw166]
 shl edx,8
 or edx,eax
 cmp dword [ed_axisdraw166],0
 jne .hover193
 bt dword [edi+ED_DIRSELECT193],eax
 jc .highlight193
.hover193:
 cmp edx,[ed_hoverrow166+ecx*4-4]
 jne .plain
.highlight193:
 push esi
 mov eax,[ed_lx166]
 inc eax
 mov ecx,[ed_lw166]
 sub ecx,16
 mov esi,16
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 pop esi
 mov dx,WIN95_HIGHLIGHT
 jmp .text
.plain: xor edx,edx
.text: mov eax,[ed_lx166]
 add eax,4
 mov ecx,[ed_lx166]
 add ecx,[ed_lw166]
 sub ecx,16
 call ui_menu_normal
 inc dword [ed_listrow166]
 jmp .row
.bar:
 mov eax,[ed_lx166]
 add eax,[ed_lw166]
 sub eax,15
 mov ebx,90
 mov esi,[ed_lend166]
 sub esi,90
 mov ecx,[ed_lrows166]
 mov edx,[edi+ED_DP166]
 mov ebp,[edi+ED_DT166]
 cmp dword [ed_axisdraw166],0
 je .drawbar
 mov edx,[edi+ED_FP166]
 mov ebp,[edi+ED_FT166]
.drawbar: call vbar_draw166
 popad
 ret
; EAX x, EBX y, ESI total pixels, ECX visible count, EBP total count,
; EDX top (not distance from bottom). Shared vertical track.
vbar_draw166:
 pushad
 cmp esi,36
 jb .done
 mov [bar_x166],eax
 mov [bar_y166],ebx
 mov [bar_len166],esi
 push ecx
 push edx
 mov ecx,14
 mov dx,WIN95_LIGHT
 call gfx_fillrect
 call wm_sunken
 push edi
 xor edi,edi
 call ed_arrow_draw162
 add ebx,esi
 sub ebx,14
 mov edi,1
 call ed_arrow_draw162
 pop edi
 pop edx
 pop ecx
 mov eax,esi
 mov ebx,ebp
 call ed_scroll_geometry162
 jnc .thumb
 ; All rows fit, a full-length thumb indicates no scrolling available.
 mov eax,[bar_len166]
 sub eax,28
 xor edx,edx
.thumb:
 mov esi,eax
 mov ebx,[bar_y166]
 add ebx,14
 add ebx,edx
 mov eax,[bar_x166]
 mov ecx,14
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
.done: popad
 ret
; Draw combo popup from available drive mask. Fit as many rows as the
; current window allows; wheel can advance through remaining drives.
ed_combo_draw166:
 pushad
 mov eax,[ed_dialog_handle166]
 movzx ecx,byte [ed_combo_top166+eax-1]
 mov edx,[edi+ED_DRIVES166]
 mov ebx,64
 xor ebp,ebp
 xor esi,esi
.row:
 cmp esi,26
 jae .done
 bt edx,esi
 jnc .next
 test ecx,ecx
 jz .visible
 dec ecx
 jmp .next
.visible:
 mov eax,ebx
 add eax,16
 cmp eax,[ed_namey166]
 jae .done
 push ecx
 push edx
 mov eax,64
 mov ecx,96
 push esi
 mov esi,16
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 pop esi
 mov eax,esi
 add eax,'A'
 mov [ed_drive_text166],al
 mov eax,[ed_dialog_handle166]
 mov eax,[ed_hoverrow166+eax*4-4]
 sub eax,0x200
 cmp eax,esi
 jne .plain167
 push esi
 mov eax,65
 mov ecx,94
 mov esi,16
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 pop esi
 mov dx,WIN95_HIGHLIGHT
 jmp .ink167
.plain167: xor edx,edx
.ink167:
 mov eax,70
 push esi
 mov esi,ed_drive_text166
 mov ecx,159
 call ui_menu_normal
 pop esi
 pop edx
 pop ecx
 add ebx,16
.next: inc esi
 jmp .row
.done: popad
 ret
; Determine dialog target from EAX physical window, with EDI live window
; record on output and EBP editor owner. CF if not a file chooser.
ed_dtarget166:
 call ed_alias166
 jc .parent
 mov ebp,edx
 jmp .view
.parent:
 call ed_is158
 jc .bad
 cmp byte [ed_child166+eax-1],0
 jne .bad
 mov ebp,eax
.view:
 call wm_get
 jc .bad
 mov esi,[ed_views161+ebp*4-4]
 test esi,esi
 jz .bad
 cmp dword [esi+ED_MODE158],1
 jb .bad
 cmp dword [esi+ED_MODE158],2
 jbe .yes
 cmp dword [esi+ED_MODE158],4
 jne .bad
 cmp eax,ebp
 je .bad
.yes: clc
 ret
.bad: stc
 ret
; Shared list hit: local X in ECX, local Y in EBX; EDX axis and EAX
; row, CF outside. The bar is distinguished by the caller.
ed_lhit166:
 cmp ebx,90
 jb .bad
 cmp ebx,[ed_lend166]
 jae .bad
 mov edx,0
 cmp ecx,12
 jb .bad
 mov eax,[ed_lw166]
 add eax,12
 cmp ecx,eax
 jb .row
 mov edx,1
 cmp ecx,[ed_fx166]
 jb .bad
 mov eax,[ed_fx166]
 add eax,[ed_lw166]
 cmp ecx,eax
 jae .bad
.row: mov eax,ebx
 sub eax,90
 shr eax,4
 clc
 ret
.bad: stc
 ret
; Idle hover only. Repaint on transition, not every MouseMove.
ed_hover166:
 pushad
 test dword [edi+12],1
 jnz .done
 cmp dword [wm_button],0
 jne .done
 cmp dword [wm_drag],0
 jne .done
 cmp dword [wm_resize_id],0
 jne .done
 cmp byte [sh_menu],0
 jne .clear
 cmp dword [app_menu_owner],0
 jne .clear
 cmp dword [wm_system_menu],0
 jne .clear
 cmp byte [wm_switch_active154],0
 jne .clear
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call wm_hit
 mov [ed_hovercandidate166],eax
 call ed_dtarget166
 jc .clear
 cmp dword [esi+ED_MODE158],2
 ja .clear
 mov eax,[ed_hovercandidate166]
 cmp byte [ed_combo166+eax-1],0
 je .normal168
 mov eax,[edi+WM_W]
 mov edx,[edi+WM_H]
 call ed_dgeom166
 jc .clear
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 cmp ecx,64
 jb .clear
 cmp ecx,160
 jae .clear
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,64
 jb .clear
 lea eax,[ebx+16]
 and eax,0xfffffff0
 cmp eax,[ed_namey166]
 jae .clear
 sub ebx,64
 shr ebx,4
 mov eax,[ed_hovercandidate166]
 movzx ecx,byte [ed_combo_top166+eax-1]
 add ebx,ecx
 xor eax,eax
.combo168:
 cmp eax,26
 jae .clear
 bt [esi+ED_DRIVES166],eax
 jnc .next168
 test ebx,ebx
 jz .found168
 dec ebx
.next168: inc eax
 jmp .combo168
.found168: add eax,0x200
 jmp .set168
.normal168:
 mov eax,[edi+WM_W]
 mov edx,[edi+WM_H]
 call ed_dgeom166
 jc .clear
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 call ed_lhit166
 jc .clear
 ; Do not highlight the scrollbar or empty rows.
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,12
 test edx,edx
 jz .edge
 mov ebx,[ed_fx166]
.edge: add ebx,[ed_lw166]
 sub ebx,15
 cmp ecx,ebx
 jae .clear
 mov ecx,eax
 test edx,edx
 jnz .file
 add ecx,[esi+ED_DP166]
 cmp ecx,[esi+ED_DT166]
 jae .clear
 jmp .encode
.file: add ecx,[esi+ED_FP166]
 cmp ecx,[esi+ED_FT166]
 jae .clear
.encode: shl edx,8
 or eax,edx
.set168:
 mov edx,[ed_hovercandidate166]
 cmp edx,[ed_hoverhandle166]
 jne .new
 cmp eax,[ed_hoverrow166+edx*4-4]
 je .done
.new: push eax
 push edx
 call .clear_old
 pop edx
 pop eax
 mov [ed_hoverhandle166],edx
 mov [ed_hoverrow166+edx*4-4],eax
 mov eax,edx
 call ed_mark161
 jmp .done
.clear: call .clear_old
.done: popad
 ret
.clear_old:
 mov eax,[ed_hoverhandle166]
 test eax,eax
 jz .old_done
 mov dword [ed_hoverhandle166],0
 mov dword [ed_hoverrow166+eax*4-4],-1
 call wm_get
 jc .old_done
 call ed_mark161
.old_done: ret
; Client click after title/resize hit tests. No other window is blocked.
ed_dialog_click166:
 pushad
 mov [ed_clickhandle166],eax
 call ed_dtarget166
 jc .pass
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,22
 jb .pass
 cmp dword [esi+ED_MODE158],4
 je .confirm
 mov eax,[edi+WM_W]
 mov edx,[edi+WM_H]
 call ed_dgeom166
 jc .used
 mov eax,[ed_clickhandle166]
 cmp byte [ed_combo166+eax-1],0
 je .no_combo
 ; Click a visible combo entry, mapped by ordinal to actual drive letter.
 mov byte [ed_combo166+eax-1],0
 mov dword [ed_hoverrow166+eax*4-4],-1
 cmp ecx,64
 jb .combo_cancel
 cmp ecx,160
 jae .combo_cancel
 cmp ebx,64
 jb .combo_cancel
 lea edx,[ebx+16]
 and edx,0xfffffff0
 cmp edx,[ed_namey166]
 jae .combo_cancel
 sub ebx,64
 shr ebx,4
 movzx ecx,byte [ed_combo_top166+eax-1]
 add ebx,ecx
 xor ecx,ecx
.combo_scan:
 cmp ecx,26
 jae .combo_cancel
 bt [esi+ED_DRIVES166],ecx
 jnc .combo_next
 test ebx,ebx
 jz .combo_send
 dec ebx
.combo_next: inc ecx
 jmp .combo_scan
.combo_send: add ecx,200
 jmp .send
.combo_cancel: mov eax,[ed_clickhandle166]
 call ed_mark161
 jmp .used
.no_combo:
 cmp ebx,44
 jb .used
 cmp ebx,64
 jae .buttons
 cmp ecx,64
 jb .used
 cmp ecx,160
 jae .used
 mov byte [ed_combo166+eax-1],1
 mov dword [ed_hoverrow166+eax*4-4],-1
 mov byte [ed_combo_top166+eax-1],0
 call ed_mark161
 jmp .used
.buttons:
 cmp ebx,[ed_namey166]
 jb .button_area193
 mov eax,[ed_namey166]
 add eax,20
 cmp ebx,eax
 jae .button_area193
 cmp ecx,78
 jb .used
 mov eax,[ed_dw166]
 sub eax,12
 cmp ecx,eax
 jae .used
 mov ecx,406
 jmp .send
.button_area193:
 cmp ebx,[ed_buttony166]
 jb .list
 mov eax,[ed_buttony166]
 add eax,20
 cmp ebx,eax
 jae .used
 cmp ecx,12
 jb .used
 cmp ecx,78
 jb .prev
 cmp ecx,82
 jb .used
 cmp ecx,148
 jb .next
 mov eax,[ed_dw166]
 sub eax,148
 cmp ecx,eax
 jb .used
 add eax,66
 cmp ecx,eax
 jb .yes
 add eax,4
 cmp ecx,eax
 jb .used
 add eax,66
 cmp ecx,eax
 jb .cancel
 jmp .used
.prev: mov ecx,4
 jmp .arm167
.next: mov ecx,5
 jmp .arm167
.list:
 call ed_lhit166
 jc .used
 mov [ed_clickrow166],eax
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 mov ecx,12
 test edx,edx
 jz .right
 mov ecx,[ed_fx166]
.right: add ecx,[ed_lw166]
 sub ecx,15
 cmp eax,ecx
 jb .entry
 mov eax,[ed_clickhandle166]
 call ed_scroll_start166
 jmp .used
.entry: mov ecx,[ed_clickrow166]
 test edx,edx
 jnz .file
 ; Single click selects, double click enters the directory. Ctrl toggles.
 cmp byte [input_ctrl],0
 jne .toggle193
 mov eax,[ed_clickhandle166]
 or eax,0x10000
 call wm_double_click
 jc .enter193
 add ecx,300
 jmp .send
.toggle193:
 call wm_click_reset
 add ecx,330
 jmp .send
.enter193:
 add ecx,100
 jmp .send
.file: add ecx,130
 jmp .send
.confirm:
 cmp ebx,100
 jb .used
 cmp ebx,120
 jae .used
 cmp ecx,12
 jb .used
 cmp ecx,78
 jb .yes
 cmp ecx,88
 jb .used
 cmp ecx,154
 jb .no
 cmp ecx,164
 jb .used
 cmp ecx,230
 jae .used
.cancel: mov ecx,3
 jmp .arm167
.yes: mov ecx,1
 jmp .arm167
.no: mov ecx,2
.arm167:
 mov eax,[ed_clickhandle166]
 mov ebx,100
 cmp dword [esi+ED_MODE158],4
 je .confirm_rect167
 mov ebx,[ed_buttony166]
 mov edx,12
 cmp ecx,4
 je .capture167
 mov edx,82
 cmp ecx,5
 je .capture167
 mov edx,[ed_dw166]
 sub edx,148
 cmp ecx,1
 je .capture167
 add edx,70
 jmp .capture167
.confirm_rect167:
 mov edx,ecx
 dec edx
 imul edx,76
 add edx,12
.capture167:
 mov esi,1
 call btn_arm167
 jmp .used
.send:
 mov eax,4
 xor edx,edx
 call ed_call158
 call ed_changed158
.used: popad
 stc
 ret
.pass: popad
 clc
 ret
; EAX physical window, EBP signed wheel delta. Preserve registers and CF.
ed_dialog_wheel166:
 pushad
 mov [ed_wheel166],ebp
 mov [ed_clickhandle166],eax
 call ed_dtarget166
 jc .pass
 cmp dword [esi+ED_MODE158],2
 ja .used
 mov eax,[edi+WM_W]
 mov edx,[edi+WM_H]
 call ed_dgeom166
 jc .used
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 mov eax,[ed_clickhandle166]
 cmp byte [ed_combo166+eax-1],0
 je .list
 cmp ecx,64
 jb .used
 cmp ecx,160
 jae .used
 movzx ecx,byte [ed_combo_top166+eax-1]
 sub ecx,[ed_wheel166]
 jns .top_nonneg
 xor ecx,ecx
.top_nonneg:
 ; Count actual available drives, avoid scrolling to blank space.
 mov edx,[esi+ED_DRIVES166]
 xor ebx,ebx
.count: test edx,edx
 jz .bounded
 shr edx,1
 adc ebx,0
 jmp .count
.bounded: test ebx,ebx
 jz .used
 ; Scroll only when the available drives do not all fit in the popup.
 ; Last visible row ends strictly above the File name field.
 mov edx,[ed_namey166]
 sub edx,65
 shr edx,4
 sub ebx,edx
 jns .max_top195
 xor ebx,ebx
.max_top195:
 cmp ecx,ebx
 jbe .set
 mov ecx,ebx
.set: mov [ed_combo_top166+eax-1],cl
 call ed_mark161
 jmp .used
.list:
 call ed_lhit166
 jc .used
 mov ecx,[esi+ED_DP166]
 test edx,edx
 jz .wheel
 mov ecx,[esi+ED_FP166]
.wheel: mov eax,[ed_wheel166]
 imul eax,3
 sub ecx,eax
 jns .send
 xor ecx,ecx
.send: mov eax,10
 call ed_call158
 call ed_changed158
.used: popad
 stc
 ret
.pass: popad
 clc
 ret
; Shared vertical capture geometry. Start from top-ordinal for both kinds.
; EAX window, EDX axis (0 dirs/1 files); EBP owner; ESI snapshot, EBX local Y.
ed_scroll_start166:
 pushad
 mov [scroll_handle166],eax
 mov [scroll_owner166],ebp
 mov [scroll_axis166],edx
 mov byte [scroll_dos166],0
 mov eax,[ed_lend166]
 sub eax,90
 mov [scroll_length166],eax
 mov dword [scroll_y166],90
 mov ecx,[ed_lrows166]
 mov eax,[esi+ED_DT166]
 mov edx,[esi+ED_DP166]
 cmp dword [scroll_axis166],0
 je .calc
 mov eax,[esi+ED_FT166]
 mov edx,[esi+ED_FP166]
.calc: sub eax,ecx
 jbe .cancel
 mov [scroll_max166],eax
 mov [scroll_start166],edx
 mov [scroll_vis166],ecx
 sub ebx,[scroll_y166]
 call scroll_press166
 jmp .done
.cancel: mov dword [scroll_handle166],0
.done: popad
 ret
; EAX DOS physical window. Called after client hit tests.
dos_scroll_start166:
 pushad
 mov [scroll_handle166],eax
 mov [scroll_owner166],eax
 mov byte [scroll_dos166],1
 mov dword [scroll_axis166],0
 mov eax,[edi+WM_H]
 sub eax,66
 mov [scroll_length166],eax
 mov dword [scroll_y166],44
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 call panel_call159
 test eax,eax
 jz .cancel
 mov ecx,[eax+808]
 mov edx,[eax+9016]
 test edx,edx
 jz .cancel
 mov [scroll_max166],edx
 sub edx,[eax+9012]
 mov [scroll_start166],edx
 mov [scroll_vis166],ecx
 sub ebx,44
 call scroll_press166
 jmp .done
.cancel: mov dword [scroll_handle166],0
.done: popad
 ret
; EBX offset of press. Track click pages, thumb retains grab offset.
scroll_press166:
 mov [scroll_hit166],ebx
 mov byte [scroll_drag166],0
 cmp dword [scroll_length166],36
 jb .cancel
 cmp ebx,0
 jl .cancel
 cmp ebx,[scroll_length166]
 jae .cancel
 cmp ebx,14
 jb .up
 mov eax,[scroll_length166]
 sub eax,14
 cmp ebx,eax
 jae .down
 mov eax,[scroll_length166]
 mov ecx,[scroll_vis166]
 mov ebx,[scroll_max166]
 add ebx,ecx
 mov edx,[scroll_start166]
 call ed_scroll_geometry162
 jc .cancel
 mov ebx,[scroll_hit166]
 sub ebx,14
 sub ebx,edx
 js .page_up
 cmp ebx,eax
 jae .page_down
 mov [scroll_grab166],ebx
 mov [scroll_travel166],ecx
 mov byte [scroll_drag166],1
 ret
.up: mov ecx,[scroll_start166]
 test ecx,ecx
 jz .done
 dec ecx
 jmp scroll_send166
.down: mov ecx,[scroll_start166]
 cmp ecx,[scroll_max166]
 jae .done
 inc ecx
 jmp scroll_send166
.page_up: mov ecx,[scroll_start166]
 sub ecx,[scroll_vis166]
 jnc .page_send
 xor ecx,ecx
.page_send: jmp scroll_send166
.page_down: mov ecx,[scroll_start166]
 add ecx,[scroll_vis166]
 cmp ecx,[scroll_max166]
 jbe .page_send
 mov ecx,[scroll_max166]
 jmp .page_send
.cancel: mov dword [scroll_handle166],0
.done: ret

scroll_send166:
 mov ebp,[scroll_owner166]
 cmp byte [scroll_dos166],0
 jne .dos
 mov eax,10
 mov edx,[scroll_axis166]
 call ed_call158
 call ed_changed158
 ret
.dos:
 mov edx,[scroll_max166]
 sub edx,ecx
 mov ecx,3
 mov eax,2
 call panel_call159
 call panel_changed159
 ret
; Before frame/input dispatch, only consume a previously captured bar.
scroll_capture166:
 pushad
 mov eax,[scroll_handle166]
 test eax,eax
 jz .pass
 test dword [edi+12],1
 jz .release
 call sh_visible
 jc .release
 cmp eax,[wm_focus]
 jne .release
 cmp byte [scroll_drag166],0
 je .used
 mov eax,[gfx_cursor_y]
 sub eax,[edi+WM_Y]
 sub eax,[scroll_y166]
 sub eax,14
 sub eax,[scroll_grab166]
 jns .positive
 xor eax,eax
.positive: mov ecx,[scroll_travel166]
 test ecx,ecx
 jz .used
 cmp eax,ecx
 jbe .scale
 mov eax,ecx
.scale: mul dword [scroll_max166]
 div ecx
 cmp eax,[scroll_start166]
 je .used
 mov [scroll_start166],eax
 mov ecx,eax
 call scroll_send166
 jmp .used
.release: mov dword [scroll_handle166],0
 mov dword [wm_button],0
.used: popad
 stc
 ret
.pass: popad
 clc
 ret
 ; Stage 167 shared client TButton capture. No application callback on down.
 ; EAX physical window, EBP application owner, ECX action, EDX local left,
 ; EBX local top, ESI dispatcher (1 editor, 2 panel). Rect = 66 x 20.
btn_arm167:
 pushad
 mov [btn_handle167],eax
 mov [btn_owner167],ebp
 mov [btn_action167],ecx
 mov [btn_x167],edx
 mov [btn_y167],ebx
 mov [btn_type167],esi
 mov dword [btn_w168],66
 mov dword [btn_h168],20
 cmp esi,3
 jne .default168
 mov dword [btn_w168],36
 mov dword [btn_h168],24
.default168:
 mov byte [btn_state167],1
 mov dword [btn_mode167],-1
 cmp esi,1
 jne .dirty
 mov ecx,[ed_views161+ebp*4-4]
 test ecx,ecx
 jz .dirty
 mov ecx,[ecx+ED_MODE158]
 mov [btn_mode167],ecx
.dirty:
 call btn_dirty167
 popad
 ret
; Mark only the affected window surface. A foreground-only repaint is used
; when safe by ed_mark161; this also works for ordinary panel surfaces.
btn_dirty167:
 pushad
 mov eax,[btn_handle167]
 cmp eax,1
 jb .done
 cmp eax,WM_MAX155
 ja .done
 call wm_get
 jc .done
 cmp dword [btn_type167],3
 jne .ordinary239
 mov ebp,eax
 mov ecx,[btn_action167]
 sub ecx,100
 cmp ecx,30
 jae .ordinary239
 xor edx,edx
 bts edx,ecx
 call cal_mark239
 jmp .done
.ordinary239:
 call ed_mark161
.done: popad
 ret
; Cancel irrevocably until release (moving back inside cannot rearm).
btn_cancel167:
 cmp byte [btn_state167],1
 jne .done
 mov byte [btn_state167],2
 call btn_dirty167
.done: ret
; EAX next focus, before assignment by the window manager.
; Full paint required for any focus change during a pressed gesture.
btn_focus_change167:
 cmp eax,[wm_focus]
 je .done
 cmp byte [btn_state167],1
 jne .legacy
 call btn_cancel167
 mov byte [comp_dirty],1
.legacy:
 call dlg_button_cancel167
 call frame_cancel221
.done: ret
; Called while destroying a live handle, before handle reuse.
btn_destroy167:
 cmp eax,[btn_handle167]
 je btn_cancel167
 cmp eax,[btn_owner167]
 je btn_cancel167
 ret
; EAX, EBX original button rectangle in its local surface. CF = sunken.
btn_pressed167:
 cmp byte [btn_force167],1
 je .yes
 cmp byte [btn_state167],1
 jne .no
 push ecx
 mov ecx,[btn_paint167]
 cmp ecx,[btn_handle167]
 pop ecx
 jne .no
 cmp eax,[btn_x167]
 jne .no
 cmp ebx,[btn_y167]
 jne .no
.yes: stc
 ret
.no: clc
 ret
; EDI input event. Own the gesture, including canceled release.
btn_event167:
 cmp byte [btn_state167],0
 je .pass
 pushad
 mov eax,[edi+12]
 and eax,1
 mov [wm_button],eax
 cmp byte [btn_state167],1
 jne .finish
 cmp byte [sh_menu],0
 jne .cancel
 cmp dword [wm_system_menu],0
 jne .cancel
 cmp dword [app_menu_owner],0
 jne .cancel
 cmp byte [wm_switch_active154],0
 jne .cancel
 cmp byte [launch_modal160],0
 jne .cancel
 mov eax,[btn_handle167]
 cmp eax,[wm_focus]
 jne .cancel
 call sh_visible
 jc .cancel
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 cmp ecx,[edi+WM_W]
 jae .cancel
 sub ecx,[btn_x167]
 cmp ecx,[btn_w168]
 jae .cancel
 mov ecx,[gfx_cursor_y]
 sub ecx,[edi+WM_Y]
 cmp ecx,[edi+WM_H]
 jae .cancel
 sub ecx,[btn_y167]
 cmp ecx,[btn_h168]
 jae .cancel
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 cmp ebx,[comp_work_h352]
 jae .cancel
 call wm_hit
 cmp eax,[btn_handle167]
 jne .cancel
 cmp dword [wm_button],0
 jne .used
 ; Restore the visual state before dispatch (callback may destroy window).
 mov byte [btn_state167],0
 call btn_dirty167
 mov ebp,[btn_owner167]
 mov eax,ebp
 call wm_get
 jc .used
 cmp dword [btn_type167],1
 jne .panel
 call ed_is158
 jc .used
 mov eax,[ed_views161+ebp*4-4]
 test eax,eax
 jz .used
 mov ecx,[eax+ED_MODE158]
 cmp ecx,[btn_mode167]
 jne .used
 mov eax,4
 mov ecx,[btn_action167]
 xor edx,edx
 call ed_call158
 call ed_changed158
 jmp .used
.panel:
 mov eax,2
 mov ecx,[btn_action167]
 mov edx,[timer_ticks]
 call panel_call159
 call panel_changed159
 jmp .used
.cancel:
 call btn_cancel167
.finish:
 cmp dword [wm_button],0
 jne .used
 mov byte [btn_state167],0
.used: popad
 stc
 ret
.pass: clc
 ret
btn_handle167 dd 0
btn_owner167 dd 0
btn_action167 dd 0
btn_x167 dd 0
btn_y167 dd 0
btn_type167 dd 0
btn_mode167 dd 0
btn_w168 dd 66
btn_h168 dd 20
btn_paint167 dd 0
btn_state167 db 0
btn_force167 db 0

ed_name_left193 times WM_MAX155 dd 0
ed_name_caret193 dd 0
ed_folder_right193 dd 0
ed_child166 times WM_MAX155 db 0
ed_parent166 times WM_MAX155 db 0
ed_combo166 times WM_MAX155 db 0
ed_combo_top166 times WM_MAX155 db 0
ed_hoverrow166 times WM_MAX155 dd 0
ed_hoverhandle166 dd 0
ed_hovercandidate166 dd 0
ed_dialog_handle166 dd 0
ed_dw166 dd 0
ed_lw166 dd 0
ed_fx166 dd 0
ed_lrows166 dd 0
ed_lend166 dd 0
ed_namey166 dd 0
ed_buttony166 dd 0
ed_axisdraw166 dd 0
ed_lx166 dd 0
ed_listrow166 dd 0
ed_clickhandle166 dd 0
ed_clickrow166 dd 0
ed_wheel166 dd 0
ed_drive_text166 db 'C:',0
ed_drive_label166 db 'Drive:',0
ed_prev166 db 'Prev',0
ed_next166 db 'Next',0
bar_x166 dd 0
bar_y166 dd 0
bar_len166 dd 0
scroll_handle166 dd 0
scroll_owner166 dd 0
scroll_axis166 dd 0
scroll_length166 dd 0
scroll_y166 dd 0
scroll_max166 dd 0
scroll_start166 dd 0
scroll_vis166 dd 0
scroll_hit166 dd 0
scroll_grab166 dd 0
scroll_travel166 dd 0
scroll_dos166 db 0
scroll_drag166 db 0

ed_views161 times WM_MAX155 dd 0
ed_flags161 times WM_MAX155 dd 0
ed_tracklen164 dd 0
ed_grid161 times WM_MAX155 dd 0
ed_base161 times WM_MAX155 dd 0
ed_used_metrics368 times WM_MAX155 dd 0
ed_bars161 times WM_MAX155 db 0
ed_calc_bars161 db 0
ed_row161 dd 0
ed_sel_start161 dd 0
ed_sel_end161 dd 0
ed_saved_char161 db 0
ed_thumb161 dd 0
ed_axis162 dd 0
ed_pos162 dd 0
ed_range162 dd 0
ed_hit162 dd 0
ed_grab162 dd 0
ed_arrow_press162 db 0
ed_paint_owner161 dd 0
ed_fast_frames161 dd 0
ed_capture161 dd 0
ed_capture_kind161 db 0
ed_right161 dd 0
ed_old_right161 dd 0
ed_buttons161 dd 0
ed_mouse_x161 dd 0
ed_mouse_y161 dd 0
%endif
