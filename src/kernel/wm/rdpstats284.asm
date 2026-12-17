; Local RDP statistics window. Coordinates are relative to the title bar.
; A row contains fps*10, socket bytes (lo,hi), bytes/s, savings*10, limit.
%macro stats_box284 5
 mov eax,[stats_x284]
 add eax,%1
 mov ebx,[stats_y284]
 add ebx,%2
 mov ecx,%3
 mov esi,%4
 mov dx,%5
 call gfx_fillrect
%endmacro
%macro stats_text284 4
 mov eax,[stats_x284]
 add eax,%1
 mov ebx,[stats_y284]
 add ebx,%2
 mov ecx,[stats_x284]
 add ecx,616
 mov esi,%3
 mov dx,%4
 call ui_menu_normal
%endmacro
%macro stats_column284 3
 stats_box284 %1,58,%2,24,WIN95_FACE
 call wm_bevel
 add eax,7
 add ebx,4
 mov ecx,[stats_x284]
 add ecx,%1+%2-3
 mov esi,%3
 xor edx,edx
 call ui_menu_normal
%endmacro
%macro stats_button284 5
 stats_box284 %1,%2,%3,24,WIN95_FACE
 cmp dword [rdp_armed279],%4
 jne %%up
 call wm_sunken
 inc eax
 inc ebx
 jmp %%caption
%%up:
 call wm_bevel
%%caption:
 add eax,8
 add ebx,4
 mov ecx,[stats_x284]
 add ecx,%1+%3-2
 mov esi,%5
 xor edx,edx
 call ui_menu_normal
%endmacro

stats_paint284:
 pushad
 stats_box284 0,0,626,442,WIN95_FACE
 call wm_bevel
 stats_box284 4,4,618,24,WIN95_ACTIVE_TITLE
 add eax,7
 add ebx,4
 mov ecx,[stats_x284]
 add ecx,590
 mov esi,stats_title284
 mov dx,0xffff
 call ui_title_text
 stats_button284 598,4,24,6,rdp_close279
 mov eax,[rdp_active279]
 mov edi,stats_count284
 call sm_two_digits155
 mov eax,[rdp_capacity279]
 mov edi,stats_total284
 call sm_two_digits155
 stats_text284 12,34,stats_info284,0
 stats_text284 424,34,stats_auto284,WIN95_ACTIVE_TITLE
 stats_box284 8,56,610,348,0xffff
 call wm_sunken
 stats_column284 10,103,stats_user284
 stats_column284 113,66,stats_fps284
 stats_column284 179,168,stats_bytes284
 stats_column284 347,100,stats_rate284
 stats_column284 447,94,stats_saved284
 stats_column284 541,75,stats_limit284
 xor ebp,ebp
.next:
 imul ebx,ebp,20
 add ebx,[stats_y284]
 add ebx,82
 mov eax,[stats_x284]
 add eax,10
 mov ecx,606
 mov esi,20
 mov dx,0xffff
 test ebp,1
 jz .bg
 mov dx,0xf7be
.bg:
 bt [rdp_mask279],ebp
 jnc .fill
 mov dx,0xe7be
.fill:
 call gfx_fillrect
 add eax,10
 add ebx,6
 mov ecx,8
 mov esi,8
 mov dx,WIN95_FACE
 bt [rdp_mask279],ebp
 jnc .dot
 mov dx,0x0420
.dot:
 call gfx_fillrect
 mov eax,ebp
 inc eax
 mov edi,stats_id284
 call sm_two_digits155
 mov eax,[stats_x284]
 add eax,36
 sub ebx,4
 mov ecx,[stats_x284]
 add ecx,110
 mov esi,stats_name284
 mov dx,WIN95_SHADOW
 cmp ebp,[rdp_capacity279]
 jae .unused
 bt [rdp_mask279],ebp
 jnc .offline
 mov dx,WIN95_ACTIVE_TITLE
 call ui_menu_normal
 imul edi,ebp,24
 add edi,stats_rows284
 mov eax,[edi]
 mov ecx,171
 call stats_decimal284
 mov eax,[edi+4]
 mov edx,[edi+8]
 mov ecx,339
 call stats_integer284
 mov eax,[edi+12]
 xor edx,edx
 mov ecx,439
 call stats_integer284
 mov eax,[edi+16]
 mov ecx,533
 call stats_decimal284
 mov eax,[edi+20]
 xor edx,edx
 mov ecx,608
 call stats_integer284
 jmp .advance
.unused:
 call ui_menu_normal
 mov esi,stats_disabled284
 jmp .state
.offline:
 call ui_menu_normal
 mov esi,stats_offline284
.state:
 mov eax,[stats_x284]
 add eax,188
 mov ecx,[stats_x284]
 add ecx,441
 call ui_menu_normal
.advance:
 inc ebp
 cmp ebp,16
 jb .next
 stats_text284 12,414,stats_note284,0
 stats_button284 519,409,97,1,rdp_back279
 popad
 ret

; Right-aligned, German separators. No 32-bit byte counter rollover.
stats_decimal284:
 pushad
 mov edi,stats_buffer_end284
 xor edx,edx
 mov ebp,10
 div ebp
 add dl,'0'
 dec edi
 mov [edi],dl
 dec edi
 mov byte [edi],','
 xor edx,edx
 jmp stats_digits284
stats_integer284:
 pushad
 mov edi,stats_buffer_end284
stats_digits284:
 mov esi,3
 mov ebp,10
.digit:
 push eax
 mov eax,edx
 xor edx,edx
 div ebp
 xchg eax,[esp]
 div ebp
 add dl,'0'
 dec edi
 mov [edi],dl
 pop edx
 test edx,edx
 jnz .more
 test eax,eax
 jz .print
.more:
 dec esi
 jnz .digit
 dec edi
 mov byte [edi],'.'
 mov esi,3
 jmp .digit
.print:
 mov esi,edi
 call ui_menu_width153
 add ecx,[stats_x284]
 neg eax
 add eax,ecx
 xor edx,edx
 call ui_menu_normal
 popad
 ret

; Called from rdp_mouse279 with registers saved. EAX buttons, EDX previous,
; ECX/EBX cursor. Keep captures inside this window until release.
stats_mouse284:
 sub ecx,[stats_x284]
 sub ebx,[stats_y284]
 cmp dword [rdp_armed279],7
 je .moving
 xor ebp,ebp
 cmp ecx,626
 jae .outside
 cmp ebx,442
 jae .outside
 cmp ebx,4
 jb .press
 cmp ebx,28
 jae .back
 mov ebp,7
 cmp ecx,598
 jb .press
 cmp ecx,622
 jae .press
 mov ebp,6
 jmp .press
.back:
 sub ecx,519
 cmp ecx,97
 jae .press
 sub ebx,409
 cmp ebx,24
 jae .press
 mov ebp,1
 jmp .press
.outside:
 test edx,edx
 jnz .press
 test eax,eax
 jnz rdp_mouse279.close
 jmp rdp_mouse279.used
.press:
 test edx,edx
 jnz .held
 cmp eax,1
 jne rdp_mouse279.used
 mov [rdp_armed279],ebp
 cmp ebp,7
 jne rdp_mouse279.dirty
 mov [stats_grabx284],ecx
 mov [stats_graby284],ebx
 jmp rdp_mouse279.used
.held:
 cmp ebp,[rdp_armed279]
 jne rdp_mouse279.cancel
 test eax,eax
 jnz rdp_mouse279.used
 cmp ebp,6
 je rdp_mouse279.close
 cmp ebp,1
 jne rdp_mouse279.used
 mov eax,1
 jmp rdp_mouse279.page
.moving:
 test eax,1
 jz rdp_mouse279.cancel
 add ecx,[stats_x284]
 sub ecx,[stats_grabx284]
 jns .right
 xor ecx,ecx
.right:
 cmp ecx,174
 jle .vertical
 mov ecx,174
.vertical:
 add ebx,[stats_y284]
 sub ebx,[stats_graby284]
 jns .bottom
 xor ebx,ebx
.bottom:
 cmp ebx,124
 jle .place
 mov ebx,124
.place:
 mov [stats_x284],ecx
 mov [stats_y284],ebx
 jmp rdp_mouse279.dirty

align 4
stats_x284 dd 87
stats_y284 dd 60
stats_grabx284 dd 0
stats_graby284 dd 0
stats_buffer284 times 32 db 0
stats_buffer_end284 db 0
stats_label284 db 'Statistik',0
stats_title284 db 'RDP-Statistik',0
stats_info284 db 'Aktive Sitzungen: '
stats_count284 db '00   |   Konten: '
stats_total284 db '00',0
stats_auto284 db 'Aktualisierung jede Sekunde',0
stats_user284 db 'Benutzer',0
stats_fps284 db 'FPS',0
stats_bytes284 db 'Gesendet (Byte)',0
stats_rate284 db 'Byte/s',0
stats_saved284 db 'Kompr. %',0
stats_limit284 db 'Limit FPS',0
stats_note284 db 'Kompr. = Ersparnis bei der Bitmap-'
 db 'Kompression',0
stats_name284 db 'RDP '
stats_id284 db '00',0
stats_offline284 db 'Offline',0
stats_disabled284 db 'Deaktiviert',0
