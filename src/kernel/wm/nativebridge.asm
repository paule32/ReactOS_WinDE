; Private cdecl interface, fixed module loaded by BIOS. Boot/idle only.
NATIVE_BASE equ 0x40000
NATIVE_STACK equ 0x78000
%macro NC_ENTER 0
 pushad
 mov ebp,esp
 mov esp,NATIVE_STACK
 cld
%endmacro
%macro NC_EXIT 0
 mov esp,ebp
 mov [esp+28],eax
 popad
%endmacro
native_boot:
 pushad
 cmp dword [NATIVE_BASE],0x344e4452
 jne .bad
 cmp dword [NATIVE_BASE+4],1
 jne .bad
 mov edi,0x50000
 xor eax,eax
 mov ecx,0x20000/4
 rep stosd
 NC_ENTER
 push dword cm_next
 push dword CM_KBASE
 call [NATIVE_BASE+8]
 NC_EXIT
 test eax,eax
 js .bad
 mov byte [native_ready],1
 mov esi,native_mount_msg
 call debug_string
 call native_save
 jmp .done
.bad:
 mov esi,native_fail_msg
 call debug_string
.done:
 popad
 ret
native_save:
 cmp byte [native_ready],1
 jne .done
 NC_ENTER
 push dword [cm_next]
 push dword CM_KBASE
 call [NATIVE_BASE+12]
 NC_EXIT
 test eax,eax
 js .failed
 cmp eax,1
 jne .done
 pushad
 mov esi,native_save_msg
 call debug_string
 popad
 jmp .done
.failed:
 pushad
 mov esi,native_save_error
 call debug_string
 popad
.done: ret
native_idle:
 pushad
 mov eax,[timer_ticks]
 sub eax,[native_last]
 cmp eax,100
 jb .done
 mov eax,[timer_ticks]
 mov [native_last],eax
 call native_save
.done: popad
 ret
; F opens/reloads FONT.TTF (or SYSTEM.TTF), I installs, Esc exits viewer.
; All drawing stays in window 1's cached compositor surface.
native_key:
 pushad
 cmp byte [native_ready],1
 jne .done
 cmp byte [gfx_active],1
 jne .done
 mov eax,[edi+8]
 call native_action
.done: popad
 ret
; EAX ASCII command. Called by keyboard and viewer menu.
native_action:
 pushad
 cmp eax,'F'
 je .open
 cmp eax,'f'
 je .open
 cmp byte [native_view],0
 je .done
 cmp eax,27
 je .close
 cmp eax,'I'
 je .install
 cmp eax,'i'
 je .install
 cmp eax,'l'
 je .installed
 cmp eax,'n'
 je .next
 cmp eax,'p'
 je .prev
 cmp byte [native_picker],1
 jne .done
 cmp eax,'0'
 jb .done
 cmp eax,'9'
 ja .done
 sub eax,'0'
 NC_ENTER
 push eax
 call [NATIVE_BASE+36]
 NC_EXIT
 mov byte [native_status],0
 test eax,eax
 jnz .dirty
 mov byte [native_status],1
 mov byte [native_picker],0
 jmp .dirty
.install:
 cmp byte [native_picker],1
 je .done
 NC_ENTER
 call [NATIVE_BASE+40]
 NC_EXIT
 mov byte [native_status],3
 test eax,eax
 jnz .dirty
 mov byte [native_status],2
 jmp .dirty
.open:
 mov eax,1
 call wm_get
 jc .done
 mov byte [native_view],1
 mov dword [wm_windows+WM_TITLE],native_title
 mov eax,1
 call sh_activate
 mov dword [native_mode],0
 jmp .reset
.installed:
 mov dword [native_mode],1
.reset:
 mov dword [native_page],0
 jmp .list
.next:
 cmp byte [native_picker],1
 jne .done
 cmp dword [native_count],10
 jne .done
 inc dword [native_page]
 jmp .list
.prev:
 cmp byte [native_picker],1
 jne .done
 cmp dword [native_page],0
 je .done
 dec dword [native_page]
.list:
 mov byte [native_picker],1
 NC_ENTER
 push dword [native_page]
 push dword [native_mode]
 call [NATIVE_BASE+28]
 NC_EXIT
 test eax,eax
 jns .count
 xor eax,eax
.count:
 mov [native_count],eax
 jmp .dirty
.close:
 mov byte [native_view],0
 mov byte [native_picker],0
 mov dword [wm_windows+WM_TITLE],wm_title1
.dirty:
 mov byte [comp_valid],0
 mov byte [comp_dirty],1
.done: popad
 ret
native_draw:
 pushad
 ; Clear default label, preserve caption and border.
 mov eax,6
 mov ebx,29
 mov ecx,[gfx_width]
 sub ecx,12
 mov esi,[gfx_height]
 sub esi,35
 mov dx,0xffff
 call gfx_fillrect
 mov eax,10
 mov ebx,32
 mov esi,native_menu
 xor edx,edx
 call gfx_textout
 cmp byte [native_picker],1
 je .picker
 mov esi,native_no_font
 cmp byte [native_status],0
 je .status
 mov esi,native_loaded
 cmp byte [native_status],1
 je .status
 mov esi,native_installed_msg
 cmp byte [native_status],2
 je .status
 mov esi,native_error
.status:
 mov eax,10
 mov ebx,43
 call gfx_textout
 cmp byte [native_status],0
 je .done
 NC_ENTER
 push dword [gfx_height]
 push dword [gfx_width]
 push dword [gfx_base]
 call [NATIVE_BASE+20]
 NC_EXIT
 jmp .done
.picker:
 mov eax,10
 mov ebx,48
 mov esi,native_pick_hint
 xor edx,edx
 call gfx_textout
 xor ebx,ebx
.row:
 cmp ebx,[native_count]
 jae .done
 NC_ENTER
 push dword native_namebuf+2
 push ebx
 call [NATIVE_BASE+32]
 NC_EXIT
 test eax,eax
 jnz .done
 mov eax,ebx
 add al,'0'
 mov [native_namebuf],al
 push ebx
 imul ebx,18
 add ebx,65
 mov eax,12
 mov esi,native_namebuf
 xor edx,edx
 call gfx_textout
 pop ebx
 inc ebx
 jmp .row
.done: popad
 ret
native_picker db 0
native_mode dd 0
native_page dd 0
native_count dd 0
native_namebuf db '0 ',0,0,0,0,0,0,0,0,0,0,0,0,0
native_pick_hint db 'SELECT 0-9  P PREV  N NEXT',0
native_ready db 0
native_view db 0
native_status db 0
native_last dd 0
native_title db 'FONT VIEWER',0
native_menu db 'OPEN FONT     INSTALL       FONTS      CLOSE',0
native_no_font db 'FONT TTF NOT LOADED',0
native_loaded db 'FONT LOADED',0
native_installed_msg db 'FONT INSTALLED',0
native_error db 'INSTALL ERROR OR EXISTS',0
native_microsoft db 'Microsoft',0
native_windows db 'Windows',0
native_currentversion db 'CurrentVersion',0
native_fonts_key db 'Fonts',0
native_font_value db 'SystemFont',0
native_installed db 'SYSTEM.TTF',0
native_installed_end:
native_mount_msg db 'NATIVE FAT32 MOUNT OK',10,0
native_fail_msg db 'NATIVE FAT32 NOT AVAILABLE',10,0
native_save_msg db 'NATIVE REGISTRY SAVED',10,0
native_save_error db 'NATIVE REGISTRY SAVE ERROR',10,0
