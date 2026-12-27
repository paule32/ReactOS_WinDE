; Stage 28 private kernel shell. All calls in boot/idle context.
; Hidden windows retain their original slot; destroyed windows stay destroyed.
SH_BAR equ 566
SH_MENU equ 454
; EAX handle -> CF if hidden or invalid, EDI record otherwise.
sh_visible:
 call wm_get
 jc .bad
 bt dword [sh_hidden],eax
 jc .bad
 clc
 ret
.bad: stc
 ret
; Activate/restore a live window.
sh_activate:
 pushad
 call wm_get
 jc .bad
 btr dword [sh_hidden],eax
%if STAGE >= 30
 call wm_raise
%else
 mov [wm_focus],eax
%endif
 popad
 clc
 ret
.bad: popad
 stc
 ret
; Minimize focused window and select another visible window if available.
sh_minimize:
 pushad
 mov eax,[wm_focus]
%ifdef SHELL54
 cmp eax,[save_child362]
 je .bad
%endif
 call sh_visible
 jc .bad
 bts dword [sh_hidden],eax
%if STAGE >= 30
 call wm_pick_focus
%else
 xor eax,3
 call sh_visible
 jnc .focus
 xor eax,eax
.focus: mov [wm_focus],eax
%endif
 popad
 clc
 ret
.bad: popad
 stc
 ret
 ; Draw shell below windows: Windows 95 classic desktop (#008080).
sh_background:
 pushad
 xor eax,eax
 xor ebx,ebx
 mov ecx,[gfx_width]
 mov esi,[gfx_height]
 mov dx,WIN95_DESKTOP
 call gfx_fillrect
%ifdef SHELL54
 ; Pure raster call: no guest/syscall entry and no native stack switch.
 cmp dword [ul_boot_module50],0x35424c55
 jne .icons
 cmp dword [ul_boot_module50+4],5
 jne .icons
 mov eax,[gfx_pitch]
 shr eax,1
 push eax
 push dword [gfx_height]
 push dword [gfx_width]
 push dword [gfx_base]
 call [ul_boot_module50+68]
 add esp,16
.icons:
%endif
%if STAGE >= 30
 call desktop_icons155
%ifndef SHELL54
 call desktop_icon_draw
%endif
%else
 mov eax,16
 mov ebx,16
 mov ecx,80
 mov esi,9
 mov ebp,COMP_BRAND
 mov edi,sh_brand
 call comp_label
%endif
 popad
 ret
; Draw shell above windows. Every existing shell element has its own surface.
sh_paint:
%if STAGE >= 30
 jmp sh_paint155
%endif
 pushad
 mov eax,COMP_BAR
 mov ecx,800
 mov esi,34
 mov dx,WIN95_FACE
 call comp_element_begin
 xor eax,eax
 xor ebx,ebx
 mov esi,1
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 xor eax,eax
 mov ebx,SH_BAR
 call comp_element_end
 mov eax,4
 mov ebx,571
 mov ecx,80
 mov esi,24
 mov ebp,COMP_START
 mov edi,sh_start
 movzx edx,byte [sh_menu]
 call sh_surface_button
 mov ebp,1
.task:
 mov eax,ebp
 call wm_get
 jc .next
 mov eax,ebp
 dec eax
 imul eax,150
 add eax,92
 mov ebx,571
 mov ecx,144
 mov esi,24
 mov edi,[edi+WM_TITLE]
 xor edx,edx
 cmp ebp,[wm_focus]
 sete dl
 push ebp
 mov ebp,COMP_TASK1
 cmp dword [esp],1
 je .task_slot
 mov ebp,COMP_TASK2
%if STAGE >= 30
 cmp dword [esp],3
 jne .task_slot
 mov ebp,COMP_TASK3
%endif
.task_slot:
 call sh_surface_button
 pop ebp
.next:
 inc ebp
%if STAGE >= 30
 cmp ebp,4
%else
 cmp ebp,3
%endif
 jb .task
 mov eax,690
 mov ebx,579
 mov ecx,100
 mov esi,9
 mov ebp,COMP_STATUS
 mov edi,sh_status
 mov dx,WIN95_FACE
 call comp_label
 cmp byte [sh_menu],0
 je .done
 mov eax,COMP_MENU
 mov ecx,190
 mov esi,112
 mov dx,WIN95_FACE
 call comp_element_begin
 xor eax,eax
 xor ebx,ebx
 call wm_bevel
 mov eax,4
 mov ebx,SH_MENU
 call comp_element_end
 call sh_menu_brand
 mov eax,32
 mov ebx,SH_MENU+2
 mov ecx,160
 mov esi,36
 mov ebp,COMP_MENU_BUTTON1
 mov edi,sh_menu1
 xor edx,edx
 cmp byte [sh_hover],1
 sete dl
 call sh_surface_button
 mov ebx,SH_MENU+38
 mov ebp,COMP_MENU_BUTTON2
 mov edi,sh_menu2
 xor edx,edx
 cmp byte [sh_hover],2
 sete dl
 call sh_surface_button
 mov ebx,SH_MENU+74
 mov esi,34
 mov ebp,COMP_MENU_BUTTON3
 mov edi,sh_menu3
 xor edx,edx
 cmp byte [sh_hover],3
 sete dl
 call sh_surface_button
.done: popad
 ret
 ; Render horizontal 5x7 text in its own surface, rotate 90 degrees left
; into a navy strip, then publish strip inside the menu's outer bevel.
sh_menu_brand:
 pushad
 mov eax,COMP_MENU_TEXT
 mov ecx,90
 mov esi,7
 mov dx,WIN95_ACTIVE_TITLE
 call comp_element_begin
 xor eax,eax
 xor ebx,ebx
 mov esi,sh_vertical
 mov dx,0xffe0
 call gfx_textout
 ; Restore parent without copying horizontal source to desktop.
 mov eax,[comp_saved_target]
 mov [gfx_base],eax
 mov eax,[comp_saved_target+4]
 mov [gfx_pitch],eax
 mov eax,[comp_saved_target+8]
 mov [gfx_width],eax
 mov eax,[comp_saved_target+12]
 mov [gfx_height],eax
 mov eax,COMP_MENU_STRIP
 mov ecx,24
 mov esi,108
 mov dx,WIN95_ACTIVE_TITLE
 call comp_element_begin
 mov esi,COMP_MENU_TEXT
 xor ebx,ebx
.row:
 mov edi,COMP_MENU_STRIP+98*48+16
 lea edi,[edi+ebx*2]
 mov ecx,90
.pixel:
 lodsw
 mov [edi],ax
 sub edi,48
 loop .pixel
 inc ebx
 cmp ebx,7
 jb .row
 mov eax,6
 mov ebx,SH_MENU+2
 call comp_element_end
 popad
 ret
; EAX/EBX dest, ECX/ESI dimensions, EBP slot, EDI caption, EDX pressed.
sh_surface_button:
%if STAGE >= 30
 cmp ebp,COMP_MENU_BUTTON1
 jb .button
 cmp ebp,COMP_MENU_BUTTON3
 ja .button
 jmp sh_menu_row153
.button:
%endif
 pushad
 push eax
 push ebx
 push edx
 mov eax,ebp
 mov dx,WIN95_FACE
 call comp_element_begin
 xor eax,eax
 xor ebx,ebx
 pop edx
 test edx,edx
 jz .raised
 call wm_sunken
 mov eax,9
 mov ebx,9
 jmp .caption
.raised:
 call wm_bevel
 mov eax,8
 mov ebx,8
.caption:
 mov esi,edi
 xor edx,edx
%if STAGE >= 30
 mov ebx,[gfx_height]
 sub ebx,16
 shr ebx,1
 mov ecx,[gfx_width]
 sub ecx,4
 cmp dword [gfx_height],24
 jne .menu_caption
 call ui_title_text
 jmp .caption_done
.menu_caption:
 call ui_menu_normal
.caption_done:
%else
 call gfx_textout
%endif
 pop ebx
 pop eax
 call comp_element_end
 popad
 ret
%if STAGE >= 30
; Start menu is a continuous list, not three raised pushbuttons.
sh_menu_row153:
 pushad
 push eax
 push ebx
 push edx
 mov eax,ebp
 mov dx,WIN95_FACE
 cmp dword [esp],0
 je .background
 mov dx,WIN95_ACTIVE_TITLE
.background:
 call comp_element_begin
 pop edx
 test edx,edx
 jz .black
 mov dx,WIN95_HIGHLIGHT
 jmp .caption
.black: xor edx,edx
.caption:
 mov eax,10
 mov ebx,[gfx_height]
 sub ebx,16
 shr ebx,1
 mov esi,edi
 mov ecx,[gfx_width]
 sub ecx,4
 call wm_menu_ink154
 pop ebx
 pop eax
 call comp_element_end
 popad
 ret
%endif
; Legacy helper retained for private callers.
sh_button_draw:
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 ret
; EAX=x EBX=y on fresh left click. CF set if shell consumed click.
sh_click:
%if STAGE >= 30
 jmp sh_click155
%endif
 pushad
 cmp ebx,SH_BAR
 jb .menu
 cmp eax,84
 jae .tasks
 xor byte [sh_menu],1
 mov byte [sh_hover],0
 jmp .used
.tasks:
 mov byte [sh_menu],0
 cmp eax,92
 jb .used
 cmp eax,236
 jb .one
 cmp eax,242
 jb .used
 cmp eax,386
%if STAGE >= 30
 jb .two
 cmp eax,392
 jb .used
 cmp eax,536
 jae .used
 mov eax,3
 jmp .activate
.two:
%else
 jae .used
%endif
 mov eax,2
 jmp .activate
.one: mov eax,1
.activate:
 cmp eax,[wm_focus]
 jne .restore
 call sh_minimize
 jmp .used
.restore: call sh_activate
 jmp .used
.menu:
 cmp byte [sh_menu],1
 jne .pass
 mov byte [sh_menu],0
 cmp eax,4
 jb .used
 cmp eax,192
 jae .used
 cmp ebx,SH_MENU+2
 jb .used
 cmp ebx,SH_BAR-2
 jae .used
 cmp eax,32
 jb .used
 cmp ebx,492
 jb .menu1
 cmp ebx,528
 jb .menu2
 call sh_minimize
 jmp .used
.menu1: mov eax,1
 jmp .open
.menu2: mov eax,2
.open: call sh_activate
.used: popad
 stc
 ret
.pass: popad
 clc
 ret
; Hover changes invalidate composition only when the item changes.
sh_update_hover:
%if STAGE >= 30
 jmp sh_hover155
%endif
 pushad
 xor edx,edx
 cmp byte [sh_menu],1
 jne .update
 mov eax,[gfx_cursor_x]
 cmp eax,32
 jb .update
 cmp eax,192
 jae .update
 mov eax,[gfx_cursor_y]
 cmp eax,SH_MENU+2
 jb .update
 cmp eax,SH_BAR-2
 jae .update
 mov dl,1
 cmp eax,492
 jb .update
 inc dl
 cmp eax,528
 jb .update
 inc dl
.update:
 cmp dl,[sh_hover]
 je .done
 mov [sh_hover],dl
 mov byte [comp_dirty],1
.done:
 popad
 ret
sh_hover db 0
sh_hidden times (WM_MAX155/32+1) dd 0
sh_menu db 0
sh_brand db 'REACTOS DE',0
sh_start db 'START',0
sh_status db 'STAGE 28',0
sh_menu1 db 'WINDOW 1',0
sh_menu2 db 'WINDOW 2',0
sh_menu3 db 'MINIMIZE',0

sh_vertical db "ReactOS DE 2026",0
