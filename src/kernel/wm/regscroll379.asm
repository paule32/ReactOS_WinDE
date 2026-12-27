; Four independent bars. This geometry is shared by drawing, hit tests
; and drag capture. Commands 36..39 follow the same order as the bars.
RG_SCROLL379 equ 10268
RG_TROWS379 equ RG_SCROLL379
RG_TTOP379 equ RG_SCROLL379+4
RG_TTOTAL379 equ RG_SCROLL379+8
RG_VTOP379 equ RG_SCROLL379+12
RG_VTOTAL379 equ RG_SCROLL379+16
RG_TLEFT379 equ RG_SCROLL379+20
RG_TMAX379 equ RG_SCROLL379+24
RG_VLEFT379 equ RG_SCROLL379+28
RG_VMAX379 equ RG_SCROLL379+32

; EDI presentation, ECX bar. Record x/y, length, viewport, total, position.
reg_bar_geometry379:
 pushad
 mov eax,[edi+RG_SPLIT374]
 mov edx,[edi+RG_BOTTOM374]
 sub edx,16
 cmp ecx,2
 jae .horizontal
 mov ebx,RG_TREE_TOP379
 mov ebp,[edi+RG_TROWS379]
 mov esi,[edi+RG_TTOTAL379]
 mov ecx,[edi+RG_TTOP379]
 cmp dword [reg_bar_axis379],0
 je .vertical
 mov eax,[edi+RG_RIGHT374]
 mov ebx,RG_ROW_TOP374
 mov ebp,[edi+RG_SPLIT374+20]
 mov esi,[edi+RG_VTOTAL379]
 mov ecx,[edi+RG_VTOP379]
.vertical:
 sub eax,16
 sub edx,ebx
 jmp .store
.horizontal:
 mov ebx,edx
 mov edx,eax
 sub edx,26
 mov eax,10
 mov esi,[edi+RG_TMAX379]
 mov ecx,[edi+RG_TLEFT379]
 cmp dword [reg_bar_axis379],2
 je .columns
 mov eax,[edi+RG_SPLIT374]
 add eax,RG_GAP374+2
 mov edx,[edi+RG_RIGHT374]
 sub edx,eax
 sub edx,16
 mov esi,[edi+RG_VMAX379]
 mov ecx,[edi+RG_VLEFT379]
.columns:
 mov ebp,edx
 shr ebp,3
 add esi,ebp
.store:
 mov [reg_bar_x379],eax
 mov [reg_bar_y379],ebx
 mov [reg_bar_length379],edx
 mov [reg_bar_view379],ebp
 mov [reg_bar_total379],esi
 mov [reg_bar_pos379],ecx
 popad
 ret

reg_bars_draw379:
 pushad
 xor ecx,ecx
.bar:
 mov [reg_bar_axis379],ecx
 call reg_bar_geometry379
 push ecx
 mov eax,[reg_bar_x379]
 mov ebx,[reg_bar_y379]
 mov esi,[reg_bar_length379]
 mov ecx,[reg_bar_view379]
 mov edx,[reg_bar_pos379]
 mov ebp,[reg_bar_total379]
 cmp dword [reg_bar_axis379],2
 jae .horizontal
 call vbar_draw166
 jmp .next
.horizontal:
 call reg_bar_draw_h379
.next:
 pop ecx
 inc ecx
 cmp ecx,4
 jb .bar
 popad
 ret

reg_bar_draw_h379:
 cmp esi,36
 jb .done
 push edi
 mov ecx,esi
 mov esi,14
 mov dx,WIN95_LIGHT
 call gfx_fillrect
 call wm_sunken
 mov edi,2
 call ed_arrow_draw162
 add eax,ecx
 sub eax,14
 mov edi,3
 call ed_arrow_draw162
 mov eax,[reg_bar_length379]
 mov ebx,[reg_bar_total379]
 mov ecx,[reg_bar_view379]
 mov edx,[reg_bar_pos379]
 call ed_scroll_geometry162
 jnc .thumb
 mov eax,[reg_bar_length379]
 sub eax,28
 xor edx,edx
.thumb:
 mov ecx,eax
 mov eax,[reg_bar_x379]
 lea eax,[eax+edx+14]
 mov ebx,[reg_bar_y379]
 mov esi,14
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 pop edi
.done:
 ret

; EBP owner, ESI presentation, ECX/EBX local pointer. CF if on a bar.
reg_bar_click379:
 pushad
 mov edi,esi
 mov [reg_bar_mouse_x379],ecx
 mov [reg_bar_mouse_y379],ebx
 xor ecx,ecx
.test:
 mov [reg_bar_axis379],ecx
 call reg_bar_geometry379
 cmp dword [reg_bar_length379],36
 jb .next
 mov eax,[reg_bar_mouse_x379]
 sub eax,[reg_bar_x379]
 mov edx,[reg_bar_mouse_y379]
 sub edx,[reg_bar_y379]
 cmp ecx,2
 jae .horizontal
 xchg eax,edx
.horizontal:
 cmp edx,14
 jae .next
 cmp eax,[reg_bar_length379]
 jb .hit
.next:
 inc ecx
 cmp ecx,4
 jb .test
 popad
 clc
 ret
.hit:
 mov ebx,[reg_bar_total379]
 cmp ebx,[reg_bar_view379]
 jbe .used
 mov [reg_bar_pointer379],eax
 cmp eax,14
 jb .previous
 add eax,14
 cmp eax,[reg_bar_length379]
 jae .following
 mov eax,[reg_bar_length379]
 mov ecx,[reg_bar_view379]
 mov edx,[reg_bar_pos379]
 call ed_scroll_geometry162
 jc .used
 sub ebx,[reg_bar_view379]
 mov [reg_bar_limit379],ebx
 mov [reg_bar_travel379],ecx
 mov ebx,[reg_bar_pointer379]
 sub ebx,14
 sub ebx,edx
 cmp ebx,eax
 jb .capture
 shr eax,1
 mov ebx,eax
.capture:
 mov [reg_bar_grab379],ebx
 mov [reg_bar_owner379],ebp
 mov eax,[reg_bar_axis379]
 mov [reg_bar_drag_axis379],eax
 mov eax,[reg_bar_x379]
 cmp dword [reg_bar_axis379],2
 jae .origin
 mov eax,[reg_bar_y379]
.origin:
 mov [reg_bar_origin379],eax
 mov dword [reg_bar_last379],-3
 mov eax,[reg_bar_pointer379]
 call reg_bar_position379
 jmp .used
.previous:
 mov edx,-1
 jmp .send
.following:
 mov edx,-2
.send:
 mov ecx,[reg_bar_axis379]
 call reg_bar_send379
.used:
 popad
 stc
 ret

; EAX pointer position on the captured track. Use the same thumb size
; and travel as ed_scroll_geometry162, with rounding to the next unit.
reg_bar_position379:
 sub eax,[reg_bar_grab379]
 sub eax,14
 xor edx,edx
 test eax,eax
 jle .position
 mov ecx,[reg_bar_travel379]
 test ecx,ecx
 jz .position
 mov edx,[reg_bar_limit379]
 cmp eax,ecx
 jae .position
 imul eax,edx
 mov edx,ecx
 shr edx,1
 add eax,edx
 xor edx,edx
 div ecx
 mov edx,eax
.position:
 cmp edx,[reg_bar_last379]
 je .done
 mov [reg_bar_last379],edx
 mov ecx,[reg_bar_drag_axis379]
 call reg_bar_send379
.done:
 ret

reg_bar_send379:
 add ecx,36
 mov eax,2
 call panel_call159
 jmp panel_changed159

reg_bar_drag379:
 pushad
 mov eax,[reg_bar_owner379]
 test eax,eax
 jz .pass
 test dword [edi+12],1
 jz .release
 cmp eax,[wm_focus]
 jne .release
 call sh_visible
 jc .release
 mov ebp,eax
 mov eax,[gfx_cursor_x]
 sub eax,[edi+WM_X]
 cmp dword [reg_bar_drag_axis379],2
 jae .move
 mov eax,[gfx_cursor_y]
 sub eax,[edi+WM_Y]
.move:
 sub eax,[reg_bar_origin379]
 call reg_bar_position379
 jmp .used
.release:
 mov dword [reg_bar_owner379],0
 mov dword [wm_button],0
.used:
 popad
 stc
 ret
.pass:
 popad
 clc
 ret

align 4
reg_bar_axis379 dd 0
reg_bar_x379 dd 0
reg_bar_y379 dd 0
reg_bar_length379 dd 0
reg_bar_view379 dd 0
reg_bar_total379 dd 0
reg_bar_pos379 dd 0
reg_bar_mouse_x379 dd 0
reg_bar_mouse_y379 dd 0
reg_bar_pointer379 dd 0
reg_bar_owner379 dd 0
reg_bar_origin379 dd 0
reg_bar_grab379 dd 0
reg_bar_travel379 dd 0
reg_bar_limit379 dd 0
reg_bar_drag_axis379 dd 0
reg_bar_last379 dd 0
