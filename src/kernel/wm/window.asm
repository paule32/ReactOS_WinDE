; Private kernel window manager: two legacy slots, three from Stage 30 Fix 5.
; All calls from boot or idle, never from IRQ. Slot 3 is the native console.
WM_X equ 0
WM_Y equ 4
WM_W equ 8
WM_H equ 12
WM_TITLE equ 16
WM_LIVE equ 20
WM_SIZE equ 24
%ifdef SHELL54
WM_MAX155 equ 128
%else
WM_MAX155 equ 12
%endif
; EAX handle -> EDI record, CF invalid.
wm_get:
 cmp eax,1
 jb .bad
%if STAGE >= 30
 cmp eax,WM_MAX155
%else
 cmp eax,2
%endif
 ja .bad
 imul edi,eax,WM_SIZE
 add edi,wm_windows-WM_SIZE
 cmp dword [edi+WM_LIVE],1
 jne .bad
 clc
 ret
.bad: stc
 ret
; EAX=x EBX=y ECX=w EDX=h ESI=trusted title; returns handle or zero/CF.
wm_create:
 pushad
%if STAGE >= 28
 cmp eax,[comp_width259]
 jae .bad
 cmp ebx,[comp_height259]
 jae .bad
%else
 cmp eax,800
 jae .bad
 cmp ebx,600
 jae .bad
%endif
 cmp ecx,64
 jb .bad
 cmp edx,48
 jb .bad
%if STAGE >= 28
 mov edi,[comp_width259]
%else
 mov edi,800
%endif
 sub edi,eax
 cmp ecx,edi
 ja .bad
%if STAGE >= 28
 mov edi,[comp_height259]
%else
 mov edi,600
%endif
 sub edi,ebx
 cmp edx,edi
 ja .bad
%if STAGE >= 30
 ; The current viewport backs each packed window slot. The geometry
 ; bounds above also cap the multiplication before comparing bytes.
 mov edi,ecx
 imul edi,edx
 add edi,edi
 cmp edi,[comp_visible_bytes352]
 ja .bad
%elif STAGE >= 28
 ; Window surface capacity: 512 KiB (262144 RGB565 pixels).
 mov edi,ecx
 imul edi,edx
 cmp edi,0x40000
 ja .bad
%endif
 mov ebp,[wm_next]
%if STAGE >= 30
 ; Initial boot fixtures use 1 and 2; 3 is always reserved for CONSOLE.
 cmp ebp,2
 jb .slot
 mov ebp,3
.scan155:
 cmp ebp,WM_MAX155
 jae .bad
 imul edi,ebp,WM_SIZE
 cmp dword [wm_windows+edi+WM_LIVE],0
 je .slot
 inc ebp
 jmp .scan155
.slot:
%else
 cmp ebp,2
 jae .bad
%endif
 imul edi,ebp,WM_SIZE
 add edi,wm_windows
 mov [edi+WM_X],eax
 mov [edi+WM_Y],ebx
 mov [edi+WM_W],ecx
 mov [edi+WM_H],edx
 mov [edi+WM_TITLE],esi
 mov dword [edi+WM_LIVE],1
 inc ebp
 mov [wm_next],ebp
%if STAGE >= 30
 mov eax,ebp
 btr dword [wm_maximized],eax
 btr dword [sh_hidden],eax
 mov byte [comp_valid+eax-1],0
 call wm_raise
%else
 mov [wm_focus],ebp
%endif
 mov [esp+28],ebp
 popad
 clc
 ret
.bad:
 mov dword [esp+28],0
 popad
 stc
 ret
; EAX handle, EBX=x ECX=y. Stage 28 keeps a 21-pixel visible grip.
wm_move:
 pushad
 call wm_get
 jc .bad
%if STAGE >= 28
 cmp ebx,[comp_max_x352]
 ja .bad
 cmp ecx,[comp_max_y352]
 ja .bad
%else
 cmp ebx,800
 jae .bad
 cmp ecx,600
 jae .bad
 mov edx,800
 sub edx,ebx
 cmp [edi+WM_W],edx
 ja .bad
 mov edx,600
 sub edx,ecx
 cmp [edi+WM_H],edx
 ja .bad
%endif
 mov [edi+WM_X],ebx
 mov [edi+WM_Y],ecx
 popad
 clc
 ret
.bad: popad
 stc
 ret
; EAX handle. No reuse this boot.
wm_destroy:
 pushad
 call wm_get
 jc .bad
%if STAGE >= 30
 cmp eax,3
 jne .not_console
 call console_close_state
.not_console:
%ifdef SHELL54
 call save_dialog_teardown362
 call frame_destroy221
 call btn_destroy167
 call ed_is158
 jc .not_editor159
 push ebp
 mov ebp,eax
 call ed_dialog_detach166
 pop ebp
 pushad
 mov ebp,eax
 mov eax,7
 xor ecx,ecx
 xor edx,edx
 call ed_call158
 popad
.not_editor159:
 call panel_release159
%endif
%endif
 mov dword [edi+WM_LIVE],0
%if STAGE >= 30
 btr dword [wm_maximized],eax
 btr dword [sh_hidden],eax
 mov byte [comp_valid+eax-1],0
 cmp [wm_focus],eax
 jne .ok
 call wm_pick_focus
 jmp .ok
%else
 cmp [wm_focus],eax
 jne .ok
 xor eax,3
 %if STAGE >= 28
 call sh_visible
%else
 call wm_get
%endif
 jnc .focus
 xor eax,eax
.focus: mov [wm_focus],eax
%endif
.ok: popad
 clc
 ret
.bad: popad
 stc
 ret
; EAX=x EBX=y -> EAX topmost handle or zero. Focus is topmost.
wm_hit:
 push ebx
 push ecx
 push edx
 push edi
 mov ecx,eax
 mov edx,[wm_focus]
 test edx,edx
 jz .none
 mov eax,edx
 call .one
 jnc .done
%if STAGE >= 30
 mov edi,WM_MAX155-1
.more:
 movzx eax,byte [wm_zorder+edi]
 cmp eax,edx
 je .next
 push edi
 call .one
 pop edi
 jnc .done
.next:
 dec edi
 jns .more
%else
 mov eax,edx
 xor eax,3
 call .one
 jnc .done
%endif
.none: xor eax,eax
.done:
 pop edi
 pop edx
 pop ecx
 pop ebx
 ret
.one:
%if STAGE >= 28
 call sh_visible
%else
 call wm_get
%endif
 jc .miss
 cmp ecx,[edi+WM_X]
 jb .miss
 cmp ebx,[edi+WM_Y]
 jb .miss
 push eax
 mov eax,ecx
 sub eax,[edi+WM_X]
 cmp eax,[edi+WM_W]
 pop eax
 jae .miss
 push eax
 mov eax,ebx
 sub eax,[edi+WM_Y]
 cmp eax,[edi+WM_H]
 pop eax
 jae .miss
 clc
 ret
.miss: stc
 ret
%if STAGE >= 30
wm_windows times WM_MAX155*WM_SIZE db 0
%else
wm_windows times 2*WM_SIZE db 0
%endif
wm_next dd 0
wm_focus dd 0
