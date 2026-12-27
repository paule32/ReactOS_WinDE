; Bridge between the desktop and the popup owned by USER32.DLL.
RG_POPUP379 equ 10248

; EAX presentation, EBP Registry window. Preserve both for the dialog broker.
reg_popup_signal379:
 test eax,eax
 jz .clear
 cmp dword [eax+RG_POPUP379+8],0
 je .clear
 mov [reg_menu_owner377],ebp
 ret
.clear:
 cmp ebp,[reg_menu_owner377]
 jne .done
 mov dword [reg_menu_owner377],0
.done:
 ret

reg_menu_closed_window377:
 cmp eax,[reg_menu_owner377]
 jne .done
 mov dword [reg_menu_owner377],0
.done:
 ret

; The panel surface already clips the window. EDI presentation, EBP owner.
reg_popup_blit379:
 cmp ebp,[wm_focus]
 jne .done
 cmp ebp,[reg_menu_owner377]
 jne .done
 pushad
 lea esi,[edi+RG_POPUP379]
 mov eax,[esi]
 mov ebx,[esi+4]
 mov ecx,[esi+8]
 mov ebp,[esi+12]
 test ecx,ecx
 jz .end
 test ebp,ebp
 jz .end
 mov esi,[esi+16]
 test esi,esi
 jz .end
 lea edx,[eax+ecx]
 cmp edx,[gfx_width]
 ja .end
 lea edx,[ebx+ebp]
 cmp edx,[gfx_height]
 ja .end
 call gfx_address
 jc .end
 cld
.row:
 push ecx
 push edi
 rep movsw
 pop edi
 pop ecx
 add edi,[gfx_pitch]
 dec ebp
 jnz .row
.end:
 popad
.done:
 ret

; EDI common mouse event. The kernel hit test selects a pane and value,
; then forwards pointer input without interpreting menu entries.
reg_menu_mouse377:
 pushad
 mov esi,[edi+12]
 mov eax,esi
 and eax,2
 xchg eax,[reg_menu_right377]
 mov ebp,[reg_menu_owner377]
 test ebp,ebp
 jnz .active
 test eax,eax
 jnz .pass
 test esi,2
 jz .pass
 test esi,1
 jnz .pass
 cmp dword [wm_button],0
 jne .pass
 cmp byte [sh_menu],0
 jne .pass
 cmp dword [wm_system_menu],0
 jne .pass
 cmp dword [app_menu_owner],0
 jne .pass
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 cmp ebx,[comp_work_h352]
 jae .pass
 call wm_hit
 cmp eax,4
 jb .pass
 cmp eax,[save_owner362]
 je .pass
 cmp byte [sm_window_kind155+eax-1],5
 jne .pass
 mov ebp,eax
 call sh_visible
 jc .pass
 call reg_query374
 test eax,eax
 jz .pass
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 mov edx,[eax+RG_BOTTOM374]
 sub edx,16
 cmp ebx,edx
 jae .pass
 cmp ecx,10
 jb .pass
 mov edx,[eax+RG_SPLIT374]
 sub edx,16
 cmp ecx,edx
 jb .tree
 add edx,RG_GAP374+18
 cmp ecx,edx
 jb .pass
 mov edx,[eax+RG_RIGHT374]
 sub edx,16
 cmp ecx,edx
 jae .pass
 sub ebx,RG_ROW_TOP374
 jb .pass
 mov ecx,25
 mov edx,[eax+RG_VALUES374]
 jmp .hit
.tree:
 sub ebx,RG_TREE_TOP379
 jb .pass
 mov ecx,24
 mov edx,[eax+RG_KEYS374]
.hit:
 shr ebx,4
 cmp ebx,edx
 jb .select
 mov ebx,-1
.select:
 push ebx
 push ecx
 mov eax,ebp
 call wm_raise
 pop ecx
 pop edx
 mov eax,2
 call panel_call159
 test eax,eax
 jz .pass
 mov dword [reg_click_owner375],0
 mov ecx,30
 jmp .point
.active:
 cmp ebp,[wm_focus]
 jne .dismiss_pass
 cmp byte [wm_switch_active154],0
 jne .dismiss_pass
 test esi,2
 jz .button
 test eax,eax
 jz .dismiss
.button:
 mov eax,esi
 and eax,1
 xchg eax,[wm_button]
 mov ecx,31
 test esi,1
 jz .up
 test eax,eax
 jnz .point
 mov ecx,32
 jmp .point
.up:
 test eax,eax
 jz .point
 mov ecx,33
.point:
 push ecx
 mov eax,ebp
 call sh_visible
 pop ecx
 jc .dismiss
 mov edx,[gfx_cursor_y]
 sub edx,[edi+WM_Y]
 shl edx,16
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 mov dx,ax
 call reg_menu_forward379
 jmp .used
.dismiss_pass:
 mov ecx,35
 xor edx,edx
 call reg_menu_forward379
 jmp .pass
.dismiss:
 mov ecx,35
 xor edx,edx
 call reg_menu_forward379
.used:
 popad
 stc
 ret
.pass:
 popad
 clc
 ret

reg_menu_key377:
 cmp dword [reg_menu_owner377],0
 je .pass
 pushad
 mov ebp,[reg_menu_owner377]
 cmp ebp,[wm_focus]
 jne .dismiss
 test dword [edi+12],1
 jnz .used
 mov ecx,34
 mov edx,[edi+4]
 call reg_menu_forward379
.used:
 popad
 stc
 ret
.dismiss:
 mov ecx,35
 xor edx,edx
 call reg_menu_forward379
 popad
.pass:
 clc
 ret

reg_menu_forward379:
 mov eax,2
 call panel_call159
 jmp panel_changed159

reg_menu_owner377 dd 0
reg_menu_right377 dd 0
