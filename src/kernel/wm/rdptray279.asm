; Local console only. No account secrets or client memory cross this boundary.
; EDX=278 idle, 279..284 local commands (remote_control279 in remote278.inc).
%ifdef RDP278
rdp_call279:
 pushad
 mov eax,44
 call ul_shell_call54
 test eax,eax
 jz .absent
 cmp eax,-1
 je .absent
 mov esi,eax
 mov edi,rdp_view279
 mov ecx,7
 cld
 repe cmpsd
 jne .copy
 mov ecx,16*6
 repe cmpsd
 je .refresh
 cmp dword [rdp_page279],7
 jne .silent
.copy:
 mov byte [rdp_changed279],1
.silent:
 mov esi,eax
 mov edi,rdp_view279
 mov ecx,7+16*6
 rep movsd
.refresh:
 cmp byte [rdp_changed279],0
 je .done
 cmp dword [BI+BI_TARGET],BOOT_TARGET_DESKTOP
 jne .done
 cmp byte [gfx_active],1
 jne .done
 cmp dword [wm_drag],0
 jne .done
 cmp dword [wm_resize_id],0
 jne .done
 mov byte [rdp_changed279],0
 cmp dword [rdp_page279],0
 jne .full
 mov edx,2
 call task_mark239
 jmp .done
.full:
 mov byte [comp_dirty],1
.done:
 popad
 ret
.absent:
 mov dword [rdp_page279],0
 mov dword [rdp_armed279],0
 mov dword [rdp_state279],0
 mov dword [rdp_capacity279],0
 mov byte [rdp_changed279],1
 jmp .done

%endif

%macro rdp_rect279 5
 mov eax,%1
 mov ebx,%2
 mov ecx,%3
 mov esi,%4
 mov dx,%5
 call gfx_fillrect
%endmacro
%macro rdp_text279 4
 mov eax,%1
 mov ebx,%2
 mov ecx,783
 mov esi,%3
 mov dx,%4
 call ui_menu_normal
%endmacro

 ; Tray controls share a fixed pixel layout anchored at the bottom right.
; Keep the actual desktop pitch for all drawing and dirty rectangles.
%macro rdp_target392 1
 push eax
 push dword [gfx_base]
 push dword [gfx_width]
 push dword [gfx_height]
 mov eax,[desktop_dy392]
 imul eax,[gfx_pitch]
 add eax,[gfx_base]
 add eax,[desktop_dx392]
 add eax,[desktop_dx392]
 mov [gfx_base],eax
 mov dword [gfx_width],800
 mov dword [gfx_height],600
 call %1
 pop dword [gfx_height]
 pop dword [gfx_width]
 pop dword [gfx_base]
 pop eax
 ret
%endmacro

; Reserve a full button independently of font metrics or account state.
RDP_X280 equ 694
RDP_W280 equ 50
rdp_icon279:
 rdp_target392 rdp_icon_body392
rdp_icon_body392:
 pushad
 rdp_rect279 RDP_X280,571,RDP_W280,24,WIN95_FACE
 cmp dword [rdp_page279],0
 jne .down
 call wm_bevel
 jmp .monitor
.down:
 call wm_sunken
.monitor:
 rdp_rect279 698,575,20,14,0
 rdp_rect279 699,576,18,12,0xffff
 mov edi,[rdp_state279]
 rdp_rect279 700,577,16,10,[rdp_colors279+edi*2]
 rdp_rect279 701,578,4,1,0xffff
%ifndef RDP278
 ; A white dash distinguishes "not installed" from a stopped listener.
 rdp_rect279 703,581,10,2,0xffff
%endif
 rdp_rect279 706,589,4,2,0
 rdp_rect279 702,591,12,1,0
 mov eax,721
 mov ebx,579
 mov esi,rdp_label279
 mov edx,WIN95_ACTIVE_TITLE
 call gfx_textout
 inc eax
 call gfx_textout
 cmp dword [rdp_paused279],0
 je .done
 rdp_rect279 711,580,2,5,0
 rdp_rect279 714,580,2,5,0
.done:
 popad
 ret

; Shared button descriptors: page, action, x, y, width, caption.
; Action 1 back, 2 sessions, 3 settings, 4/5 confirmations, 6 close, 7 statistics.
; Action 279..284 goes to the supervisor. All buttons are 24 px high.
align 4
rdp_buttons279:
 dd 0,6,765,338,24,rdp_close279
%ifdef RDP278
 dd 1,279,532,424,252,rdp_start279
 dd 1,4,532,450,252,rdp_stop279
 dd 1,5,532,476,252,rdp_restart279
 dd 1,2,532,505,137,rdp_sessions279
 dd 1,7,672,505,112,stats_label284
 dd 1,3,532,531,252,rdp_settings279
 dd 2,1,532,531,252,rdp_back279
 dd 3,284,532,425,252,rdp_toggle279
 dd 3,282,691,460,25,rdp_minus279
 dd 3,283,759,460,25,rdp_plus279
 dd 3,1,532,531,252,rdp_back279
 dd 4,280,532,523,123,rdp_stop279
 dd 4,1,661,523,123,rdp_cancel279
 dd 5,281,532,523,123,rdp_restart279
 dd 5,1,661,523,123,rdp_cancel279
%else
 dd 1,6,685,523,99,rdp_ok280
%endif
rdp_buttons_end279:

; EBP descriptor -> CF disabled. Recheck on release.
rdp_disabled279:
 mov eax,[ebp+4]
 cmp eax,279
 je .start
 cmp eax,4
 je .running
 cmp eax,5
 je .running
 cmp eax,282
 je .minus
 cmp eax,283
 je .plus
.ok:
 clc
 ret
.start:
 cmp dword [rdp_state279],0
 je .ok
.bad:
 stc
 ret
.running:
 cmp dword [rdp_state279],0
 je .bad
 jmp .ok
.minus:
 cmp dword [rdp_limit279],1
 jbe .bad
 jmp .ok
.plus:
 mov eax,[rdp_limit279]
 cmp eax,[rdp_capacity279]
 jae .bad
 jmp .ok

rdp_paint279:
 rdp_target392 rdp_paint_body392
rdp_paint_body392:
%ifdef RDP278
 cmp dword [rdp_page279],7
 je stats_paint284
%endif
 cmp dword [rdp_page279],0
 je .return
 pushad
 rdp_rect279 522,334,272,229,WIN95_FACE
 call wm_bevel
 rdp_rect279 526,338,263,24,WIN95_ACTIVE_TITLE
 mov eax,533
 mov ebx,342
 mov ecx,760
 mov edi,[rdp_page279]
 mov esi,[rdp_titles279+edi*4]
 mov dx,0xffff
 call ui_title_text
 mov edi,[rdp_state279]
 rdp_rect279 534,373,14,14,0
 rdp_rect279 535,374,12,12,[rdp_colors279+edi*2]
%ifndef RDP278
 rdp_text279 555,372,rdp_missing280,0
 rdp_text279 534,402,rdp_hint280,0
 rdp_rect279 532,426,252,29,0xffff
 call wm_sunken
 rdp_text279 541,432,rdp_flag280,WIN95_ACTIVE_TITLE
 rdp_text279 534,468,rdp_iso280,0
 rdp_text279 534,489,rdp_boot280,0
%else
 mov esi,[rdp_status279+edi*4]
 cmp dword [rdp_paused279],0
 je .status
 cmp edi,2
 je .blocked
 cmp edi,4
 jne .status
 mov esi,rdp_busy279
 jmp .status
.blocked:
 mov esi,rdp_blocked279
.status:
 rdp_text279 555,372,esi,0
 rdp_text279 709,372,rdp_port279,0
 mov eax,[rdp_active279]
 mov edi,rdp_num279
 call sm_two_digits155
 mov eax,[rdp_pending279]
 mov edi,rdp_waitnum279
 call sm_two_digits155
 mov eax,[rdp_limit279]
 mov edi,rdp_maxnum279
 call sm_two_digits155
 rdp_text279 534,394,rdp_counts279,0
 rdp_rect279 532,415,252,1,WIN95_SHADOW
 rdp_rect279 532,416,252,1,0xffff
 cmp dword [rdp_page279],1
 je .buttons
 cmp dword [rdp_page279],2
 je .sessions
 cmp dword [rdp_page279],3
 je .settings
 rdp_text279 534,433,rdp_warn279,0
 rdp_text279 534,457,rdp_loss279,0
 rdp_text279 534,488,rdp_sure279,0
 jmp .buttons
.settings:
 rdp_text279 533,464,rdp_max279,0
 rdp_text279 729,464,rdp_maxnum279,0
 rdp_text279 533,491,rdp_note279,0
 rdp_text279 533,508,rdp_note2_279,0
 jmp .buttons
.sessions:
 xor ebp,ebp
.next_account:
 mov eax,ebp
 inc eax
 mov edi,rdp_id279
 call sm_two_digits155
 mov eax,ebp
 and eax,3
 imul eax,64
 add eax,532
 mov ebx,ebp
 shr ebx,2
 imul ebx,25
 add ebx,423
 mov ecx,60
 mov esi,23
 mov dx,WIN95_LIGHT
 bt [rdp_mask279],ebp
 jnc .cell
 mov dx,0x02b8
.cell:
 call gfx_fillrect
 call wm_sunken
 mov dx,WIN95_SHADOW
 cmp ebp,[rdp_capacity279]
 jae .unused
 xor edx,edx
 bt [rdp_mask279],ebp
 jnc .unused
 mov dx,0xffff
.unused:
 add eax,8
 add ebx,3
 mov esi,rdp_account279
 mov ecx,784
 call ui_menu_normal
 inc ebp
 cmp ebp,16
 jb .next_account
%endif
.buttons:
 mov ebp,rdp_buttons279
.button:
 mov eax,[ebp]
 test eax,eax
 jz .show
 cmp eax,[rdp_page279]
 jne .next
.show:
 call rdp_disabled279
 mov edi,WIN95_SHADOW
 jc .face
 xor edi,edi
 cmp ebp,[rdp_hover279]
 jne .face
 mov edi,0xffff
.face:
 mov eax,[ebp+8]
 mov ebx,[ebp+12]
 mov ecx,[ebp+16]
 mov esi,24
 mov dx,WIN95_FACE
 cmp edi,0xffff
 jne .fill
 mov dx,WIN95_ACTIVE_TITLE
.fill:
 call gfx_fillrect
 cmp ebp,[rdp_armed279]
 jne .up
 call wm_sunken
 inc eax
 inc ebx
 jmp .caption
.up:
 call wm_bevel
.caption:
 add ecx,eax
 sub ecx,2
 add eax,8
 add ebx,4
 mov edx,edi
 mov esi,[ebp+20]
 cmp dword [ebp+4],284
 jne .text
 cmp dword [rdp_paused279],0
 je .text
 mov esi,rdp_allow279
.text:
 call ui_menu_normal
.next:
 add ebp,24
 cmp ebp,rdp_buttons_end279
 jb .button
 popad
.return:
 ret

; Pointer capture belongs to the local flyout until release. A press that
; leaves a button is cancelled, including when dragged back onto the button.
rdp_mouse279:
 pushad
 mov eax,[edi+12]
 and eax,3
 mov edx,[rdp_prev279]
 mov [rdp_prev279],eax
 mov ecx,[gfx_cursor_x]
 sub ecx,[desktop_dx392]
 mov ebx,[gfx_cursor_y]
 sub ebx,[desktop_dy392]
 cmp dword [rdp_page279],0
 jne .open
 test eax,eax
 jz .pass
 test edx,edx
 jnz .pass
 cmp dword [wm_button],0
 jne .pass
%ifdef RDP278
 cmp dword [rdp_capacity279],0
 je .pass
%endif
 cmp dword [mdi_capture_id240],0
 jne .pass
 cmp dword [exp_capture_handle168],0
 jne .pass
 sub ecx,RDP_X280
 cmp ecx,RDP_W280
 jae .pass
 sub ebx,571
 cmp ebx,24
 jae .pass
 call wm_click_reset
 call wm_menu_close
 call sm_close155
 mov dword [wm_system_menu],0
 mov byte [console_menu],0
 mov eax,1
 jmp .page
.open:
%ifdef RDP278
 cmp dword [rdp_page279],7
 je stats_mouse284
%endif
 mov ebp,rdp_buttons279
.scan:
 mov esi,[ebp]
 test esi,esi
 jz .bounds
 cmp esi,[rdp_page279]
 jne .next
.bounds:
 mov esi,ecx
 sub esi,[ebp+8]
 cmp esi,[ebp+16]
 jae .next
 mov esi,ebx
 sub esi,[ebp+12]
 cmp esi,24
 jae .next
 push eax
 call rdp_disabled279
 pop eax
 jnc .hit
 jmp .miss
.next:
 add ebp,24
 cmp ebp,rdp_buttons_end279
 jb .scan
.miss:
 xor ebp,ebp
.hit:
 cmp [rdp_hover279],ebp
 je .same
 mov [rdp_hover279],ebp
 mov byte [comp_dirty],1
.same:
 test edx,edx
 jz .fresh
 cmp [rdp_armed279],ebp
 jne .cancel
 test ebp,ebp
 jz .used
 test eax,eax
 jnz .used
 mov eax,[ebp+4]
 cmp eax,6
 je .close
%ifdef RDP278
 cmp eax,279
 jb .page
 mov edx,eax
 call rdp_call279
 mov eax,1
 cmp edx,282
 jb .page
 mov eax,3
 jmp .page
%else
 jmp .close
%endif
.cancel:
 cmp dword [rdp_armed279],0
 je .used
 mov dword [rdp_armed279],0
 jmp .dirty
.fresh:
 test eax,eax
 jz .used
 sub ecx,522
 cmp ecx,272
 jae .close
 sub ebx,334
 cmp ebx,229
 jae .close
 cmp eax,1
 jne .used
 mov [rdp_armed279],ebp
 jmp .dirty
.close:
 xor eax,eax
.page:
 mov [rdp_page279],eax
 mov dword [rdp_hover279],0
 mov dword [rdp_armed279],0
.dirty:
 mov byte [comp_dirty],1
.used:
 popad
 stc
 ret
.pass:
 popad
 clc
 ret

rdp_key279:
 cmp dword [rdp_page279],0
 je .pass
 test dword [edi+12],1
 jnz .used
 cmp dword [edi+4],1
 jne .used
 mov dword [rdp_page279],0
 mov dword [rdp_armed279],0
 mov dword [rdp_hover279],0
 mov byte [comp_dirty],1
.used:
 stc
 ret
.pass:
 clc
 ret

align 4
rdp_view279:
%ifdef RDP278
rdp_state279 dd 1
%else
rdp_state279 dd 0
%endif
rdp_mask279 dd 0
rdp_active279 dd 0
rdp_pending279 dd 0
rdp_limit279 dd 0
rdp_capacity279 dd 0
rdp_paused279 dd 0
%ifdef RDP278
stats_rows284 times 16*6 dd 0
%endif
rdp_page279 dd 0
rdp_prev279 dd 0
rdp_armed279 dd 0
rdp_hover279 dd 0
rdp_titles279 dd 0,rdp_title279,rdp_sessions279,rdp_settings279,rdp_stop279,rdp_restart279
rdp_status279 dd rdp_off279,rdp_init279,rdp_ready279,rdp_retry279,rdp_online279
rdp_colors279 dw 0xf800,0xffe0,0x0640,0xffe0,0x025f
rdp_changed279 db 1
rdp_label279 db 'RDP',0
%ifndef RDP278
rdp_missing280 db 'RDP im Build deaktiviert',0
rdp_hint280 db 'Option f',0xfc,'r build.py',0
rdp_flag280 db '--rdp 16',0
rdp_iso280 db 'Danach das ISO neu erstellen',0
rdp_boot280 db 'und davon starten.',0
rdp_ok280 db 'OK',0
%endif
rdp_title279 db 'Remote Desktop',0
rdp_port279 db 'TCP 3389',0
rdp_off279 db 'Gestoppt',0
rdp_init279 db 'Initialisierung',0
rdp_ready279 db 'Bereit',0
rdp_blocked279 db 'Zugang gesperrt',0
rdp_busy279 db 'Verbunden / gesperrt',0
rdp_retry279 db 'Warte auf Netz / Port',0
rdp_online279 db 'Verbunden',0
rdp_counts279 db 'Aktiv '
rdp_num279 db '00   Anmeldung '
rdp_waitnum279 db '00   Limit '
rdp_maxnum279 db '00',0
rdp_close279 db 'X',0
rdp_start279 db 'Server starten',0
rdp_stop279 db 'Server stoppen',0
rdp_restart279 db 'Neu starten',0
rdp_sessions279 db 'Aktive Sitzungen',0
rdp_settings279 db 'Einstellungen',0
rdp_cancel279 db 'Abbrechen',0
rdp_back279 db '< Zur',0xfc,'ck',0
rdp_toggle279 db 'Neue Verbindungen sperren',0
rdp_allow279 db 'Neue Verbindungen zulassen',0
rdp_max279 db 'Verbindungslimit',0
rdp_plus279 db '+',0
rdp_minus279 db '-',0
rdp_note279 db 'Gilt sofort bis zum Systemneustart.',0
rdp_note2_279 db 'Offene Sitzungen bleiben erhalten.',0
rdp_warn279 db 'Alle RDP-Sitzungen werden beendet.',0
rdp_loss279 db 'Ungespeicherte Daten gehen verloren.',0
rdp_sure279 db 'Fortfahren?',0
rdp_account279 db 'RDP '
rdp_id279 db '00',0

; Check the published RGB565 status pixel once per second, after boot.
; Skip cursor overlap and capture. A missing pixel requests a taskbar
; repaint using the normal compositor, never a direct write to the LFB.
rdp_check280:
 pushad
 cmp byte [gfx_active],1
 jne .done
 cmp byte [comp_first],1
 jne .done
 cmp dword [BI+BI_TARGET],BOOT_TARGET_DESKTOP
 jne .done
 cmp dword [wm_drag],0
 jne .done
 cmp dword [wm_resize_id],0
 jne .done
 cmp byte [comp_dirty],0
 jne .done
 mov eax,[timer_ticks]
 sub eax,[rdp_checked280]
 cmp eax,100
 jb .done
 mov eax,[timer_ticks]
 mov [rdp_checked280],eax
 mov edi,[comp_hw_base]
 cmp edi,[BI+BI_FB]
 jne .done
 ; The shadow may contain a pointer, unlike the desktop backbuffer.
 mov eax,[desktop_dx392]
 add eax,707
 sub eax,[gfx_cursor_draw_x]
 cmp eax,32
 jae .check
 mov eax,[desktop_dy392]
 add eax,584
 sub eax,[gfx_cursor_draw_y]
 cmp eax,32
 jb .done
.check:
 mov eax,[rdp_state279]
 mov dx,[rdp_colors279+eax*2]
 mov ebp,[desktop_dx392]
 add ebp,707
 mov ecx,[desktop_dy392]
 add ecx,584
 mov ebx,ecx
 imul ebx,[comp_pitch259]
 cmp dx,[COMP_DESK+ebx+ebp*2]
 jne .repair
 imul ecx,[comp_hw_pitch]
 add edi,ecx
 cmp dx,[edi+ebp*2]
 jne .repair
 cmp eax,[rdp_logged280]
 je .done
 mov [rdp_logged280],eax
 mov esi,rdp_visible280
 call debug_string
 jmp .done
.repair:
 cmp dword [rdp_logged280],-2
 je .redraw
 mov dword [rdp_logged280],-2
 mov esi,rdp_repair280
 call debug_string
.redraw:
 ; Force both ends of each button row to differ from the new frame
 ; even when the last shadow image is already up to date.
 mov edi,[desktop_dy392]
 add edi,571
 imul edi,[comp_pitch259]
 add edi,[desktop_dx392]
 add edi,[desktop_dx392]
 add edi,COMP_SHADOW+RDP_X280*2
 mov ecx,24
.row:
 mov word [edi],0xf81f
 mov word [edi+(RDP_W280-1)*2],0xf81f
 add edi,[comp_pitch259]
 loop .row
 mov edx,2
 call task_mark239
.done:
 popad
 ret
align 4
rdp_checked280 dd 0
rdp_logged280 dd -1
rdp_visible280 db 'RDP280 TRAY PIXEL OK',10,0
rdp_repair280 db 'RDP280 TRAY REDRAW',10,0

%ifdef RDP278
%include "rdpstats284.asm"
%endif
