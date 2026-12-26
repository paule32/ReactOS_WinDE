; Move-only compositor. A full composition (at title capture or other UI
; change) records the stationary desktop once, immediately before drawing
; the focused window. No snapshots/copies of the moving window are needed:
; the existing packed Window Surface is the immutable source for a move.
; All routines preserve registers; idle context only.
comp_move_snapshot:
 pushad
 mov dword [comp_move_id],0
 mov eax,[wm_drag]
 test eax,eax
 jz .done
 cmp eax,[wm_focus]
 jne .done
 cmp byte [sh_menu],0
 jne .done
 cmp dword [wm_system_menu],0
 jne .done
 cmp byte [console_menu],0
 jne .done
 cmp dword [app_menu_owner],0
 jne .done
 call sh_visible
 jc .done
 mov [comp_move_id],eax
 mov eax,[edi+WM_X]
 mov [comp_move_rect],eax
 mov eax,[edi+WM_Y]
 mov [comp_move_rect+4],eax
 mov eax,[edi+WM_W]
 mov [comp_move_rect+8],eax
 mov eax,[edi+WM_H]
 mov [comp_move_rect+12],eax
 mov esi,COMP_DESK
 mov edi,COMP_MOVE_BG
 mov ecx,[comp_dwords259]
 imul ecx,[comp_work_h352]
 cld
 rep movsd
 inc dword [comp_move_snapshots]
.done: popad
 ret

 ; Restore only the exposed portion of the old rectangle. The new
 ; window blit overwrites the intersection, so skip that area entirely.
 ; EDI = moving window record. All coordinates clipped to the work area.
comp_move_restore:
 pushad
 mov dword [comp_move_restored_pixels152],0
 mov ebp,edi
 mov eax,[comp_move_rect]
 mov ebx,[comp_move_rect+4]
 cmp eax,[comp_width259]
 jae .done
 cmp ebx,[comp_work_h352]
 jae .done
 mov ecx,eax
 add ecx,[comp_move_rect+8]
 cmp ecx,[comp_width259]
 jbe .width
 mov ecx,[comp_width259]
.width:
 mov edx,ebx
 add edx,[comp_move_rect+12]
 cmp edx,[comp_work_h352]
 jbe .height
 mov edx,[comp_work_h352]
.height:
 cmp ecx,eax
 jbe .done
 cmp edx,ebx
 jbe .done
.row:
 cmp ebx,[ebp+WM_Y]
 jb .all
 mov esi,[ebp+WM_Y]
 add esi,[ebp+WM_H]
 cmp ebx,esi
 jae .all
 mov esi,[ebp+WM_X]
 cmp esi,ecx
 jae .all
 add esi,[ebp+WM_W]
 cmp esi,eax
 jbe .all
 ; There is an overlap: copy left and right exposed strips only.
 push ecx
 mov ecx,[ebp+WM_X]
 call comp_move_span152
 pop ecx
 push eax
 mov eax,esi
 call comp_move_span152
 pop eax
 jmp .next
.all:
 call comp_move_span152
.next:
 inc ebx
 cmp ebx,edx
 jb .row
.done:
 popad
 ret

; EAX x0, ECX exclusive x1, EBX y; source is stationary desktop.
comp_move_span152:
 pushad
 sub ecx,eax
 jbe .done
 add [comp_move_restored_pixels152],ecx
 imul ebx,[comp_pitch259]
 lea eax,[ebx+eax*2]
 lea esi,[COMP_MOVE_BG+eax]
 lea edi,[COMP_DESK+eax]
 cld
 rep movsw
.done:
 popad
 ret

; Move-only dirty event. Fallback to the complete composition if another
; action changed the focus, geometry or cached surface. The shadow buffer
; still contains the last displayed cursor and is compared for affected rows.
comp_move_paint:
 pushad
 mov eax,[comp_move_id]
 test eax,eax
 jz .full
 cmp eax,[wm_drag]
 jne .full
 cmp eax,[wm_focus]
 jne .full
 cmp byte [comp_valid+eax-1],1
 jne .full
 cmp eax,[comp_focus+eax*4-4]
 jne .full
 cmp byte [sh_menu],0
 jne .full
 cmp dword [wm_system_menu],0
 jne .full
 cmp byte [console_menu],0
 jne .full
 cmp dword [app_menu_owner],0
 jne .full
 call sh_visible
 jc .full
 mov ecx,[edi+WM_W]
 cmp ecx,[comp_move_rect+8]
 jne .full
 mov ecx,[edi+WM_H]
 cmp ecx,[comp_move_rect+12]
 jne .full
 call comp_target
 ; Damage band = union of old and new vertical extents.
 mov ebx,[comp_move_rect+4]
 mov ecx,[edi+WM_Y]
 cmp ebx,ecx
 jbe .ordered
 xchg ebx,ecx
.ordered:
 mov [comp_move_y0],ebx
 add ecx,[edi+WM_H]
 cmp ecx,[comp_work_h352]
 jbe .end_y
 mov ecx,[comp_work_h352]
.end_y: mov [comp_move_y1],ecx
 call comp_move_restore
 mov ebx,[edi+WM_X]
 mov [comp_move_rect],ebx
 mov ebx,[edi+WM_Y]
 mov [comp_move_rect+4],ebx
 call comp_window
 call wm_cursor_update
 mov byte [comp_only_cursor],2
 call comp_publish
 inc dword [comp_move_frames]
 popad
 ret
.full:
 popad
 jmp wm_paint
comp_move_id dd 0
comp_move_rect times 4 dd 0
comp_move_y0 dd 0
comp_move_y1 dd 0
comp_move_snapshots dd 0
comp_move_frames dd 0
comp_move_restored_pixels152 dd 0
