; Validated presentation from registry160.h. All coordinates are local.
RG_SPLIT374 equ 804
RG_TYPE_X374 equ RG_SPLIT374+4
RG_DATA_X374 equ RG_SPLIT374+8
RG_RIGHT374 equ RG_SPLIT374+12
RG_BOTTOM374 equ RG_SPLIT374+16
RG_KEYS374 equ RG_SPLIT374+24
RG_VALUES374 equ RG_SPLIT374+28
RG_KEY_SEL374 equ RG_SPLIT374+32
RG_VALUE_SEL374 equ RG_SPLIT374+36
RG_FOCUS374 equ RG_SPLIT374+40
RG_TREE374 equ RG_SPLIT374+44
RG_LIST374 equ RG_SPLIT374+1196
RG_KEY_SIZE374 equ 36
RG_VALUE_SIZE374 equ 240
RG_TOP374 equ 48
RG_ROW_TOP374 equ 74
RG_TREE_TOP379 equ 50
RG_LINE374 equ 16
RG_GAP374 equ 6
RG_SELECT_KEY374 equ 4
RG_TOGGLE_KEY374 equ 5
RG_SELECT_VALUE374 equ 6
RG_WHEEL_TREE374 equ 7

; EBP window id, EDI presentation. Save the painted edges for hover.
reg_draw374:
 pushad
 push ebp
 imul eax,ebp,20
 lea esi,[edi+RG_SPLIT374]
 lea edx,[reg_geometry374+eax-20]
 push edi
 mov edi,edx
 mov ecx,5
 cld
 rep movsd
 pop edi
 cmp dword [edi+RG_RIGHT374],0
 je .done
 mov eax,8
 mov ebx,RG_TOP374
 mov ecx,[edi+RG_SPLIT374]
 sub ecx,eax
 mov esi,[edi+RG_BOTTOM374]
 sub esi,ebx
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 mov eax,[edi+RG_SPLIT374]
 mov ecx,RG_GAP374
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 add eax,RG_GAP374
 mov ecx,[edi+RG_RIGHT374]
 sub ecx,eax
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken

 mov eax,[edi+RG_SPLIT374]
 add eax,RG_GAP374+2
 mov ebx,RG_TOP374+2
 mov ecx,[edi+RG_TYPE_X374]
 mov esi,reg_name374
 call reg_header374
 mov eax,[edi+RG_TYPE_X374]
 mov ecx,[edi+RG_DATA_X374]
 mov esi,reg_type374
 call reg_header374
 mov eax,[edi+RG_DATA_X374]
 mov ecx,[edi+RG_RIGHT374]
 sub ecx,2
 mov esi,reg_data374
 call reg_header374

 xor ebp,ebp
.tree:
 cmp ebp,[edi+RG_KEYS374]
 jae .values
 imul ebx,ebp,RG_LINE374
 add ebx,RG_TREE_TOP379
 cmp ebp,[edi+RG_KEY_SEL374]
 jne .key
 mov eax,10
 mov ecx,[edi+RG_SPLIT374]
 sub ecx,26
 mov esi,RG_LINE374
 mov dx,WIN95_ACTIVE_TITLE
 cmp dword [edi+RG_FOCUS374],0
 je .key_fill
 mov dx,WIN95_LIGHT
.key_fill:
 call gfx_fillrect
.key:
 imul esi,ebp,RG_KEY_SIZE374
 lea esi,[edi+RG_TREE374+esi]
 movzx eax,byte [esi+32]
 mov ecx,[edi+RG_SPLIT374]
 call reg_indent374
 call reg_branch374
 add eax,14
 sub ecx,17
 xor edx,edx
 cmp ebp,[edi+RG_KEY_SEL374]
 jne .key_text
 cmp dword [edi+RG_FOCUS374],0
 jne .key_text
 mov dx,WIN95_HIGHLIGHT
.key_text:
 call ui_arial_normal221
 inc ebp
 jmp .tree
.values:
 xor ebp,ebp
.value:
 cmp ebp,[edi+RG_VALUES374]
 jae .bars
 mov eax,[edi+RG_SPLIT374]
 add eax,RG_GAP374+2
 imul ebx,ebp,RG_LINE374
 add ebx,RG_ROW_TOP374
 mov ecx,[edi+RG_RIGHT374]
 sub ecx,eax
 sub ecx,16
 mov esi,RG_LINE374
 mov dx,WIN95_HIGHLIGHT
 test ebp,1
 jz .value_selected
 mov dx,0xf7be
.value_selected:
 cmp dword [edi+RG_FOCUS374],1
 jne .value_fill
 cmp ebp,[edi+RG_VALUE_SEL374]
 jne .value_fill
 mov dx,WIN95_ACTIVE_TITLE
.value_fill:
 call gfx_fillrect
 xor edx,edx
 cmp dword [edi+RG_FOCUS374],1
 jne .columns
 cmp ebp,[edi+RG_VALUE_SEL374]
 jne .columns
 mov dx,WIN95_HIGHLIGHT
.columns:
 add eax,6
 imul esi,ebp,RG_VALUE_SIZE374
 lea esi,[edi+RG_LIST374+esi]
 mov ecx,[edi+RG_TYPE_X374]
 sub ecx,2
 call ui_arial_normal221
 mov eax,[edi+RG_TYPE_X374]
 add eax,6
 mov ecx,[edi+RG_DATA_X374]
 sub ecx,2
 add esi,32
 call ui_arial_normal221
 mov eax,[edi+RG_DATA_X374]
 add eax,6
 mov ecx,[edi+RG_RIGHT374]
 sub ecx,17
 add esi,16
 call ui_arial_normal221
 inc ebp
 jmp .value
.bars:
 call reg_bars_draw379
 mov ebp,[esp]
 call reg_popup_blit379
.done:
 pop ebp
 popad
 ret

; Match the raised RDP statistics header. ECX is the exclusive right edge.
reg_header374:
 pushad
 sub ecx,eax
 push esi
 mov esi,24
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 pop esi
 lea ecx,[eax+ecx-2]
 add eax,7
 add ebx,4
 xor edx,edx
 call ui_arial_normal221
 popad
 ret

; Keep the branch marker reachable when the tree pane is narrow.
; EAX depth, ECX split, return EAX glyph origin.
reg_indent374:
 imul eax,12
 add eax,14
 sub ecx,44
 jnc .compare
 mov eax,10
 jmp .done
.compare:
 cmp eax,ecx
 jbe .done
 mov eax,ecx
.done:
 add ecx,44
 ret

; EAX marker origin, EBX row y, ESI tree row.
reg_branch374:
 pushad
 movzx edi,byte [esi+33]
 cmp byte [esi+32],0
 je .box
 push eax
 lea eax,[eax+4]
 mov ecx,1
 mov esi,8
 mov dx,WIN95_SHADOW
 call gfx_fillrect
 pop eax
.box:
 test edi,edi
 je .leaf
 add ebx,4
 mov ecx,9
 mov esi,9
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 mov dx,WIN95_SHADOW
 call gfx_rectangle
 add eax,2
 add ebx,4
 mov ecx,5
 mov esi,1
 xor edx,edx
 call gfx_fillrect
 cmp edi,2
 jne .done
 add eax,2
 sub ebx,2
 mov ecx,1
 mov esi,5
 xor edx,edx
 call gfx_fillrect
 jmp .done
.leaf:
 add eax,4
 add ebx,8
 mov ecx,7
 mov esi,1
 mov dx,WIN95_SHADOW
 call gfx_fillrect
.done:
 popad
 ret

; ECX local X, EBX local Y, EDI five saved geometry dwords (split to bottom).
; EAX drag command or zero, EDX the matching edge. Same test for hover/press.
reg_edge374:
 xor eax,eax
 cmp ebx,RG_TOP374
 jb .done
 cmp ebx,[edi+16]
 jae .done
 mov edx,[edi]
 mov eax,ecx
 sub eax,edx
 cmp eax,RG_GAP374
 jb .split
 xor eax,eax
 cmp ebx,RG_ROW_TOP374
 jae .done
 mov edx,[edi+4]
 lea eax,[ecx+3]
 sub eax,edx
 cmp eax,7
 jb .type
 mov edx,[edi+8]
 lea eax,[ecx+3]
 sub eax,edx
 cmp eax,7
 jb .data
 xor eax,eax
.done:
 ret
.split:
 mov eax,1
 ret
.type:
 mov eax,2
 ret
.data:
 mov eax,3
 ret

; EBP owner and EDI window record.
reg_query374:
 mov ecx,[edi+WM_W]
 mov edx,[edi+WM_H]
 mov eax,1
 jmp panel_call159

reg_click374:
 pushad
 call reg_query374
 test eax,eax
 jz .other
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 mov esi,eax
 lea edi,[eax+RG_SPLIT374]
 call reg_edge374
 test eax,eax
 jz .rows
 mov [reg_capture374],ebp
 mov [reg_grab_cmd374],eax
 mov [reg_last_x374],edx
 sub ecx,edx
 mov [reg_grab_dx374],ecx
 jmp .other
.rows:
 call reg_bar_click379
 jc .other
 cmp ecx,10
 jb .other
 mov eax,[esi+RG_BOTTOM374]
 sub eax,16
 cmp ebx,eax
 jae .other
 mov eax,[esi+RG_SPLIT374]
 sub eax,16
 cmp ecx,eax
 jb .tree
 add eax,RG_GAP374+18
 cmp ecx,eax
 jb .other
 mov eax,[esi+RG_RIGHT374]
 sub eax,16
 cmp ecx,eax
 jae .other
 sub ebx,RG_ROW_TOP374
 jb .other
 shr ebx,4
 cmp ebx,[esi+RG_VALUES374]
 jae .other
 call reg_double375
 mov ecx,RG_SELECT_VALUE374
 jnc .send
 mov ecx,RG_OPEN375
 jmp .send
.tree:
 mov dword [reg_click_owner375],0
 sub ebx,RG_TREE_TOP379
 jb .done
 shr ebx,4
 cmp ebx,[esi+RG_KEYS374]
 jae .done
 imul eax,ebx,RG_KEY_SIZE374
 lea edi,[esi+RG_TREE374+eax]
 push ecx
 movzx eax,byte [edi+32]
 mov ecx,[esi+RG_SPLIT374]
 call reg_indent374
 pop ecx
 sub ecx,eax
 cmp ecx,9
 jae .select
 cmp byte [edi+33],0
 je .select
 mov ecx,RG_TOGGLE_KEY374
 jmp .send
.select:
 mov ecx,RG_SELECT_KEY374
.send:
 mov edx,ebx
 mov eax,2
 call panel_call159
 call panel_changed159
 jmp .done
.other:
 mov dword [reg_click_owner375],0
.done:
 popad
 ret

; EDI pointer event. Own the gesture until release, even outside the window.
reg_drag374:
 call reg_bar_drag379
 jc .scroll
 pushad
 mov eax,[reg_capture374]
 test eax,eax
 jz .pass
 mov esi,[edi+12]
 cmp eax,[wm_focus]
 jne .release
 cmp dword [app_menu_owner],0
 jne .release
 cmp byte [wm_switch_active154],0
 jne .release
 call sh_visible
 jc .release
 mov ebp,eax
 mov edx,[gfx_cursor_x]
 sub edx,[edi+WM_X]
 sub edx,[reg_grab_dx374]
 cmp edx,[reg_last_x374]
 je .button
 mov [reg_last_x374],edx
 mov ecx,[reg_grab_cmd374]
 mov eax,2
 call panel_call159
 call panel_changed159
.button:
 test esi,1
 jz .release
.used:
 popad
 stc
 ret
.release:
 mov dword [reg_capture374],0
 mov dword [wm_button],0
 jmp .used
.pass:
 popad
 clc
.scroll:
 ret

; EAX window id, EDI window record. Only check the paint cache used by the
; cursor path, so pointer movement never calls the PE just to test a divider.
reg_hover374:
 pushad
 cmp eax,4
 jb .pass
 cmp byte [sm_window_kind155+eax-1],5
 jne .pass
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 imul eax,20
 lea edi,[reg_geometry374+eax-20]
 call reg_edge374
 test eax,eax
 jz .pass
 popad
 stc
 ret
.pass:
 popad
 clc
 ret

; EAX window under the cursor, EBP signed notch count.
reg_wheel374:
 pushad
 cmp byte [sm_window_kind155+eax-1],5
 jne .pass
 call sh_visible
 jc .pass
 push ebp
 mov ebp,eax
 call reg_query374
 pop edx
 test eax,eax
 jz .pass
 mov ecx,[gfx_cursor_x]
 sub ecx,[edi+WM_X]
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 cmp ebx,RG_TREE_TOP379
 jb .pass
 cmp ebx,[eax+RG_BOTTOM374]
 jae .pass
 cmp ecx,10
 jb .pass
 cmp ecx,[eax+RG_RIGHT374]
 jae .pass
 mov ebx,RG_WHEEL_TREE374
 cmp ecx,[eax+RG_SPLIT374]
 jb .send
 mov esi,[eax+RG_SPLIT374]
 add esi,RG_GAP374
 cmp ecx,esi
 jb .pass
 inc ebx
.send:
 mov dword [reg_click_owner375],0
 mov ecx,ebx
 imul edx,-3
 mov eax,2
 call panel_call159
 call panel_changed159
 popad
 stc
 ret
.pass:
 popad
 clc
 ret

; EAX closing id. Clear cached hover geometry before the slot can be reused.
reg_release374:
 pushad
 cmp eax,[reg_bar_owner379]
 jne .menu
 mov dword [reg_bar_owner379],0
 mov dword [wm_button],0
.menu:
 call reg_menu_closed_window377
 cmp eax,[reg_click_owner375]
 jne .capture
 mov dword [reg_click_owner375],0
.capture:
 cmp eax,[reg_capture374]
 jne .clear
 mov dword [reg_capture374],0
 mov dword [wm_button],0
.clear:
 imul eax,20
 lea edi,[reg_geometry374+eax-20]
 mov ecx,5
 xor eax,eax
 cld
 rep stosd
 popad
 ret

reg_name374 db 'Name',0
reg_type374 db 'Type',0
reg_data374 db 'Data',0
align 4
reg_geometry374 times WM_MAX155*5 dd 0
reg_capture374 dd 0
reg_grab_cmd374 dd 0
reg_grab_dx374 dd 0
reg_last_x374 dd 0

%include "regscroll379.asm"
