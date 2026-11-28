; Stage 27: trusted private dialog template, relative client coordinates.
; Records: id, kind (1 static, 2 button, 3 checkbox), x,y,w,h,text.
DL_SIZE equ 28
DL_COUNT equ 3
WM_COMMAND equ 0x111
; EAX,EBX absolute coordinates -> EAX control id or zero.
dlg_hit:
 pushad
 mov ecx,eax
 mov edx,ebx
 mov eax,2
 call wm_get
 jc .none
 sub ecx,[edi+WM_X]
 sub edx,[edi+WM_Y]
 mov esi,dlg_template
 mov ebp,DL_COUNT
.loop:
 cmp dword [esi+4],1
 je .next
 mov eax,ecx
 sub eax,[esi+8]
 cmp eax,[esi+16]
 jae .next
 mov eax,edx
 sub eax,[esi+12]
 cmp eax,[esi+20]
 jae .next
 mov eax,[esi]
 jmp .done
.next: add esi,DL_SIZE
 dec ebp
 jnz .loop
.none: xor eax,eax
.done: mov [esp+28],eax
 popad
 ret
; EAX control id; bounded FIFO of WM_COMMAND/id pairs, 7 usable slots.
dlg_post:
 pushad
 cmp eax,2
 je .valid
 cmp eax,3
 jne .bad
.valid:
 mov ebx,[dlg_head]
 lea ecx,[ebx+1]
 and ecx,7
 cmp ecx,[dlg_tail]
 je .bad
 mov dword [dlg_queue+ebx*8],WM_COMMAND
 mov [dlg_queue+ebx*8+4],eax
 mov [dlg_head],ecx
 popad
 clc
 ret
.bad: popad
 stc
 ret
; EAX=id, CF empty. Only boot/idle consumer, no IRQ producer.
dlg_pop:
 push ebx
 mov ebx,[dlg_tail]
 cmp ebx,[dlg_head]
 je .empty
 mov eax,[dlg_queue+ebx*8+4]
 inc ebx
 and ebx,7
 mov [dlg_tail],ebx
 pop ebx
 clc
 ret
.empty: pop ebx
 stc
 ret
dlg_dispatch:
 pushad
.next: call dlg_pop
 jc .done
 cmp eax,2
 jne .check
 inc dword [dlg_clicks]
 jmp .next
.check: xor byte [dlg_checked],1
 jmp .next
.done: popad
 ret
; Draw controls only on window 2, after its body, before higher Z-order.
dlg_draw:
 pushad
 mov eax,2
 call wm_get
 jc .done
 mov ebp,edi
 mov edi,dlg_template
.next:
%if STAGE >= 28
 ; Dedicated surface for each current control (16 KiB slot).
 push dword [gfx_base]
 push dword [gfx_pitch]
 push dword [gfx_width]
 push dword [gfx_height]
 mov eax,[edi]
 dec eax
 shl eax,14
 add eax,COMP_CTL
 mov [gfx_base],eax
 mov ecx,[edi+16]
 mov [gfx_width],ecx
 add ecx,ecx
 mov [gfx_pitch],ecx
 mov esi,[edi+20]
 mov [gfx_height],esi
 xor eax,eax
 xor ebx,ebx
 mov ecx,[gfx_width]
 mov dx,0xc618
 call gfx_fillrect
 call dlg_draw_control
 pop dword [gfx_height]
 pop dword [gfx_width]
 pop dword [gfx_pitch]
 pop dword [gfx_base]
 push ebp
 mov eax,[edi]
 dec eax
 shl eax,14
 add eax,COMP_CTL
 mov ecx,[edi+16]
 mov esi,[edi+20]
 mov ebx,[ebp+WM_Y]
 add ebx,[edi+12]
 push eax
 mov eax,[ebp+WM_X]
 add eax,[edi+8]
 pop ebp
 call gfx_bitblt
 pop ebp
%else
 mov eax,[ebp+WM_X]
 add eax,[edi+8]
 mov ebx,[ebp+WM_Y]
 add ebx,[edi+12]
 call dlg_draw_control
%endif
 add edi,DL_SIZE
 cmp edi,dlg_template_end
 jb .next
 cmp dword [dlg_clicks],0
 je .done
 mov eax,[ebp+WM_X]
 add eax,16
 mov ebx,[ebp+WM_Y]
 add ebx,150
%if STAGE >= 28
 push ebp
 mov ebp,COMP_CTL+0xc000
 mov ecx,120
 mov esi,9
 mov edi,dlg_clicked
 mov dx,0xc618
 call comp_label
 pop ebp
%else
 mov esi,dlg_clicked
 xor edx,edx
 call gfx_textout
%endif
.done: popad
 ret
dlg_draw_control:
 pushad
 cmp dword [edi+4],1
 je .text
%if STAGE >= 28
 cmp dword [edi+4],3
 je .checkbox
%endif
 mov ecx,[edi+16]
 mov esi,[edi+20]
 mov dx,0xc618
 call gfx_fillrect
%if STAGE >= 28
 call wm_bevel
%else
 mov dx,0x4208
 call gfx_rectangle
%endif
 add eax,6
 add ebx,6
 cmp dword [edi+4],3
 jne .text
 mov esi,dlg_unchecked
 cmp byte [dlg_checked],0
 je .label
 mov esi,dlg_checked_text
.label: xor edx,edx
 call gfx_textout
 add eax,18
%if STAGE >= 28
 jmp .text
.checkbox:
 ; White recessed checkbox square with a real raster checkmark.
 add eax,4
 add ebx,5
 mov ecx,13
 mov esi,13
 mov dx,0xffff
 call gfx_fillrect
 call wm_sunken
 cmp byte [dlg_checked],0
 je .checkbox_label
 push eax
 push ebx
 add eax,3
 add ebx,6
 lea ecx,[eax+2]
 lea esi,[ebx+2]
 xor edx,edx
 call gfx_line
 mov eax,ecx
 mov ebx,esi
 add ecx,5
 sub esi,5
 call gfx_line
 pop ebx
 pop eax
.checkbox_label:
 add eax,18
 add ebx,2
%endif
.text: mov esi,[edi+24]
 xor edx,edx
 call gfx_textout
 popad
 ret
align 4
dlg_template:
 dd 1,1,16,65,180,12,dlg_label
 dd 2,2,16,90,90,24,dlg_button
 dd 3,3,16,120,190,24,dlg_check
dlg_template_end:
dlg_label db 'SETTINGS',0
dlg_button db 'OK',0
dlg_check db 'ENABLE DESKTOP',0
dlg_unchecked db 'O',0
dlg_checked_text db 'X',0
dlg_clicked db 'BUTTON CLICKED!',0
dlg_head dd 0
dlg_tail dd 0
dlg_clicks dd 0
dlg_checked db 0
dlg_queue times 16 dd 0
