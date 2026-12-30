; Shared system modal, independent of application window handles.
; All mouse actions are captured on press, cancelled on leave, dispatched
; only on release inside the original control. Dragging uses the title only.
launch_message160:
 push eax
 mov eax,1
 call modal_open221
 pop eax
 ret
shutdown_open221:
 push eax
 mov eax,2
 call modal_open221
 pop eax
 ret
modal_open221:
 pushad
 mov [launch_modal160],al
 call wm_menu_close
 mov byte [sh_menu],0
 mov dword [wm_system_menu],0
 call btn_cancel167
 call dlg_button_cancel167
 mov byte [btn_state167],0
 mov byte [dlg_button_state154],0
 call frame_cancel221
 mov dword [frame_capture221],0
 mov byte [launch_pressed160],0
 mov byte [modal_drag221],0
 mov dword [modal_selected221],0
 mov dword [modal_x221],185
 mov dword [modal_y221],230
 cmp byte [launch_modal160],2
 jne .dirty
 mov dword [modal_x221],250
 mov dword [modal_y221],175
 mov dword [modal_selected221],4
.dirty:
 mov byte [comp_dirty],1
 popad
 ret
launch_message_close160:
 mov byte [launch_modal160],0
 mov byte [launch_pressed160],0
 mov byte [modal_drag221],0
 mov byte [comp_dirty],1
 ret
; EAX ordinal 1..5. Dispatch outside the input loop via idle handoff.
modal_action221:
 cmp byte [launch_modal160],2
 jne launch_message_close160
 cmp eax,5
 je launch_message_close160
 cmp eax,1
 jb .done
 cmp eax,4
 ja .done
 ; Target enum 1=text, 3=C64, 4=Amiga, 5=power off.
 cmp eax,1
 je .pending
 inc eax
.pending:
 mov [environment_pending221],eax
 call launch_message_close160
.done: ret
launch_message_key160:
 cmp byte [launch_modal160],0
 je .pass
 pushad
 test dword [edi+12],1
 jnz .used
 cmp dword [edi+8],27
 je .close
 cmp byte [launch_modal160],2
 jne .single
 mov eax,[modal_selected221]
 cmp dword [edi+8],9
 je .next
 cmp dword [edi+4],0x50
 je .next
 cmp dword [edi+4],0x48
 je .prev
 cmp dword [edi+8],13
 jne .used
 inc eax
 call modal_action221
 jmp .used
.next: inc eax
 cmp eax,5
 jb .select
 xor eax,eax
 jmp .select
.prev: dec eax
 jns .select
 mov eax,4
.select:
 mov [modal_selected221],eax
 mov byte [comp_dirty],1
 jmp .used
.single:
 cmp dword [edi+8],13
 jne .used
.close: call launch_message_close160
.used: popad
 stc
 ret
.pass: clc
 ret
; Return EAX=1..5 or 0; actual paint and hit bounds are identical.
modal_hit221:
 mov eax,[gfx_cursor_x]
 sub eax,[modal_x221]
 mov ebx,[gfx_cursor_y]
 sub ebx,[modal_y221]
 cmp byte [launch_modal160],2
 je .shutdown
 sub eax,182
 cmp eax,66
 jae .none
 sub ebx,98
 cmp ebx,20
 jae .none
 mov eax,1
 ret
.shutdown:
 sub eax,45
 cmp eax,210
 jae .none
 sub ebx,38
 cmp ebx,184
 jae .none
 cmp ebx,96
 jb .row
 ; Reserve one additional 24-pixel button height before Power Off.
 sub ebx,24
 cmp ebx,96
 jb .none
.row:
 mov eax,ebx
 xor edx,edx
 mov ecx,32
 div ecx
 cmp edx,24
 jae .none
 inc eax
 ret
.none: xor eax,eax
 ret
launch_message_mouse160:
 cmp byte [launch_modal160],0
 je .pass
 pushad
 mov ebp,[edi+12]
 and ebp,1
 mov edx,[wm_button]
 mov [wm_button],ebp
 cmp byte [modal_drag221],1
 jne .button
 test ebp,ebp
 jz .end_drag
 mov eax,[gfx_cursor_x]
 sub eax,[modal_dx221]
 jns .xlow
 xor eax,eax
.xlow:
 mov ecx,370
 cmp byte [launch_modal160],2
 jne .xhigh
 mov ecx,500
.xhigh: cmp eax,ecx
 jbe .setx
 mov eax,ecx
.setx: mov [modal_x221],eax
 mov eax,[gfx_cursor_y]
 sub eax,[modal_dy221]
 jns .ylow
 xor eax,eax
.ylow: mov ecx,[comp_work_h352]
 sub ecx,132
 cmp byte [launch_modal160],2
 jne .yhigh
 mov ecx,[comp_work_h352]
 sub ecx,228
.yhigh: cmp eax,ecx
 jbe .sety
 mov eax,ecx
.sety: mov [modal_y221],eax
 jmp .dirty
.end_drag:
 mov byte [modal_drag221],0
 jmp .dirty
.button:
 test ebp,ebp
 jz .release
 test edx,edx
 jnz .held
 ; Fresh left-down only: first test the title, then buttons.
 mov eax,[gfx_cursor_x]
 sub eax,[modal_x221]
 cmp eax,4
 jb .hit
 mov ecx,426
 cmp byte [launch_modal160],2
 jne .titlex
 mov ecx,296
.titlex: cmp eax,ecx
 jae .hit
 mov ebx,[gfx_cursor_y]
 sub ebx,[modal_y221]
 cmp ebx,4
 jb .hit
 cmp ebx,23
 jae .hit
 mov [modal_dx221],eax
 mov [modal_dy221],ebx
 mov byte [modal_drag221],1
 jmp .done
.hit:
 call modal_hit221
 test eax,eax
 jz .done
 mov [launch_pressed160],al
 dec eax
 mov [modal_selected221],eax
 jmp .dirty
.held:
 cmp byte [launch_pressed160],0
 je .done
 call modal_hit221
 cmp al,[launch_pressed160]
 je .done
 mov byte [launch_pressed160],0
 jmp .dirty
.release:
 cmp byte [launch_pressed160],0
 je .done
 call modal_hit221
 mov bl,[launch_pressed160]
 mov byte [launch_pressed160],0
 cmp al,bl
 jne .dirty
 call modal_action221
.dirty: mov byte [comp_dirty],1
.done: popad
 stc
 ret
.pass: clc
 ret

; EAX/EBX x/y, ECX width, ESI caption, EDX ordinal. All preserved.
modal_button221:
 pushad
 mov ebp,edx
 push esi
 mov esi,20
 cmp byte [launch_modal160],2
 jne .height
 mov esi,24
.height:
 mov dx,WIN95_FACE
 call gfx_fillrect
 mov edx,ebp
 cmp dl,[launch_pressed160]
 jne .raised
 call wm_sunken
 jmp .caption
.raised: call wm_bevel
.caption:
 pop esi
 push eax
 call ui_arial_width221
 mov edx,ecx
 sub edx,eax
 jns .center
 xor edx,edx
.center: shr edx,1
 pop eax
 lea ecx,[eax+ecx-2]
 add eax,edx
 add ebx,3
 cmp byte [launch_modal160],2
 jne .baseline
 add ebx,1
.baseline:
 mov edx,ebp
 cmp dl,[launch_pressed160]
 jne .ink
 inc eax
 inc ebx
.ink: xor edx,edx
 call ui_arial_normal221
 popad
 ret
launch_message_draw160:
 cmp byte [launch_modal160],0
 je .done
 pushad
 mov eax,[modal_x221]
 mov ebx,[modal_y221]
 mov ecx,430
 mov esi,132
 cmp byte [launch_modal160],2
 jne .frame
 mov ecx,300
 mov esi,228
.frame:
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 add eax,4
 add ebx,4
 sub ecx,8
 mov esi,19
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 add eax,5
 add ebx,2
 lea ecx,[eax+ecx-9]
 mov esi,launch_title160
 cmp byte [launch_modal160],4
 jne .check_shutdown
 mov esi,shutdown_title228
.check_shutdown:
 cmp byte [launch_modal160],2
 jne .title
 mov esi,shutdown_title221
.title: mov dx,0xffff
 call ui_arial_normal221
 cmp byte [launch_modal160],2
 je .options
 mov eax,[modal_x221]
 add eax,16
 mov ebx,[modal_y221]
 add ebx,31
 mov ecx,[modal_x221]
 add ecx,414
 xor edx,edx
 mov esi,launch_line1_160
 cmp byte [launch_modal160],3
 jne .normal
 mov esi,shutdown_busy221
.normal:
 cmp byte [launch_modal160],4
 jne .message
 mov esi,shutdown_error228
.message: call ui_arial_normal221
 cmp byte [launch_modal160],3
 je .ok
 cmp byte [launch_modal160],4
 jne .details
 add ebx,18
 mov esi,shutdown_detail228
 call ui_arial_normal221
 jmp .ok
.details:
 add ebx,18
 mov esi,launch_line2_160
 call ui_arial_normal221
 add ebx,18
 mov esi,launch_line3_160
 call ui_arial_normal221
.ok:
 mov eax,[modal_x221]
 add eax,182
 mov ebx,[modal_y221]
 add ebx,98
 mov ecx,66
 mov esi,launch_ok160
 mov edx,1
 call modal_button221
 jmp .painted
.options:
 xor ebp,ebp
.loop:
 mov eax,[modal_x221]
 add eax,45
 mov ebx,ebp
 shl ebx,5
 cmp ebp,3
 jb .button_y
 add ebx,24
.button_y:
 add ebx,[modal_y221]
 add ebx,38
 mov ecx,210
 mov esi,[shutdown_buttons221+ebp*4]
 lea edx,[ebp+1]
 call modal_button221
 ; Focus rectangle inside the chosen button, not its raised border.
 cmp ebp,[modal_selected221]
 jne .next
 add eax,3
 add ebx,3
 sub ecx,6
 mov esi,18
 mov dx,WIN95_SHADOW
 call gfx_rectangle
.next: inc ebp
 cmp ebp,5
 jb .loop
.painted: popad
.done: ret
align 4
modal_x221 dd 185
modal_y221 dd 230
modal_dx221 dd 0
modal_dy221 dd 0
modal_selected221 dd 0
environment_pending221 dd 0
launch_modal160 db 0
launch_pressed160 db 0
modal_drag221 db 0
launch_title160 db 'Cannot start application',0
launch_line1_160 db 'This DOS32 application cannot run under WIN32.',0
launch_line2_160 db 'It is intended for the text-mode dBASE environment.',0
launch_line3_160 db 'Please start it from the dBASE environment.',0
launch_ok160 db 'OK',0
shutdown_title221 db 'Shut Down - Select Environment',0
shutdown_buttons221 dd shutdown_text221,shutdown_c64221,shutdown_amiga221,shutdown_power228,shutdown_cancel221
shutdown_text221 db 'dBASE Environment',0
shutdown_c64221 db 'Commodore C=64',0
shutdown_amiga221 db 'Commodore AMIGA 500',0
shutdown_power228 db 'Power Off',0
shutdown_cancel221 db 'Cancel',0
shutdown_title228 db 'Power Off',0
shutdown_error228 db 'Cannot power off. Data could not be saved or system busy.',0
shutdown_detail228 db 'Close applications, check C: and ACPI, then try again.',0
shutdown_busy221 db 'Cannot switch. Close applications and check video support.',0
