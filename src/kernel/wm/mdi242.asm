; Dirty rectangle / deferred DBF I/O for the two MDI clients.
; PN_AVAILABLE, PN_SELECTED hold local packed (x0,y0),(x1,y1) EXCLUSIVE.
; Zero extent means that the last event did not change the presentation.
mdi_changed242:
 pushad
 mov ecx,[eax+PN_ADAPTER]
 mov [mdi_limit242+ebp-1],cl
 mov ecx,[eax+PN_HELP]
 mov [mdi_work242+ebp-1],cl
 cmp dword [eax+PN_SELECTED],0
 je .done
 mov byte [comp_valid+ebp-1],0
 cmp ebp,[wm_focus]
 jne .full
 cmp byte [comp_dirty],0
 je .new
 cmp byte [comp_dirty],14
 jne .full
 cmp ebp,[mdi_owner242]
 jne .full
 jmp .union
.new:
 mov [mdi_owner242],ebp
 mov ebx,[comp_width259]
 mov [mdi_l242],ebx
 mov ebx,[comp_height259]
 mov [mdi_t242],ebx
 mov dword [mdi_r242],0
 mov dword [mdi_b242],0
.union:
 movzx ebx,word [eax+PN_AVAILABLE]
 cmp ebx,[mdi_l242]
 jae .top
 mov [mdi_l242],ebx
.top:
 movzx ebx,word [eax+PN_AVAILABLE+2]
 cmp ebx,[mdi_t242]
 jae .right
 mov [mdi_t242],ebx
.right:
 movzx ebx,word [eax+PN_SELECTED]
 cmp ebx,[mdi_r242]
 jbe .bottom
 mov [mdi_r242],ebx
.bottom:
 movzx ebx,word [eax+PN_SELECTED+2]
 cmp ebx,[mdi_b242]
 jbe .mark
 mov [mdi_b242],ebx
.mark:
 mov byte [comp_dirty],14
.done: popad
 ret
.full: mov byte [comp_dirty],1
 jmp .done

; Borrow the existing drag scratch surface only when it has no overlay
; or drag owner. Never draw directly to the hardware framebuffer.
mdi_fast242:
 pushad
 call ed_safe161
 jc .full
 cmp dword [ed_owner158],0
 jne .full
 mov ebp,[mdi_owner242]
 cmp ebp,[wm_focus]
 jne .full
 mov eax,ebp
 call sh_visible
 jc .full
 cmp byte [sm_window_kind155+ebp-1],5
 je .raster382
 cmp byte [sm_window_kind155+ebp-1],17
 jb .full
.raster382:
 mov eax,[edi+WM_X]
 mov ebx,[edi+WM_Y]
 cmp eax,[comp_width259]
 jae .full
 cmp ebx,[comp_work_h352]
 jae .full
 mov ecx,[edi+WM_W]
 mov edx,[edi+WM_H]
 cmp ecx,[comp_width259]
 ja .full
 cmp edx,[comp_height259]
 ja .full
 add ecx,eax
 add edx,ebx
 cmp ecx,[comp_width259]
 ja .full
 cmp edx,[comp_work_h352]
 ja .full
 mov ecx,[mdi_l242]
 mov edx,[mdi_t242]
 cmp ecx,4
 jb .full
 cmp edx,23
 jb .full
 cmp ecx,[mdi_r242]
 jae .full
 cmp edx,[mdi_b242]
 jae .full
 add ecx,eax
 add edx,ebx
 mov [exp_pub_x0238],ecx
 mov [comp_move_y0],edx
 mov ecx,[mdi_r242]
 mov edx,[mdi_b242]
 cmp ecx,[edi+WM_W]
 ja .full
 cmp edx,[edi+WM_H]
 ja .full
 add ecx,eax
 add edx,ebx
 mov [exp_pub_x1238],ecx
 mov [comp_move_y1],edx
 mov eax,1
 xor ecx,ecx
 xor edx,edx
 call panel_call159
 test eax,eax
 jz .full
 mov ecx,[edi+WM_W]
 mov edx,[edi+WM_H]
 mov [gfx_width],ecx
 mov [gfx_height],edx
 push eax
 mov eax,[comp_pitch259]
 mov [gfx_pitch],eax
 pop eax
 mov dword [gfx_base],COMP_MOVE_BG
 mov byte [sm_cache_valid157],0
 mov edi,eax
 mov byte [mdi_partial242],1
 call mdi_draw240
 mov byte [mdi_partial242],0
 call comp_target
 mov esi,[mdi_t242]
 imul esi,[comp_pitch259]
 mov eax,[mdi_l242]
 lea esi,[COMP_MOVE_BG+esi+eax*2]
 mov edi,[comp_move_y0]
 imul edi,[comp_pitch259]
 mov eax,[exp_pub_x0238]
 lea edi,[COMP_DESK+edi+eax*2]
 mov edx,[mdi_r242]
 sub edx,[mdi_l242]
 mov ebx,[mdi_b242]
 sub ebx,[mdi_t242]
 cld
.row:
 push esi
 push edi
 mov ecx,edx
 rep movsw
 pop edi
 pop esi
 add esi,[comp_pitch259]
 add edi,[comp_pitch259]
 dec ebx
 jnz .row
 call wm_cursor_update
 mov byte [comp_only_cursor],3
 call comp_publish
 inc dword [mdi_frames242]
 popad
 ret
.full: popad
 jmp wm_paint

; No button capture for menu or frame hover. Ignore unrelated mouse and key events.
mdi_hover242:
 pushad
 mov ebp,[wm_focus]
 cmp ebp,4
 jb .done
 cmp ebp,WM_MAX155
 ja .done
 cmp byte [sm_window_kind155+ebp-1],5
 je .hostwin357
 cmp byte [sm_window_kind155+ebp-1],HOSTWIN_KIND359
 jae .hostwin357
 test byte [mdi_work242+ebp-1],9
 jz .done
 jmp .hover_flags357
.hostwin357:
 cmp byte [sh_menu],0
 jne .done
 cmp dword [wm_system_menu],0
 jne .done
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call wm_hit
 cmp eax,ebp
 jne .done
 push edi
 call wm_get
 jc .host_bad357
 mov ebx,[gfx_cursor_y]
 sub ebx,[edi+WM_Y]
 pop edi
 cmp ebx,24
 jb .done
 jmp .hover_flags357
.host_bad357:
 pop edi
 jmp .done
.hover_flags357:
 test dword [edi+12],7
 jnz .done
 cmp dword [wm_button],0
 jne .done
 mov eax,ebp
 call sh_visible
 jc .done
 mov eax,4
 call mdi_pointer240
.done: popad
 ret

; Schedule cancellation after leaving a hosted window. The idle dispatcher,
; not the focus change itself, can safely call the application.
mdi_focus_leave359:
 push ebx
 mov ebx,[wm_focus]
 cmp ebx,eax
 je .done
 cmp ebx,4
 jb .done
 cmp ebx,WM_MAX155
 ja .done
 cmp byte [sm_window_kind155+ebx-1],5
 je .notify382
 cmp byte [sm_window_kind155+ebx-1],HOSTWIN_KIND359
 jb .done
.notify382:
 mov byte [mdi_blur359+ebx-1],1
.done: pop ebx
 ret

; One bounded step per desktop round, including minimized DBIDE windows.
mdi_service242:
 pushad
 call save_dialog_notify362
 mov ebp,[mdi_round242]
 mov edi,WM_MAX155-3
.next:
 inc ebp
 cmp ebp,WM_MAX155
 jbe .check
 mov ebp,4
.check:
 cmp byte [mdi_blur359+ebp-1],0
 jne .cancel_focus359
 test byte [mdi_work242+ebp-1],2
 jnz .found
 dec edi
 jnz .next
.done: popad
 ret
.found:
 mov [mdi_round242],ebp
 cmp byte [sm_window_kind155+ebp-1],17
 jb .stop
 cmp byte [sm_window_kind155+ebp-1],DISPLAY_KIND359
 jne .send_service359
 mov eax,[timer_ticks]
 sub eax,[mdi_clock359]
 cmp eax,4
 jb .done
 mov eax,[timer_ticks]
 mov [mdi_clock359],eax
.send_service359:
 mov eax,6
 xor ecx,ecx
 mov edx,0x53415645
 call panel_call159
 test eax,eax
 jz .stop
 call panel_changed159
 jmp .done
.cancel_focus359:
 mov [mdi_round242],ebp
 mov byte [mdi_blur359+ebp-1],0
 mov eax,5
 mov ecx,0x80008000
 xor edx,edx
 call panel_call159
 test eax,eax
 jz .done
 call panel_changed159
 jmp .done
.stop: mov byte [mdi_work242+ebp-1],0
 jmp .done

mdi_blur359 times WM_MAX155 db 0
mdi_clock359 dd 0
mdi_round242 dd 3
mdi_owner242 dd 0
mdi_frames242 dd 0
mdi_l242 dd 0
mdi_r242 dd 0
mdi_t242 dd 0
mdi_b242 dd 0
mdi_partial242 db 0
mdi_work242 times WM_MAX155 db 0
mdi_limit242 times WM_MAX155 db 0
