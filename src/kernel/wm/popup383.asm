; Shared desktop layer for USER32 popups. The supervisor owns all panel
; pointers. COMP_DESK stays clean and retains the current pixels beneath
; the menus, including windows above the popup owner.
POPUP_ENTRY383 equ 28
POPUP_X383 equ 0
POPUP_Y383 equ 4
POPUP_W383 equ 8
POPUP_H383 equ 12
POPUP_PIXELS383 equ 16

; EAX panel reply, EBP Registry window. Preserve the event registers.
popup_sync383:
 pushad
 cmp eax,1
 jb .closed
 cmp eax,-1
 je .closed
 mov esi,[eax+PN_LINES]
 test esi,esi
 jz .closed
 cmp dword [esi],0
 je .closed
 mov [popup_scene_ptr383],esi
 mov [popup_owner_slot383],ebp
 mov ebx,[eax+PN_LINES+4]
 mov ecx,[eax+PN_LINES+8]
 mov dword [eax+PN_LINES+4],0
 mov dword [eax+PN_LINES+8],0
 shr ebx,16
 shr ecx,16
 call popup_damage_rows383
 ; Retain the old extent separately from the mutable supervisor snapshot.
 mov edx,[esi]
 add esi,4
 mov ebx,[comp_work_h352]
 xor ecx,ecx
.extent:
 test edx,edx
 jz .save
 mov eax,[esi+POPUP_Y383]
 cmp ebx,eax
 jbe .extent_top
 mov ebx,eax
.extent_top:
 add eax,[esi+POPUP_H383]
 cmp ecx,eax
 jae .extent_next
 mov ecx,eax
.extent_next:
 add esi,POPUP_ENTRY383
 dec edx
 jmp .extent
.save:
 mov [popup_top383],ebx
 mov [popup_bottom383],ecx
 popad
 ret
.closed:
 call popup_clear383
 popad
 ret

; EBP owner being closed. The dirty band uses exclusive screen rows.
popup_clear383:
 cmp ebp,[popup_owner_slot383]
 jne .done
 push ebx
 push ecx
 mov ebx,[popup_top383]
 mov ecx,[popup_bottom383]
 call popup_damage_rows383
 mov dword [popup_scene_ptr383],0
 mov dword [popup_owner_slot383],0
 pop ecx
 pop ebx
.done: ret

popup_damage_rows383:
 cmp ebx,ecx
 jae .done
 cmp ebx,[popup_dirty_top383]
 jae .bottom
 mov [popup_dirty_top383],ebx
.bottom:
 cmp ecx,[popup_dirty_bottom383]
 jbe .scheduled
 mov [popup_dirty_bottom383],ecx
.scheduled: mov byte [comp_cursor_dirty],1
.done: ret

; ESI clean scanline (or the same scratch after an icon overlay), EDX Y.
; Return only ESI changed. Save the composed background by copying from
; the retained desktop to scratch before applying any popup spans.
popup_scanline383:
 cmp dword [popup_scene_ptr383],0
 je .return
 pushad
 mov ebp,[popup_scene_ptr383]
 mov ebx,[ebp]
 add ebp,4
 mov eax,esi
.panel:
 test ebx,ebx
 jz .done
 mov ecx,edx
 sub ecx,[ebp+POPUP_Y383]
 cmp ecx,[ebp+POPUP_H383]
 jae .next
 mov edi,[ebp+POPUP_X383]
 cmp edi,[comp_width259]
 jae .next
 imul ecx,[ebp+POPUP_W383]
 lea esi,[ecx*2]
 add esi,[ebp+POPUP_PIXELS383]
 cmp eax,COMP_CURSOR_ROW
 je .draw
 push esi
 mov esi,eax
 mov edi,COMP_CURSOR_ROW
 mov ecx,[comp_dwords259]
 rep movsd
 pop esi
 mov eax,COMP_CURSOR_ROW
.draw:
 mov edi,[ebp+POPUP_X383]
 mov ecx,[comp_width259]
 sub ecx,edi
 cmp ecx,[ebp+POPUP_W383]
 jbe .width_ready
 mov ecx,[ebp+POPUP_W383]
.width_ready:
 lea edi,[COMP_CURSOR_ROW+edi*2]
 rep movsw
.next:
 add ebp,POPUP_ENTRY383
 dec ebx
 jmp .panel
.done:
 mov [esp+4],eax ; saved ESI
 popad
.return: ret

; CF when the current screen pointer is above any visible menu.
popup_pointer_inside383:
 pushad
 mov esi,[popup_scene_ptr383]
 test esi,esi
 jz .outside
 mov ecx,[esi]
 add esi,4
 mov eax,[gfx_cursor_x]
 mov edx,[gfx_cursor_y]
.panel:
 test ecx,ecx
 jz .outside
 mov ebx,eax
 sub ebx,[esi+POPUP_X383]
 cmp ebx,[esi+POPUP_W383]
 jae .next
 mov ebx,edx
 sub ebx,[esi+POPUP_Y383]
 cmp ebx,[esi+POPUP_H383]
 jb .inside
.next:
 add esi,POPUP_ENTRY383
 dec ecx
 jmp .panel
.inside: popad
 stc
 ret
.outside: popad
 clc
 ret

; Close the menu in its process before forwarding a click to another window.
popup_cancel383:
 pushad
 mov ebp,[popup_owner_slot383]
 test ebp,ebp
 jz .done
 mov eax,5
 mov ecx,0x80008000
 xor edx,edx
 call panel_call159
 call panel_changed159
 call popup_clear383
.done: popad
 ret

; Mouse packets are captured by the menu stack, even over another window.
; A fresh click outside first closes it, then goes through normal hit tests.
popup_mouse383:
 pushad
 mov ebp,[popup_owner_slot383]
 test ebp,ebp
 jz .inactive
 mov ebx,[edi+12]
 mov eax,ebp
 call sh_visible
 jc .cancel
 mov eax,ebx
 and eax,2
 jz .not_right
 cmp dword [mdi_right_state241],0
 jne .consumed
 call popup_pointer_inside383
 jnc .cancel
 mov dword [mdi_right_state241],2
 jmp .consumed
.not_right:
 mov dword [mdi_right_state241],0
 test ebx,1
 jz .left_up
 cmp byte [popup_left383],0
 jne .move
 call popup_pointer_inside383
 jnc .cancel
 mov byte [popup_left383],1
 mov eax,2
 jmp .send
.left_up:
 cmp byte [popup_left383],0
 je .move
 mov byte [popup_left383],0
 mov eax,5
 jmp .send
.move: mov eax,4
.send:
 ; EDI is the owner's WM record. No window activation or MDI capture.
 mov ecx,[gfx_cursor_y]
 sub ecx,[edi+WM_Y]
 shl ecx,16
 mov edx,[gfx_cursor_x]
 sub edx,[edi+WM_X]
 mov cx,dx
 mov edx,[timer_ticks]
 call panel_call159
 call panel_changed159
.consumed: popad
 stc
 ret
.cancel: call popup_cancel383
.inactive:
 mov byte [popup_left383],0
 popad
 clc
 ret

popup_key383:
 push ebp
 mov ebp,[popup_owner_slot383]
 test ebp,ebp
 jz .pass
 cmp dword [edi+4],0x38
 jne .send
 test dword [edi+12],3
 jnz .send
 call popup_cancel383
 jmp .pass
.send:
 call panel_key159
 pop ebp
 stc
 ret
.pass: pop ebp
 clc
 ret

align 4
popup_scene_ptr383 dd 0
popup_owner_slot383 dd 0
popup_top383 dd 0
popup_bottom383 dd 0
popup_dirty_top383 dd -1
popup_dirty_bottom383 dd 0
popup_left383 db 0
