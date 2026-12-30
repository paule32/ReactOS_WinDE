; Synchronous, system-modal Win32 ANSI MessageBox service. Called only by
; the serialized Ring-3 supervisor with the kernel CR3 and scheduler off.
; IRQs are briefly enabled while waiting; no desktop/app callbacks run here.
MB193_X equ 110
MB193_Y equ 183
MB193_W equ 580
MB193_H equ 200
MB193_BUTTON_Y equ MB193_Y+166
wm_messagebox193:
 mov eax,[esp+4]
 test eax,eax
 jz .bad
 cmp byte [comp_ready],1
 jne .bad
 cmp byte [gfx_active],1
 jne .bad
 cmp byte [mb_active193],0
 jne .bad
 cmp dword [BI+BI_TARGET],BOOT_TARGET_C64
 je .bad
 cmp dword [BI+BI_TARGET],BOOT_TARGET_AMIGA
 je .bad
 mov [mb_request193],eax
 pushfd
 pushad
 mov byte [mb_active193],1
 mov eax,[eax+4]
 mov ecx,eax
 and eax,15
 mov dword [mb_count193],1
 mov dword [mb_buttons193],mb_ok193
 mov dword [mb_result_ids193],mb_ids_ok193
 cmp eax,0
 je .setup
 mov dword [mb_count193],2
 cmp eax,1
 jne .yesno
 mov dword [mb_buttons193],mb_okcancel193
 mov dword [mb_result_ids193],mb_ids_okcancel193
 jmp .setup
.yesno:
 mov dword [mb_buttons193],mb_yesno193
 mov dword [mb_result_ids193],mb_ids_yesno193
 cmp eax,4
 je .setup
 cmp eax,3
 jne .unsupported
 mov dword [mb_count193],3
 mov dword [mb_buttons193],mb_yesnocancel193
 mov dword [mb_result_ids193],mb_ids_yesnocancel193
.setup:
 shr ecx,8
 and ecx,3
 cmp ecx,[mb_count193]
 jb .default
 xor ecx,ecx
.default:
 mov [mb_selected193],ecx
 mov dword [mb_pressed193],-1
 mov eax,[wm_button]
 mov [mb_left193],eax
 call wm_menu_close
 mov byte [app_menu_cache161],0
 mov byte [app_menu_uncached161],0
 mov byte [sm_cache_valid157],0
 ; Save the current composited desktop under the modal dialog.
 push dword [gfx_base]
 push dword [gfx_pitch]
 push dword [gfx_width]
 push dword [gfx_height]
 cld
 imul esi,[comp_pitch259],MB193_Y
 add esi,COMP_DESK+MB193_X*2
 mov edi,COMP_MOVE_BG
 mov edx,MB193_H
.save:
 mov ecx,MB193_W
 rep movsw
 add esi,[comp_pitch259]
 sub esi,MB193_W*2
 dec edx
 jnz .save
 call mb_draw193
.loop:
 ; Poll the existing USB HID driver directly on the current stack, NOT
 ; NC_ENTER (the supervisor already owns the native stack).
 cmp byte [usb30_enabled],1
 jne .queue
 push dword mb_event193
 push dword [timer_ticks]
 call [NATIVE_BASE+0x64]
 add esp,8
 cmp eax,1
 jne .queue
 ; Modal dialogs use the very same queue and break/repeat filtering.
 pushfd
 cli
 pushad
 mov eax,[mb_event193]
 mov ebx,[mb_event193+4]
 mov ecx,[mb_event193+8]
 mov edx,[mb_event193+12]
 call input_push
 popad
 popfd
.queue:
 mov edi,mb_event193
 call input_pop
 jnc .event
 sti
 hlt
 cli
 jmp .loop
.event:
 mov edi,mb_event193
 cmp dword [edi],2
 je .mouse
 cmp dword [edi],1
 jne .loop
 test dword [edi+12],1
 jnz .loop
 mov eax,[edi+8]
 cmp eax,13
 je .accept
 cmp eax,27
 je .escape
 cmp eax,9
 je .next
 cmp eax,'y'
 je .yes
 cmp eax,'Y'
 je .yes
 cmp eax,'n'
 je .no
 cmp eax,'N'
 je .no
 cmp dword [edi+4],0x4b
 je .prev
 cmp dword [edi+4],0x4d
 je .next
 jmp .loop
.prev:
 mov eax,[mb_selected193]
 test eax,eax
 jnz .prev_dec
 mov eax,[mb_count193]
.prev_dec: dec eax
 jmp .change
.next:
 mov eax,[mb_selected193]
 inc eax
 cmp eax,[mb_count193]
 jb .change
 xor eax,eax
.change:
 mov [mb_selected193],eax
 call mb_draw193
 jmp .loop
.yes:
 mov eax,6
 jmp .find_id
.no:
 mov eax,7
 jmp .find_id
.escape:
 mov eax,2
 mov esi,[mb_result_ids193]
 cmp dword [mb_count193],1
 je .accept
 cmp dword [esi+4],7
 jne .find_id
 cmp dword [mb_count193],2
 jne .find_id
 mov eax,7
.find_id:
 mov esi,[mb_result_ids193]
 xor ecx,ecx
.find:
 cmp ecx,[mb_count193]
 jae .loop
 cmp eax,[esi+ecx*4]
 je .finish
 inc ecx
 jmp .find
.mouse:
 call comp_target
 call gfx_mouse_event
 mov eax,[edi+12]
 and eax,1
 xchg eax,[mb_left193]
 mov [mb_old_left193],eax
 call mb_hit193
 ; EAX = button ordinal, -1 if outside. Cancel an armed gesture on leave.
 cmp dword [mb_left193],0
 je .release
 cmp dword [mb_old_left193],0
 jne .held
 cmp eax,-1
 je .cursor
 mov [mb_pressed193],eax
 mov [mb_selected193],eax
 call mb_draw193
 jmp .loop
.held:
 cmp eax,[mb_pressed193]
 je .cursor
 cmp dword [mb_pressed193],-1
 je .cursor
 mov dword [mb_pressed193],-1
 call mb_draw193
 jmp .loop
.release:
 cmp dword [mb_old_left193],0
 je .cursor
 cmp eax,-1
 je .cancel_press
 cmp eax,[mb_pressed193]
 je .accept
.cancel_press:
 mov dword [mb_pressed193],-1
 call mb_draw193
 jmp .loop
.cursor:
 call comp_present_cursor
 jmp .loop
.accept:
 mov eax,[mb_selected193]
 mov esi,[mb_result_ids193]
 mov eax,[esi+eax*4]
.finish:
 mov [mb_answer193],eax
 ; Restore the original pixels, then request the regular full composition.
 mov esi,COMP_MOVE_BG
 imul edi,[comp_pitch259],MB193_Y
 add edi,COMP_DESK+MB193_X*2
 mov edx,MB193_H
.restore:
 mov ecx,MB193_W
 rep movsw
 add edi,[comp_pitch259]
 sub edi,MB193_W*2
 dec edx
 jnz .restore
 call comp_present
 pop dword [gfx_height]
 pop dword [gfx_width]
 pop dword [gfx_pitch]
 pop dword [gfx_base]
 mov eax,[mb_left193]
 mov [wm_button],eax
 mov byte [comp_dirty],1
 mov eax,[mb_answer193]
 jmp .return
.unsupported:
 xor eax,eax
.return:
 mov byte [mb_active193],0
 mov [esp+28],eax
 popad
 popfd
 ret
.bad: xor eax,eax
 ret

; Center a row of 66-pixel buttons spaced by 10 pixels.
mb_button_x193:
 mov eax,[mb_count193]
 imul eax,76
 sub eax,10
 shr eax,1
 neg eax
 add eax,400
 ret
mb_hit193:
 call mb_button_x193
 mov ebx,[gfx_cursor_y]
 sub ebx,MB193_BUTTON_Y
 cmp ebx,20
 jae .bad
 xor ecx,ecx
.next:
 cmp ecx,[mb_count193]
 jae .bad
 mov ebx,[gfx_cursor_x]
 sub ebx,eax
 cmp ebx,66
 jb .found
 add eax,76
 inc ecx
 jmp .next
.found: mov eax,ecx
 ret
.bad: mov eax,-1
 ret

mb_draw193:
 pushad
 call comp_target
 mov eax,MB193_X
 mov ebx,MB193_Y
 mov ecx,MB193_W
 mov esi,MB193_H
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 add eax,4
 add ebx,4
 sub ecx,8
 mov esi,20
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 add eax,6
 add ebx,3
 mov esi,[mb_request193]
 add esi,264
 mov ecx,MB193_X+MB193_W-8
 mov dx,WIN95_HIGHLIGHT
 call ui_menu_normal
 ; Optional classic icon glyph, then wrap the ANSI message at 68 bytes
 ; (or earlier on explicit CR/LF). UI renderer clips to the right margin.
 mov esi,[mb_request193]
 mov eax,[esi+4]
 and eax,0xf0
 jz .text
 mov esi,mb_info193
 cmp eax,0x20
 jne .not_question
 mov esi,mb_question193
 jmp .icon
.not_question:
 cmp eax,0x40
 je .icon
 mov esi,mb_warning193
.icon:
 mov eax,MB193_X+16
 mov ebx,MB193_Y+38
 mov ecx,30
 push esi
 mov esi,30
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 call wm_bevel
 pop esi
 add eax,11
 add ebx,7
 mov ecx,MB193_X+46
 mov dx,WIN95_HIGHLIGHT
 call ui_menu_normal
.text:
 mov ebp,[mb_request193]
 add ebp,8
 mov ebx,MB193_Y+34
.line:
 cmp ebx,MB193_BUTTON_Y-20
 jae .buttons
 cmp byte [ebp],0
 je .buttons
 mov esi,ebp
 xor ecx,ecx
.scan:
 cmp ecx,68
 jae .draw_line
 mov al,[ebp+ecx]
 test al,al
 jz .draw_line
 cmp al,13
 je .draw_line
 cmp al,10
 je .draw_line
 inc ecx
 jmp .scan
.draw_line:
 mov al,[ebp+ecx]
 push eax
 push ecx
 mov byte [ebp+ecx],0
 mov eax,MB193_X+58
 mov ecx,MB193_X+MB193_W-12
 xor edx,edx
 call ui_menu_normal
 pop ecx
 pop eax
 mov [ebp+ecx],al
 add ebp,ecx
 test al,al
 jz .buttons
 cmp al,13
 jne .newline
 inc ebp
 cmp byte [ebp],10
 jne .line_advance
 inc ebp
 jmp .line_advance
.newline:
 cmp al,10
 jne .line_advance
 inc ebp
.line_advance:
 add ebx,19
 jmp .line
.buttons:
 call mb_button_x193
 xor ebp,ebp
.button:
 cmp ebp,[mb_count193]
 jae .publish
 mov ebx,MB193_BUTTON_Y
 mov esi,[mb_buttons193]
 mov esi,[esi+ebp*4]
 mov byte [btn_force167],0
 cmp ebp,[mb_pressed193]
 jne .draw_button
 mov byte [btn_force167],1
.draw_button:
 call ed_button158
 mov byte [btn_force167],0
 cmp ebp,[mb_selected193]
 jne .next_button
 ; One-pixel black default/focus outline around the button.
 dec eax
 dec ebx
 mov ecx,68
 mov esi,22
 xor edx,edx
 call gfx_rectangle
 inc eax
.next_button:
 add eax,76
 inc ebp
 jmp .button
.publish:
 call comp_present
 popad
 ret

mb_active193 db 0
align 4
mb_request193 dd 0
mb_count193 dd 0
mb_buttons193 dd 0
mb_result_ids193 dd 0
mb_selected193 dd 0
mb_pressed193 dd -1
mb_left193 dd 0
mb_old_left193 dd 0
mb_answer193 dd 0
mb_event193 times 4 dd 0
mb_ids_ok193 dd 1
mb_ids_okcancel193 dd 1,2
mb_ids_yesno193 dd 6,7
mb_ids_yesnocancel193 dd 6,7,2
mb_ok193 dd launch_ok160
mb_okcancel193 dd launch_ok160,ed_cancel158
mb_yesno193 dd ed_yes158,ed_no158
mb_yesnocancel193 dd ed_yes158,ed_no158,ed_cancel158
mb_info193 db 'i',0
mb_question193 db '?',0
mb_warning193 db '!',0
