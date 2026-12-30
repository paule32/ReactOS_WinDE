; Native command interpreter with independent, caller-owned scrollback.
CON_INIT equ NATIVE_BASE+0x4c
CON_KEY equ NATIVE_BASE+0x50
CON_SCROLL equ NATIVE_BASE+0x54
CON_VIEW equ NATIVE_BASE+0x58
CON6_MAGIC equ NATIVE_BASE+0x68
CON_TICK equ NATIVE_BASE+0x6c
CON_SELECT equ NATIVE_BASE+0x70
CON_SELECTION equ NATIVE_BASE+0x74
CON_COPY equ NATIVE_BASE+0x78
CON_PASTE equ NATIVE_BASE+0x7c
CON_CANCEL equ NATIVE_BASE+0x80
CON_COLOR equ 0xc618
CON_HIGHLIGHT equ 0x0010
CON_MENU_W equ 100
CON_MENU_H equ 40
CON_ROW_H equ 10
CON_SCROLL_W equ 14
CON_CLIENT_TOP equ 43
CON_TEXT_TOP equ CON_CLIENT_TOP+2
CON_TRACK_TOP equ CON_CLIENT_TOP+14
CON_CARET_TOP equ CON_TEXT_TOP+7
; Open (or unminimize) reserved slot 3. No FAT32 dependency for the shell.
console_open:
%ifdef SHELL54
 cmp byte [wdm_ready153],1
 jne .legacy160
 cmp byte [comp_ready],1
 jne .legacy160
 push eax
 mov eax,1
 call sm_action155
 pop eax
 ret
.legacy160:
%endif
 pushad
 cmp byte [comp_ready],1
 jne .done
 cmp dword [CON6_MAGIC],0x364e4f43
 jne .done
 mov eax,3
 call wm_get
 jnc .activate
 mov edi,wm_windows+2*WM_SIZE
 mov dword [edi+WM_X],96
 mov dword [edi+WM_Y],110
 mov dword [edi+WM_W],608
 mov dword [edi+WM_H],376
 mov dword [edi+WM_TITLE],console_title
 mov dword [edi+WM_LIVE],1
 btr dword [wm_maximized],eax
 mov dword [wm_next],3
 cmp byte [console_clip_ready],1
 je .clip_ready
 mov dword [COMP_CLIPBOARD],0
 mov byte [COMP_CLIPBOARD+4],0
 mov byte [console_clip_ready],1
.clip_ready:
 NC_ENTER
 push dword COMP_CON_STATE
 call [CON_INIT]
 NC_EXIT
.activate:
 call console_reset_blink
 mov eax,3
 call sh_activate
 call wm_geometry_dirty
 mov esi,console_open_msg
 call debug_string
.done: popad
 ret
; EDI input event. CF set if console owns keyboard focus, including keys
; with no printable character. No leakage into global Explorer/Font keys.
console_key:
 cmp dword [wm_focus],3
 jne .pass
 pushad
 test dword [edi+12],1
 jnz .used
 cmp byte [console_menu],0
 je .key
 mov byte [console_menu],0
 mov byte [comp_dirty],1
 cmp dword [edi+8],27
 je .used
.key:
 mov eax,[edi+8]
 test eax,eax
 jnz .ascii
 mov eax,[edi+4]
 cmp eax,0x49
 je .page_up
 cmp eax,0x51
 je .page_down
 cmp eax,0x48
 je .up
 cmp eax,0x50
 je .down
 cmp eax,0x4b
 je .left
 cmp eax,0x4d
 je .right
 cmp eax,0x47
 je .home
 cmp eax,0x4f
 je .end
 cmp eax,0x53
 je .delete
 jmp .used
.page_up: mov eax,[console_rows]
 jmp .scroll
.page_down: mov eax,[console_rows]
 neg eax
.scroll:
 call console_scroll
 jmp .used
.up: mov eax,0x100
 jmp .ascii
.down: mov eax,0x101
 jmp .ascii
.left: mov eax,0x102
 jmp .ascii
.right: mov eax,0x103
 jmp .ascii
.home: mov eax,0x104
 jmp .ascii
.end: mov eax,0x105
 jmp .ascii
.delete: mov eax,0x106
.ascii:
 cmp eax,3
 jne .check_paste
 call console_copy
 test eax,eax
 jnz .used
 mov eax,3 ; no selection: interrupt PING
 jmp .key_command
.check_paste:
 cmp eax,22
 jne .key_command
 call console_paste
 jmp .used
.key_command:
 xor ebx,ebx
 cmp eax,13
 jne .submit
 call rtc_read
 jc .submit
 mov ebx,rtc_data
.submit:
 NC_ENTER
 push ebx
 push eax
 push dword COMP_CON_STATE
 call [CON_KEY]
 NC_EXIT
%ifdef SHELL54
 cmp eax,4
 jbe .legacy159
 mov edi,eax
 call ul_launch160
 test eax,eax
 jz .badlaunch160
 cmp eax,-2
 je .textlaunch160
 cmp eax,-1
 je .badlaunch160
 mov esi,eax
 mov eax,13
 call sm_action155
 ; Clear a pending catalog selection if window allocation failed.
 xor edi,edi
 call ul_launch160
 jmp .dirty
.textlaunch160:
 call launch_message160
 jmp .dirty
.badlaunch160:
 NC_ENTER
 push dword 0
 push dword 0x107
 push dword COMP_CON_STATE
 call [CON_KEY]
 NC_EXIT
 jmp .dirty
.legacy159:
%endif
 cmp eax,2
 jne .not_edit159
 mov eax,10
 call sm_action155
 jmp .dirty
.not_edit159:
 cmp eax,3
 jne .not_settings159
 mov eax,3
 call sm_action155
 jmp .dirty
.not_settings159:
 cmp eax,4
 jne .not_help159
 mov eax,5
 call sm_action155
 jmp .dirty
.not_help159:
 test eax,eax
 jz .dirty
 mov eax,3
 call wm_destroy
 mov byte [comp_dirty],1
 jmp .used
.dirty:
 call console_reset_blink
 call console_invalidate
.used: popad
 stc
 ret
.pass: clc
 ret
 ; During title capture keep all desktop surfaces stable, including a
 ; stationary console underneath the moving window. Apply deferred model
 ; changes after release. Otherwise use a text-only client invalidation.
console_invalidate:
 push eax
 cmp dword [wm_drag],0
 je .now
 cmp byte [comp_valid+2],1
 jne .now
 mov byte [console_drag_pending],1
 pop eax
 ret
.now:
%ifdef SHELL54
 cmp byte [launch_modal160],0
 jne .full
%endif
 cmp byte [comp_valid+2],1
 jne .full
 cmp dword [wm_focus],3
 jne .full
 cmp dword [comp_focus+8],3
 jne .full
 cmp byte [sh_menu],0
 jne .full
 cmp dword [wm_system_menu],0
 jne .full
 cmp dword [app_menu_owner],0
 jne .full
 cmp byte [console_menu],0
 jne .full
 cmp byte [comp_dirty],0
 jne .pending
 mov byte [comp_dirty],3
.pending:
 cmp byte [comp_dirty],3
 jne .full
 mov byte [console_client_pending152],1
 pop eax
 ret
.full:
 mov eax,3
 call wm_geometry_dirty
 pop eax
 ret

console_drag_finish:
 cmp byte [console_drag_pending],0
 je .done
 mov byte [console_drag_pending],0
 ; Force a normal surface render after the capture; no stale pixels.
 push eax
 mov eax,3
 call wm_geometry_dirty
 pop eax
.done: ret
; Blink at 100 Hz PIT: 50 ticks on, 50 ticks off. Idle, never an IRQ.
console_reset_blink:
 push eax
 mov byte [console_blink_on],1
 mov eax,[timer_ticks]
 add eax,50
 mov [console_blink_at],eax
 pop eax
 ret

console_tick:
 pushad
 cmp byte [comp_ready],1
 jne .done
 cmp dword [CON6_MAGIC],0x364e4f43
 jne .done
 mov eax,3
 call wm_get
 jc .done
 NC_ENTER
 push dword [timer_ticks]
 push dword COMP_CON_STATE
 call [CON_TICK]
 NC_EXIT
 test eax,eax
 jz .blink
 call console_reset_blink
 call console_invalidate
.blink:
 cmp dword [wm_focus],3
 jne .done
 mov eax,3
 call sh_visible
 jc .done
 mov eax,[timer_ticks]
 sub eax,[console_blink_at]
 js .done
 mov eax,[timer_ticks]
 add eax,50
 mov [console_blink_at],eax
 xor byte [console_blink_on],1
 mov eax,[console_meta+12]
 cmp eax,[console_rows]
 jae .done
 call console_invalidate
.done: popad
 ret

console_close_state:
 pushad
 mov byte [console_drag_pending],0
 mov byte [console_menu],0
 mov byte [console_select_capture],0
 mov byte [console_scroll_capture],0
 cmp byte [comp_ready],1
 jne .done
 cmp dword [CON6_MAGIC],0x364e4f43
 jne .done
 NC_ENTER
 push dword COMP_CON_STATE
 call [CON_CANCEL]
 NC_EXIT
.done: popad
 ret

console_scroll:
 pushad
 NC_ENTER
 push eax
 push dword COMP_CON_STATE
 call [CON_SCROLL]
 NC_EXIT
 call console_invalidate
 popad
 ret
; Render in window-local coordinates. 6x10 cells, 5x7 glyphs, 5x3 caret.
console_draw_cached:
 pushad
 mov byte [console_fast152],1
 jmp console_draw.layout

console_draw:
 pushad
 mov byte [console_fast152],0
 mov eax,4
 mov ebx,CON_CLIENT_TOP
 mov ecx,[gfx_width]
 sub ecx,8
 mov esi,[gfx_height]
 sub esi,CON_CLIENT_TOP+4
 xor edx,edx
 call gfx_fillrect
.layout:
 mov eax,[gfx_width]
 sub eax,28
 xor edx,edx
 mov ecx,6
 div ecx
 cmp eax,127
 jbe .cols
 mov eax,127
.cols: mov [console_cols],eax
 mov eax,[gfx_height]
 sub eax,CON_TEXT_TOP+5
 xor edx,edx
 mov ecx,CON_ROW_H
 div ecx
 cmp eax,64
 jbe .rows
 mov eax,64
.rows: mov [console_rows],eax
 NC_ENTER
 push dword console_meta
 push dword COMP_CON_VIEW
 push dword [console_rows]
 push dword [console_cols]
 push dword COMP_CON_STATE
 call [CON_VIEW]
 NC_EXIT
 xor ebp,ebp
.row:
 cmp ebp,[console_rows]
 jae .caret
 mov dword [console_range],0
 mov dword [console_range+4],0
 mov eax,ebp
 NC_ENTER
 push dword console_range
 push eax
 push dword COMP_CON_STATE
 call [CON_SELECTION]
 NC_EXIT
 test eax,eax
 jnz .selection_ready
 mov dword [console_range+4],0
.selection_ready:
 call console_cache_row152
 mov byte [console_dirty_rows152+ebp],0
 cmp byte [console_fast152],0
 je .row_draw
 cmp byte [console_row_changed152],0
 je .next_row
 ; Clear only this text row, including a previous caret/selection.
 mov eax,7
 imul ebx,ebp,CON_ROW_H
 add ebx,CON_TEXT_TOP
 mov ecx,[console_cols]
 imul ecx,6
 mov esi,CON_ROW_H
 xor edx,edx
 call gfx_fillrect
.row_draw:
 mov byte [console_dirty_rows152+ebp],1
 cmp dword [console_range+4],0
 je .text
 mov eax,[console_range]
 imul eax,6
 add eax,7
 imul ebx,ebp,CON_ROW_H
 add ebx,CON_TEXT_TOP
 mov ecx,[console_range+4]
 imul ecx,6
 mov esi,CON_ROW_H
 mov dx,CON_HIGHLIGHT
 call gfx_fillrect
.text:
 mov esi,ebp
 shl esi,7
 add esi,COMP_CON_VIEW
 mov eax,7
 imul ebx,ebp,CON_ROW_H
 add ebx,CON_TEXT_TOP
 mov dx,CON_COLOR
 call gfx_textout
.next_row:
 inc ebp
 jmp .row
.caret:
 cmp dword [wm_focus],3
 jne .scrollbar
 cmp byte [console_blink_on],1
 jne .scrollbar
 mov ebx,[console_meta+12]
 cmp ebx,[console_rows]
 jae .scrollbar
 imul ebx,CON_ROW_H
 add ebx,CON_CARET_TOP
 mov eax,[console_meta+8]
 imul eax,6
 add eax,7
 mov ecx,5
 mov esi,3
 mov dx,CON_COLOR
 call gfx_fillrect
.scrollbar:
 ; Track from CON_TRACK_TOP to height-18, arrows at its two ends.
 mov eax,[gfx_width]
 sub eax,18
 mov ebx,CON_CLIENT_TOP
 mov ecx,CON_SCROLL_W
 mov esi,[gfx_height]
 sub esi,CON_CLIENT_TOP+4
 mov dx,WIN95_LIGHT
 call gfx_fillrect
 mov esi,14
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 add eax,4
 add ebx,4
 mov esi,console_up_glyph
 xor edx,edx
 call gfx_textout
 sub eax,4
 mov ebx,[gfx_height]
 sub ebx,18
 mov ecx,14
 mov esi,14
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 add eax,4
 add ebx,4
 mov esi,console_down_glyph
 xor edx,edx
 call gfx_textout
 ; Thumb: proportional to visible rows, minimum 14 pixels.
 mov ecx,[gfx_height]
 sub ecx,CON_TRACK_TOP+18
 mov [console_track],ecx
 mov eax,[console_rows]
 mul ecx
 mov ecx,[console_rows]
 add ecx,[console_meta+4]
 div ecx
 cmp eax,14
 jae .thumb_height
 mov eax,14
.thumb_height:
 mov [console_thumb_h],eax
 mov ecx,[console_track]
 sub ecx,eax
 mov [console_travel],ecx
 xor eax,eax
 cmp dword [console_meta+4],0
 je .thumb_pos
 mov eax,[console_meta+4]
 sub eax,[console_meta]
 mul ecx
 div dword [console_meta+4]
.thumb_pos:
 add eax,CON_TRACK_TOP
 mov [console_thumb_y],eax
 mov ebx,eax
 mov eax,[gfx_width]
 sub eax,18
 mov ecx,14
 mov esi,[console_thumb_h]
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 popad
 ret
 ; Store the visible viewport as VGA-like 16-bit cells: character + attr.
 ; 07=normal, 17=selection, bit 7 marks the software caret for comparison.
 ; EBP row; CON_VIEW strings are NUL terminated (stale bytes after NUL ignored).
console_cache_row152:
 pushad
 mov eax,ebp
 shl eax,7
 lea esi,[COMP_CON_VIEW+eax]
 lea edi,[COMP_CON_CELLS+eax*2]
 xor ecx,ecx
 mov byte [console_row_changed152],0
.cell:
 mov al,[esi]
 test al,al
 jz .blank
 inc esi
 jmp .attr
.blank: mov al,32
.attr: mov ah,7
 cmp ecx,[console_range]
 jb .caret
 mov edx,[console_range]
 add edx,[console_range+4]
 cmp ecx,edx
 jae .caret
 mov ah,0x17
.caret:
 cmp byte [console_blink_on],1
 jne .compare
 cmp dword [wm_focus],3
 jne .compare
 cmp ebp,[console_meta+12]
 jne .compare
 cmp ecx,[console_meta+8]
 jne .compare
 or ah,0x80
.compare:
 cmp ax,[edi]
 je .next
 mov [edi],ax
 mov byte [console_row_changed152],1
.next:
 add edi,2
 inc ecx
 cmp ecx,[console_cols]
 jb .cell
 popad
 ret
; EDI window record. Click arrows, page track, or capture thumb.
console_mouse_press:
 pushad
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 mov ecx,[edi+WM_W]
 sub ecx,18
 cmp eax,ecx
 jb .text_area
 add ecx,14
 cmp eax,ecx
 jae .done
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,CON_CLIENT_TOP
 jb .done
 cmp ebx,CON_TRACK_TOP
 jb .up
 mov eax,[edi+WM_H]
 sub eax,18
 cmp ebx,eax
 jae .down
 cmp ebx,[console_thumb_y]
 jb .page_up
 mov eax,[console_thumb_y]
 add eax,[console_thumb_h]
 cmp ebx,eax
 jae .page_down
 sub ebx,[console_thumb_y]
 mov [console_grab],ebx
 mov byte [console_scroll_capture],1
 jmp .done
.up: mov eax,1
 jmp .scroll
.down: mov eax,-1
 jmp .scroll
.page_up: mov eax,[console_rows]
 jmp .scroll
.page_down: mov eax,[console_rows]
 neg eax
.scroll: call console_scroll
 jmp .done
.text_area:
 cmp eax,4
 jb .done
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,CON_CLIENT_TOP
 jb .done
 mov ecx,[edi+WM_H]
 sub ecx,4
 cmp ebx,ecx
 jae .done
 mov byte [console_select_capture],1
 mov esi,1
 call console_select_at
.done: popad
 ret
; EDI live window, ESI action=1 begin/2 extend. Clamp drag outside text.
console_select_at:
 pushad
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 sub eax,4 ; nearest boundary of 6-pixel cell (text origin 7)
 jns .x
 xor eax,eax
.x:
 xor edx,edx
 mov ecx,6
 div ecx
 mov ebx,eax
 mov eax,[gfx_cursor_y]
 sub eax,[edi+WM_Y]
 sub eax,CON_TEXT_TOP
 jns .y
 xor eax,eax
.y:
 xor edx,edx
 mov ecx,CON_ROW_H
 div ecx
 NC_ENTER
 push eax
 push ebx
 push esi
 push dword COMP_CON_STATE
 call [CON_SELECT]
 NC_EXIT
 call console_invalidate
 popad
 ret

console_mouse_motion:
 pushad
 cmp byte [console_select_capture],1
 jne .scroll_capture
 cmp dword [wm_focus],3
 jne .cancel
 mov eax,3
 call sh_visible
 jc .cancel
 mov esi,2
 call console_select_at
 jmp .used
.scroll_capture:
 cmp byte [console_scroll_capture],1
 jne .pass
 mov eax,3
 call sh_visible
 jc .cancel
 mov eax,[gfx_cursor_y]
 sub eax,[edi+WM_Y]
 sub eax,[console_grab]
 sub eax,CON_TRACK_TOP
 jns .positive
 xor eax,eax
.positive:
 cmp eax,[console_travel]
 jbe .clamped
 mov eax,[console_travel]
.clamped:
 mov ecx,[console_travel]
 test ecx,ecx
 jz .used
 sub ecx,eax
 mov eax,ecx
 mul dword [console_meta+4]
 div dword [console_travel]
 sub eax,[COMP_CON_STATE+8]
 jz .used
 call console_scroll
.used: popad
 stc
 ret
.cancel: mov byte [console_scroll_capture],0
 mov byte [console_select_capture],0
.pass: popad
 clc
 ret
; Clipboard storage belongs to the guest desktop, not the console session.
; EAX result (1 copied, 0 no selection). Do not clear selection on copy.
console_copy:
 NC_ENTER
 push dword COMP_CLIPBOARD
 push dword COMP_CON_VIEW
 push dword COMP_CON_STATE
 call [CON_COPY]
 NC_EXIT
 ret

console_paste:
 pushad
 NC_ENTER
 push dword COMP_CLIPBOARD
 push dword COMP_CON_STATE
 call [CON_PASTE]
 NC_EXIT
 test eax,eax
 jz .done
 call console_reset_blink
 call console_invalidate
.done: popad
 ret
; Right mouse edge, independent of the existing left-button capture.
; EDI is the common mouse event. CF when a right-click was consumed.
console_right_event:
 pushad
 mov eax,[edi+12]
 and eax,2
 mov ebx,[console_right]
 mov [console_right],eax
 test eax,eax
 jz .pass
 test ebx,ebx
 jnz .pass
 test dword [edi+12],1
 jnz .pass
 cmp dword [wm_button],0
 jne .pass
 cmp byte [console_menu],0
 je .check
 mov byte [console_menu],0
 mov byte [comp_dirty],1
.check:
 cmp byte [sh_menu],0
 jne .pass
 cmp dword [wm_system_menu],0
 jne .pass
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 cmp ebx,[comp_work_h352]
 jae .pass
 call wm_hit
 cmp eax,3
 jne .pass
 call sh_visible
 jc .pass
 mov ecx,[gfx_cursor_y]
 sub ecx,[edi+WM_Y]
 cmp ecx,CON_CLIENT_TOP
 jb .pass
 mov edx,[edi+WM_H]
 sub edx,4
 cmp ecx,edx
 jae .pass
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 cmp ecx,4
 jb .pass
 mov edx,[edi+WM_W]
 sub edx,18
 cmp ecx,edx
 jae .pass
 mov eax,3
 call wm_raise
 call wm_click_reset
 mov eax,[gfx_cursor_x]
 mov ecx,[comp_width259]
 sub ecx,CON_MENU_W
 cmp eax,ecx
 jbe .x
 mov eax,ecx
.x: mov [console_menu_x],eax
 mov eax,[gfx_cursor_y]
 mov ecx,[comp_work_h352]
 sub ecx,CON_MENU_H
 cmp eax,ecx
 jbe .y
 mov eax,ecx
.y: mov [console_menu_y],eax
 mov byte [console_menu],1
 mov byte [comp_dirty],1
 popad
 stc
 ret
.pass: popad
 clc
 ret
; EAX, EBX screen click, CF if a popup entry consumed the click.
console_context_click:
 pushad
 cmp byte [console_menu],1
 jne .pass
 mov byte [console_menu],0
 mov byte [comp_dirty],1
 cmp dword [wm_focus],3
 jne .pass
 sub eax,[console_menu_x]
 cmp eax,CON_MENU_W
 jae .pass
 sub ebx,[console_menu_y]
 cmp ebx,CON_MENU_H
 jae .pass
 cmp ebx,20
 jae .paste
 call console_copy
 jmp .used
.paste: call console_paste
.used:
 call wm_click_reset
 popad
 stc
 ret
.pass: popad
 clc
 ret
; Popup is rendered after window surfaces, before the taskbar.
console_context_draw:
 pushad
 cmp byte [console_menu],1
 jne .done
 cmp dword [wm_focus],3
 jne .close
 cmp byte [sh_menu],0
 jne .close
 cmp dword [wm_system_menu],0
 jne .close
 mov eax,[console_menu_x]
 mov ebx,[console_menu_y]
 mov ecx,CON_MENU_W
 mov esi,CON_MENU_H
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 add eax,8
 add ebx,2
 mov esi,console_copy_text
 xor edx,edx
 mov ecx,[console_menu_x]
 add ecx,CON_MENU_W-4
 call ui_menu_normal
 add ebx,20
 mov esi,console_paste_text
 call ui_menu_normal
 jmp .done
.close: mov byte [console_menu],0
.done: popad
 ret
console_scroll_capture db 0
console_fast152 db 0
console_client_pending152 db 0
console_row_changed152 db 0
console_dirty_rows152 times 16 dd 0
console_drag_pending db 0
console_select_capture db 0
console_menu db 0
console_clip_ready db 0
console_blink_on db 1
align 4
console_blink_at dd 0
console_right dd 0
console_menu_x dd 0
console_menu_y dd 0
console_range times 2 dd 0
console_copy_text db 'Copy',0
console_paste_text db 'Paste',0
console_cols dd 1
console_rows dd 1
console_meta times 4 dd 0
console_track dd 0
console_travel dd 0
console_thumb_h dd 0
console_thumb_y dd 0
console_grab dd 0
console_title db 'DOS Prompt',0
console_open_msg db 'CONSOLE OPEN',10,0
console_up_glyph db '^',0
console_down_glyph db 'v',0
