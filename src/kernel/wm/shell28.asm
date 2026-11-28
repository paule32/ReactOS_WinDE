; Stage 28 private kernel shell. All calls in boot/idle context.
; Hidden windows retain their original slot; destroyed windows stay destroyed.
SH_BAR equ 566
SH_MENU equ 490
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
 mov [wm_focus],eax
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
 call sh_visible
 jc .bad
 bts dword [sh_hidden],eax
 xor eax,3
 call sh_visible
 jnc .focus
 xor eax,eax
.focus: mov [wm_focus],eax
 popad
 clc
 ret
.bad: popad
 stc
 ret
; Draw shell below windows: background and desktop label.
sh_background:
 pushad
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov dx,0x0410
 call gfx_fillrect
 mov eax,16
 mov ebx,16
 mov esi,sh_brand
 mov dx,0xffff
 call gfx_textout
 popad
 ret
; Draw bar/menu above windows. Cursor is hidden by wm_paint.
sh_paint:
 pushad
 xor eax,eax
 mov ebx,SH_BAR
 mov ecx,800
 mov esi,34
 mov dx,0xc618
 call gfx_fillrect
 mov eax,4
 mov ebx,571
 mov ecx,80
 mov esi,24
 call sh_button_draw
 mov eax,12
 mov ebx,579
 mov esi,sh_start
 xor edx,edx
 call gfx_textout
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
 call sh_button_draw
 add eax,8
 add ebx,8
 mov esi,[edi+WM_TITLE]
 xor edx,edx
 call gfx_textout
.next: inc ebp
 cmp ebp,3
 jb .task
 mov eax,690
 mov ebx,579
 mov esi,sh_status
 xor edx,edx
 call gfx_textout
 cmp byte [sh_menu],0
 je .done
 mov eax,4
 mov ebx,SH_MENU
 mov ecx,190
 mov esi,76
 call sh_button_draw
 mov eax,12
 mov ebx,500
 mov esi,sh_menu1
 xor edx,edx
 call gfx_textout
 mov ebx,522
 mov esi,sh_menu2
 call gfx_textout
 mov ebx,544
 mov esi,sh_menu3
 call gfx_textout
.done: popad
 ret
sh_button_draw:
 mov dx,0xc618
 call gfx_fillrect
 mov dx,0x4208
 call gfx_rectangle
 ret
; EAX=x EBX=y on fresh left click. CF set if shell consumed click.
sh_click:
 pushad
 cmp ebx,SH_BAR
 jb .menu
 cmp eax,84
 jae .tasks
 xor byte [sh_menu],1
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
 jae .used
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
 cmp eax,194
 jae .used
 cmp ebx,SH_MENU
 jb .used
 cmp ebx,515
 jb .menu1
 cmp ebx,537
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
sh_hidden dd 0
sh_menu db 0
sh_brand db 'REACTOS DE',0
sh_start db 'START',0
sh_status db 'STAGE 28',0
sh_menu1 db 'WINDOW 1',0
sh_menu2 db 'WINDOW 2',0
sh_menu3 db 'MINIMIZE',0
