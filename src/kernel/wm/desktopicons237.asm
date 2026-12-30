; Shared icon geometry and one pointer capture for every desktop shortcut.
; All coordinates are screen coordinates, excluding the taskbar.
DESK_W237 equ 104
DESK_H237 equ 66
DESK_N237 equ 5
; EBP index -> EAX x, EBX y, EDI descriptor (icon, two labels, action).
sm_desktop_cell155:
 mov eax,[desk_positions237+ebp*8]
 mov ebx,[desk_positions237+ebp*8+4]
 imul edi,ebp,16
 add edi,desk_items237
 ret

desktop_icons155:
 pushad
 xor ebp,ebp
.loop:
 call sm_desktop_cell155
 add eax,(DESK_W237-32)/2
 mov edx,[edi]
 mov ecx,2
 call sm_icon155
 call sm_desktop_cell155
 mov esi,[edi+4]
 add ebx,34
 call desk_center237
 call sm_desktop_cell155
 mov esi,[edi+8]
 add ebx,50
 call desk_center237
 inc ebp
 cmp ebp,DESK_N237
 jb .loop
 popad
 ret
; Center each proportional text line within the same hit rectangle.
desk_center237:
 pushad
 mov ecx,eax
 add ecx,DESK_W237
 push eax
 call ui_menu_width153
 mov edx,DESK_W237
 sub edx,eax
 jns .fit
 xor edx,edx
.fit: shr edx,1
 pop eax
 add eax,edx
 mov dx,WIN95_HIGHLIGHT
 call ui_menu_normal
 popad
 ret

; Called only on fresh down edge after taskbar, menus and windows hit tests.
desktop_shortcut155:
 pushad
 mov ebp,DESK_N237-1
.loop:
 call sm_desktop_cell155
 mov ecx,[gfx_cursor_x]
 sub ecx,eax
 cmp ecx,DESK_W237
 jae .next
 mov edx,[gfx_cursor_y]
 sub edx,ebx
 cmp edx,DESK_H237
 jae .next
 mov [desk_dx237],ecx
 mov [desk_dy237],edx
 mov [desk_x237],eax
 mov [desk_y237],ebx
 mov [desk_id237],ebp
 mov byte [desktop_icon_capture],1
 mov byte [desk_moved237],0
 call desk_dirty237
 popad
 stc
 ret
.next: dec ebp
 jns .loop
 popad
 clc
 ret

; Dirty range accumulates until idle publishes. Only the icon's 32 rows
; need updating; the caption stays at its committed position during drag.
desk_dirty237:
 pushad
 mov eax,[desk_y237]
 mov ebx,eax
 add ebx,32
 cmp byte [comp_dirty],0
 je .new
 cmp byte [comp_dirty],10
 jne .full
 cmp eax,[desk_dirty_y0237]
 jae .bottom
 mov [desk_dirty_y0237],eax
.bottom:
 cmp ebx,[desk_dirty_y1237]
 jbe .done
 mov [desk_dirty_y1237],ebx
 jmp .done
.new:
 mov [desk_dirty_y0237],eax
 mov [desk_dirty_y1237],ebx
 mov byte [comp_dirty],10
 jmp .done
.full: mov byte [comp_dirty],1
.done: popad
 ret

desk_publish237:
 pushad
 mov eax,[desk_dirty_y0237]
 mov [comp_move_y0],eax
 mov eax,[desk_dirty_y1237]
 mov [comp_move_y1],eax
 call wm_cursor_update
 mov byte [comp_only_cursor],2
 call comp_publish
 popad
 ret

; Held capture consumes all pointer input, including final release delta.
; Escape suppresses further events until physical button release.
desk_capture_event237:
 pushad
 cmp byte [desk_cancel237],0
 je .active
 test dword [edi+12],1
 jnz .used
 mov byte [desk_cancel237],0
 mov dword [wm_button],0
 jmp .used
.active:
 cmp byte [desktop_icon_capture],1
 jne .pass
 mov eax,[gfx_cursor_x]
 sub eax,[desk_dx237]
 jns .x0
 xor eax,eax
.x0: mov ecx,[comp_width259]
 sub ecx,DESK_W237
 cmp eax,ecx
 jbe .x1
 mov eax,ecx
.x1: mov ebx,[gfx_cursor_y]
 sub ebx,[desk_dy237]
 jns .y0
 xor ebx,ebx
.y0: mov ecx,[comp_work_h352]
 sub ecx,DESK_H237
 cmp ebx,ecx
 jbe .y1
 mov ebx,ecx
.y1:
 cmp eax,[desk_x237]
 jne .move
 cmp ebx,[desk_y237]
 je .release
.move:
 call desk_dirty237
 mov [desk_x237],eax
 mov [desk_y237],ebx
 mov byte [desk_moved237],1
 call wm_click_reset
 call desk_dirty237
.release:
 test dword [edi+12],1
 jnz .used
 call desk_dirty237
 mov byte [desktop_icon_capture],0
 mov dword [wm_button],0
 mov ebp,[desk_id237]
 cmp byte [desk_moved237],0
 je .click
 ; Commit once, then rebuild the clean desktop; hardware publication
 ; compares shadow spans, so only old/new icon/caption pixels change.
 mov eax,[desk_x237]
 mov [desk_positions237+ebp*8],eax
 mov eax,[desk_y237]
 mov [desk_positions237+ebp*8+4],eax
 mov byte [comp_dirty],1
 jmp .used
.click:
 lea eax,[ebp+0x101]
 call wm_double_click
 jnc .used
 call sm_desktop_cell155
 mov eax,[edi+12]
 call sm_action155
 mov byte [comp_dirty],1
.used: popad
 stc
 ret
.pass: popad
 clc
 ret

desk_key237:
 cmp byte [desktop_icon_capture],1
 jne .pass
 ; Ignore key-release events; Escape make cancels the transaction.
 cmp dword [edi+8],27
 jne .pass
 test dword [edi+12],1
 jnz .pass
 call desk_dirty237
 mov byte [desktop_icon_capture],0
 mov byte [desk_cancel237],1
 call wm_click_reset
 stc
 ret
.pass: clc
 ret

; EDX scanline, ESI clean row. CF=ghost composited into COMP_CURSOR_ROW.
; Source magenta is transparent. RGB565 average is exact per channel
; (floor), without carry from red/green into adjacent channels.
desk_row237:
 cmp byte [desktop_icon_capture],1
 jne .pass
 pushad
 mov eax,edx
 sub eax,[desk_y237]
 cmp eax,32
 jae .none
 mov ebp,eax
 mov edi,COMP_CURSOR_ROW
 mov ecx,[comp_dwords259]
 cld
 rep movsd
 mov eax,[desk_id237]
 shl eax,4
 mov edx,[desk_items237+eax]
 mov ebx,1
 cmp byte [COMP_ICONS_READY157],1
 jne .bmp
 shl edx,11
 add edx,COMP_ICON32_157
 shl ebp,6
 jmp .source
.bmp:
 mov ebx,2
 shl edx,9
 add edx,sm_icons155
 shr ebp,1
 shl ebp,5
.source:
 lea esi,[edx+ebp]
 mov eax,[desk_x237]
 add eax,(DESK_W237-32)/2
 lea edi,[COMP_CURSOR_ROW+eax*2]
 xor ecx,ecx
.pixel:
 mov eax,ecx
 cmp ebx,1
 je .read
 shr eax,1
.read: movzx eax,word [esi+eax*2]
 cmp eax,0xf81f
 je .next
 ; On a click, blue selection tint. While moving, a ghost of the ICO.
 cmp byte [desk_moved237],0
 jne .blend
 mov eax,WIN95_ACTIVE_TITLE
.blend:
 movzx edx,word [edi+ecx*2]
 mov ebp,eax
 and eax,edx
 xor ebp,edx
 and ebp,0xf7de
 shr ebp,1
 add eax,ebp
 mov [edi+ecx*2],ax
.next: inc ecx
 cmp ecx,32
 jb .pixel
 popad
 mov esi,COMP_CURSOR_ROW
 stc
 ret
.none: popad
.pass: clc
 ret

; Window 1 remains an internal boot test fixture only, never on live GUI.
desktop_remove_fixture237:
 pushad
 mov eax,1
 call wm_destroy
 popad
 ret

align 4
desk_positions237 dd 12,14,116,14,12,102,116,102,16,320
desk_items237:
 dd SM_ICON_SHUTDOWN,sm_my155,sm_computer155,2
 dd SM_ICON_DOCUMENTS,sm_my155,sm_docs155,2
 dd SM_ICON_NETWORK,sm_network155,sm_neighborhood155,3
 dd SM_ICON_RECYCLE,sm_recycle155,sm_bin155,9
 dd SM_ICON_CONSOLE,desk_dos237,desk_prompt237,1
desk_dos237 db 'MS-DOS',0
desk_prompt237 db 'Prompt',0
desk_id237 dd 0
desk_x237 dd 0
desk_y237 dd 0
desk_dx237 dd 0
desk_dy237 dd 0
desk_dirty_y0237 dd 0
desk_dirty_y1237 dd 0
desk_cancel237 db 0
desk_moved237 db 0
