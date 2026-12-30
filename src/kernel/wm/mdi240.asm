; The PE emits clipped, local RGB565 commands. The supervisor checks counts,
; text offsets and extents before the compositor sees this snapshot.
MDI_COUNT240 equ 804+2244
MDI_ITEMS240 equ MDI_COUNT240+8
MDI_TEXT240 equ MDI_ITEMS240+1792*12
mdi_draw240:
 pushad
 mov ebp,[edi+MDI_COUNT240]
 lea edi,[edi+MDI_ITEMS240]
 mov [mdi_base240],edi
.next:
 test ebp,ebp
 jz .done
 movzx eax,word [edi]
 movzx ebx,word [edi+2]
 movzx ecx,word [edi+4]
 movzx esi,word [edi+6]
 cmp byte [mdi_partial242],0
 je .whole242
 cmp eax,[mdi_r242]
 jae .advance
 cmp ebx,[mdi_b242]
 jae .advance
 lea edx,[eax+ecx]
 cmp edx,[mdi_l242]
 jbe .advance
 lea edx,[ebx+esi]
 cmp edx,[mdi_t242]
 jbe .advance
 ; Clip the Paint raster and plain fills to the damaged rectangle.
 cmp word [edi+10],3
 je .clip250
 cmp word [edi+10],0
 jne .whole242
.clip250:
 add ecx,eax
 add esi,ebx
 cmp eax,[mdi_l242]
 jae .t242
 mov eax,[mdi_l242]
.t242: cmp ebx,[mdi_t242]
 jae .r242
 mov ebx,[mdi_t242]
.r242: cmp ecx,[mdi_r242]
 jbe .b242
 mov ecx,[mdi_r242]
.b242: cmp esi,[mdi_b242]
 jbe .wh242
 mov esi,[mdi_b242]
.wh242: sub ecx,eax
 sub esi,ebx
.whole242:
 cmp word [edi+10],3
 je .pixels247
 movzx edx,word [edi+8]
 cmp word [edi+10],4
 jae .text
 call gfx_fillrect
 cmp word [edi+10],1
 je .raised
 cmp word [edi+10],2
 jne .advance
 call wm_sunken
 jmp .advance
.pixels247:
 ; The supervisor has copied the validated RGB565 surface into its own buffer.
 pushad
 mov ebp,esi
 mov esi,[mdi_base240]
 mov edx,[esi-MDI_ITEMS240+PN_AUTO]
 mov [mdi_stride247],edx
 mov esi,[esi-MDI_ITEMS240+PN_ADAPTER]
 test esi,esi
 jz .end247
 add ecx,eax
 cmp ecx,[gfx_width]
 jbe .width247
 mov ecx,[gfx_width]
.width247:
 sub ecx,eax
 jbe .end247
 imul eax,2
 mov edx,[gfx_pitch]
 mov edi,ebx
 imul edi,edx
 add edi,[gfx_base]
 add edi,eax
 mov edx,ebx
 imul edx,[mdi_stride247]
 lea esi,[esi+edx*2]
 add esi,eax
.row247:
 cmp ebx,[gfx_height]
 jae .end247
 test ebp,ebp
 jz .end247
 push ecx
 push esi
 push edi
 rep movsw
 pop edi
 pop esi
 pop ecx
 add edi,[gfx_pitch]
 add esi,[mdi_stride247]
 add esi,[mdi_stride247]
 inc ebx
 dec ebp
 jmp .row247
.end247:
 popad
 jmp .advance
.raised: call wm_bevel
 jmp .advance
.text:
 add ecx,eax
 movzx esi,word [edi+10]
 and esi,0x3fff
 add esi,[mdi_base240]
 add esi,MDI_TEXT240-MDI_ITEMS240-4
 ; Menu rows carry one extra pixel of vertical line spacing.
 cmp word [edi+6],17
 jne .code243
 call ui_arial_normal221
 jmp .advance
.code243:
 test word [edi+10],0x4000
 jz .legacy
 call mdi_code243
 jmp .advance
.legacy:
 test word [edi+10],0x8000
 jz .normal
 push dword [gfx_width]
 cmp ecx,[gfx_width]
 jae .bounded
 mov [gfx_width],ecx
.bounded:
 add ebx,4
 call gfx_textout
 pop dword [gfx_width]
 jmp .advance
.normal:
 call ui_menu_normal
.advance:
 add edi,12
 dec ebp
 jmp .next
.done: popad
 ret

; Preserve signed local coordinates during pointer capture.
mdi_pointer240:
 mov ecx,[gfx_cursor_y]
 sub ecx,[edi+WM_Y]
 shl ecx,16
 mov edx,[gfx_cursor_x]
 sub edx,[edi+WM_X]
 mov cx,dx
 mov edx,[timer_ticks]
 call panel_call159
 test eax,eax
 jz .done
 cmp dword [eax+PN_FOCUS],0
 je .notify
 mov [mdi_capture_id240],ebp
.notify:
 call panel_changed159
.done: ret

mdi_capture240:
 pushad
 mov eax,[mdi_capture_id240]
 test eax,eax
 jz .pass
 mov dword [mdi_capture_id240],0
 mov ebp,eax
 mov ebx,[edi+12]
 call sh_visible
 jc .reset
 cmp byte [sm_window_kind155+ebp-1],5
 je .capture382
 cmp byte [sm_window_kind155+ebp-1],17
 jb .reset
.capture382:
 mov eax,5
 cmp ebp,[wm_focus]
 jne .cancel242
 test ebx,1
 jz .up
 dec eax
 ; A captured left drag consumes the mouse packet before console_wheel153.
 ; Forward its wheel delta to DBIDE along with the updated pointer.
 test bh,bh
 jz .send
 cmp byte [sm_window_kind155+ebp-1],17
 jne .send
 pushad
 call mdi_pointer240
 popad
 movsx ecx,bh
 mov eax,6
 mov edx,0x53454c39
 call panel_call159
 call panel_changed159
 popad
 stc
 ret
.up: mov dword [wm_button],0
.send: call mdi_pointer240
 popad
 stc
 ret
.cancel242:
 mov dword [wm_button],0
 mov ecx,0x80008000
 xor edx,edx
 call panel_call159
 call panel_changed159
 popad
 stc
 ret
.reset: mov dword [wm_button],0
.pass: popad
 clc
 ret
mdi_base240 dd 0
mdi_stride247 dd 0
mdi_capture_id240 dd 0

; Activate the hit window on the first right-button edge, then forward
; the click when it has a hosted client.
; A signed x,y pair uses the same coordinate system as left-button events.
mdi_right241:
 pushad
 mov eax,[edi+12]
 and eax,2
 xchg eax,[mdi_right_state241]
 test eax,eax
 jnz .pass
 cmp dword [mdi_right_state241],0
 je .pass
 test dword [edi+12],1
 jnz .pass
 cmp dword [wm_button],0
 jne .pass
 cmp byte [sh_menu],0
 jne .pass
 cmp dword [wm_system_menu],0
 jne .pass
 cmp dword [app_menu_owner],0
 jne .pass
 cmp byte [console_menu],0
 jne .pass
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 cmp ebx,[comp_work_h352]
 jae .pass
 call wm_hit
 test eax,eax
 jz .pass
 cmp eax,[save_owner362]
 je .pass
 call sh_visible
 jc .pass
 cmp eax,[wm_focus]
 je .focused
 call wm_raise
 ; A change in stacking order needs a new desktop composition before
 ; publishing any client damage. The old focus and taskbar also change.
 mov byte [comp_dirty],1
.focused:
 call wm_click_reset
 cmp eax,4
 jb .pass
 cmp byte [sm_window_kind155+eax-1],5
 je .forward
 cmp byte [sm_window_kind155+eax-1],19
 je .forward
 cmp byte [sm_window_kind155+eax-1],HOSTWIN_KIND359
 jae .forward
 cmp byte [sm_window_kind155+eax-1],17
 jne .pass
.forward:
 mov ebp,eax
 mov ecx,[gfx_cursor_y]
 sub ecx,[edi+WM_Y]
 mov eax,2
 shl ecx,16
 mov edx,[gfx_cursor_x]
 sub edx,[edi+WM_X]
 mov cx,dx
 mov edx,-1
 call panel_call159
 call panel_changed159
 popad
 stc
 ret
.pass: popad
 clc
 ret
mdi_right_state241 dd 0
%include "mdi242.asm"
%include "popup383.asm"

; Fixed pitch for the gutter, caret, selections and text. EDI still points
; at the command. Clip both strikes to the same eight-pixel cell.
MDI_CODE_ATLAS243 equ 0x54619000
mdi_code243:
 pushad
 push dword [gfx_width]
 cmp ecx,[gfx_width]
 jae .next
 mov [gfx_width],ecx
.next:
 cmp eax,[gfx_width]
 jae .done
 movzx ecx,byte [esi]
 inc esi
 test ecx,ecx
 jz .done
 push esi
 push dword [gfx_width]
 lea esi,[eax+8]
 cmp esi,[gfx_width]
 jae .cell
 mov [gfx_width],esi
.cell:
 cmp byte [MDI_CODE_ATLAS243+95*257],1
 jne .fallback
 cmp ecx,32
 jb .fallback
 cmp ecx,126
 ja .fallback
 imul ecx,257
 lea ebp,[MDI_CODE_ATLAS243+ecx-32*257+1]
 mov ecx,16
 mov esi,16
 call gfx_alpha_mask
 test word [edi+10],0x8000
 jz .advance
 inc eax
 call gfx_alpha_mask
 dec eax
 jmp .advance
.fallback:
 mov [ed_char158],cl
 mov esi,ed_char158
 add ebx,4
 call gfx_textout
 test word [edi+10],0x8000
 jz .plain
 inc eax
 call gfx_textout
 dec eax
.plain:
 sub ebx,4
.advance:
 pop dword [gfx_width]
 pop esi
 add eax,8
 jmp .next
.done:
 pop dword [gfx_width]
 popad
 ret
