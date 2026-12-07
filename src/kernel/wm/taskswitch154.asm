; Graphical Alt+Tab switcher. Stable MRU snapshot, includes minimized tasks.
; It is a transient compositor overlay, not a fourth kernel window slot.
; All routines run in idle context. No mouse or normal key reaches clients
; while the overlay is open. Left Alt only (right Alt/AltGr is excluded).
TS154_CELL equ 48
TS154_H equ 76
TS154_Y equ (SH_BAR-TS154_H)/2

; EDI common key event. CF means consumed.
wm_switch_key154:
 pushad
 cmp byte [gfx_active],1
 jne .pass
 cmp byte [comp_ready],1
 jne .pass
 mov eax,[edi+4]
 mov edx,[edi+12]
 cmp eax,0x38
 jne .tab
 test edx,2
 jnz .other
 test edx,1
 jnz .alt_up169
 cmp byte [wm_switch_active154],0
 jne .used
 mov byte [wm_switch_tab154],0
 jmp .pass
.alt_up169:
 mov byte [wm_switch_tab154],0
 cmp byte [wm_switch_active154],0
 je .pass
 ; Clear and publish the overlay BEFORE showing the chosen task.
 mov byte [wm_switch_active154],0
 call wm_paint
 mov ecx,[wm_switch_selected154]
 movzx eax,byte [wm_switch_ids154+ecx]
 call sh_activate
 mov byte [comp_dirty],1
 jmp .used
.tab:
 cmp eax,0x0f
 jne .other
 test edx,2
 jnz .other
 test edx,1
 jz .make
 mov byte [wm_switch_tab154],0
 cmp byte [wm_switch_active154],0
 jne .used
 test edx,4
 jnz .used
 jmp .pass
.make:
 test edx,4
 jz .other
 cmp byte [wm_switch_tab154],1
 je .used
 cmp byte [wm_switch_active154],1
 je .step
 ; Don't interrupt a window drag, resize or captured control.
 cmp dword [wm_button],0
 jne .used
 cmp dword [wm_drag],0
 jne .used
 cmp dword [wm_resize_id],0
 jne .used
 call wm_switch_open154
 cmp byte [wm_switch_active154],0
 je .used
 ; With no visible task, backwards begins before the first entry.
 cmp dword [wm_focus],0
 jne .step
 test dword [edi+12],8
 jz .step
 mov dword [wm_switch_selected154],0
.step:
 mov byte [wm_switch_tab154],1
 mov eax,[wm_switch_selected154]
 test dword [edi+12],8
 jnz .back
 inc eax
 cmp eax,[wm_switch_count154]
 jb .save
 xor eax,eax
 jmp .save
.back:
 test eax,eax
 jnz .dec
 mov eax,[wm_switch_count154]
.dec: dec eax
.save:
 mov [wm_switch_selected154],eax
 mov byte [comp_dirty],1
 jmp .used
.other:
 cmp byte [wm_switch_active154],0
 je .pass
 cmp eax,1
 jne .used
 test edx,1
 jnz .used
 ; Escape cancels without changing focus.
 mov byte [wm_switch_active154],0
 mov byte [comp_dirty],1
.used: popad
 stc
 ret
.pass: popad
 clc
 ret

wm_switch_open154:
 pushad
 mov dword [wm_switch_count154],0
 mov dword [wm_switch_selected154],0
 mov ebp,WM_MAX155-1
.scan:
 movzx eax,byte [wm_zorder+ebp]
 call wm_get
 jc .next
 mov ecx,[wm_switch_count154]
 mov [wm_switch_ids154+ecx],al
 cmp eax,[wm_focus]
 jne .count
 mov [wm_switch_selected154],ecx
.count: inc dword [wm_switch_count154]
.next: dec ebp
 jns .scan
 cmp dword [wm_switch_count154],0
 je .done
 ; No visible focus (all minimized): first forward step selects MRU.
 cmp dword [wm_focus],0
 jne .close
 mov eax,[wm_switch_count154]
 dec eax
 mov [wm_switch_selected154],eax
 ; direction is handled by the caller; forward start uses last entry.
.close:
 call wm_menu_close
 mov byte [sh_menu],0
 mov dword [wm_system_menu],0
 mov byte [console_menu],0
 call wm_click_reset
 mov byte [wm_switch_active154],1
.done: popad
 ret

; Mouse packets are swallowed while the overlay is visible, but synchronize
; the common left-button edge so releasing Alt cannot generate a false click.
wm_switch_mouse154:
 cmp byte [wm_switch_active154],0
 je .pass
 call wm_switch_pointer155
 push eax
 mov eax,[edi+12]
 and eax,1
 mov [wm_button],eax
 mov eax,[edi+12]
 and eax,2
 mov [console_right],eax
 pop eax
 stc
 ret
.pass: clc
 ret

; Draw after the shell, before cursor/publish. Icons are true 32x32 regions;
; labels use exactly the same x-range with a hard exclusive right edge.
wm_switch_draw154:
 jmp wm_switch_draw155

wm_switch_active154 db 0
wm_switch_tab154 db 0
wm_switch_ids154 times WM_MAX155 db 0
align 4
wm_switch_count154 dd 0
wm_switch_selected154 dd 0
wm_switch_x154 dd 0
