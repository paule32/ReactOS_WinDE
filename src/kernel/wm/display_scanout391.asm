; Native mode changes run on the supervisor stack. Prepare all backing pages
; before touching DISPI. Publish geometry only after the driver reads it back.
; cdecl prepare(width,height), or prepare(0,0) for an eligibility check.
ul_video_prepare391:
 pushfd
 cli
 pushad
 cmp dword [BI+BI_TARGET],BOOT_TARGET_DESKTOP
 jne .reject
 cmp byte [comp_ready],1
 jne .reject
 cmp dword [BI+BI_PITCH],1600
 jne .reject
 cmp dword [bochs256_id],0xb0c5
 jne .reject
 mov ebx,[BI+BI_FB]
 cmp ebx,0x80000000
 jb .reject
 cmp ebx,0xffc00000
 jae .reject
 test ebx,4095
 jnz .reject
 cmp ebx,[comp_hw_base]
 jne .reject
 cmp ebx,[bochs256_base]
 jne .reject
 mov eax,[esp+40]
 test eax,eax
 jz .ready
 cld
 mov esi,comp_surface_bytes260
 mov edi,comp_previous392
 mov ecx,COMP_LAYOUT_WORDS392
 rep movsd
 mov ecx,[esp+44]
 call comp_layout352
 jc .reject
 mov esi,comp_surface_bytes260
 mov edi,comp_next392
 mov ecx,COMP_LAYOUT_WORDS392
 rep movsd
 mov esi,comp_previous392
 mov edi,comp_surface_bytes260
 mov ecx,COMP_LAYOUT_WORDS392
 rep movsd

 mov ebp,[comp_next392]
 mov ecx,[comp_output_mapped391]
.more:
 cmp ecx,ebp
 jae .buffers
 lea eax,[ebx+ecx]
 mov edx,eax
 call map_page
 jc .undo_scanout
 add ecx,4096
 jmp .more
.buffers:
 mov [comp_output_mapped391],ecx
 mov edi,comp_regions353
.grow:
 mov esi,[edi+4]
 sub esi,comp_surface_bytes260
 cmp esi,COMP_LAYOUT_WORDS392*4
 jae .next
 mov eax,[comp_previous392+esi]
 mov ecx,[comp_next392+esi]
 sub ecx,eax
 jbe .next
 add eax,[edi]
 mov ebx,eax
 call comp_map_region353
 jc .undo_buffers
.next:
 add edi,8
 cmp edi,comp_region_boot353
 jb .grow
.ready:
 xor eax,eax
 jmp .return
.undo_buffers:
 mov ebp,comp_previous392
 mov edx,comp_next392
 call comp_trim_buffers392
 mov ecx,[comp_output_mapped391]
.undo_scanout:
 mov [comp_output_mapped391],ecx
 mov ecx,[comp_surface_bytes260]
 call comp_trim_scanout392
.reject:
 or eax,-1
.return:
 mov [esp+28],eax
 popad
 popfd
 ret

; Trim completed regions before EDI. EBP and EDX point to the retained
; and allocated layout, respectively. Fixed-size regions are untouched.
comp_trim_buffers392:
 pushad
.trim:
 cmp edi,comp_regions353
 jbe .done
 sub edi,8
 mov esi,[edi+4]
 sub esi,comp_surface_bytes260
 cmp esi,COMP_LAYOUT_WORDS392*4
 jae .trim
 mov ebx,[ebp+esi]
 mov ecx,[edx+esi]
 sub ecx,ebx
 jbe .trim
 add ebx,[edi]
 call comp_free_region353
 jmp .trim
.done:
 popad
 ret

; ECX is the page-aligned byte length to retain in the physical scanout.
comp_trim_scanout392:
 mov ebx,[BI+BI_FB]
.tail:
 cmp [comp_output_mapped391],ecx
 jbe .done
 sub dword [comp_output_mapped391],4096
 mov eax,[comp_output_mapped391]
 add eax,ebx
 call unmap_page
 jmp .tail
.done:
 ret

; cdecl bind(width,height) after verified DISPI set, or bind(0,0) on
; failure. A full composition runs when the supervisor returns to idle.
ul_video_bind391:
 pushfd
 cli
 pushad
 cld
 mov edi,comp_region_boot353
 mov ebp,comp_previous392
 mov edx,comp_next392
 cmp dword [esp+40],0
 je .abort
 xchg ebp,edx
 call comp_trim_buffers392
 mov esi,comp_next392
 mov edi,comp_surface_bytes260
 mov ecx,COMP_LAYOUT_WORDS392
 rep movsd
 mov eax,[comp_pitch259]
 mov [comp_hw_pitch],eax
 mov [gfx_pitch],eax
 mov eax,[comp_width259]
 mov [gfx_width],eax
 sub eax,800
 mov [desktop_dx392],eax
 add eax,SM155_TASK_END
 mov [sm_task_end392],eax
 mov eax,[comp_height259]
 mov [gfx_height],eax
 sub eax,600
 mov [desktop_dy392],eax
 call wm_relayout392
 mov byte [comp_first],0
 mov byte [comp_relayout392],1
 mov byte [comp_dirty],1
 jmp .trim
.abort:
 call comp_trim_buffers392
.trim:
 mov ecx,[comp_surface_bytes260]
 call comp_trim_scanout392
 popad
 popfd
 ret

wm_relayout392:
 xor eax,eax
 mov ecx,WM_MAX155/4
 mov edi,comp_valid
 rep stosd
 mov dword [wm_drag],0
 mov dword [wm_resize_id],0
 call wm_click_reset
 mov byte [desktop_icon_capture],0
 mov byte [console_scroll_capture],0
 mov byte [console_select_capture],0
 mov byte [sh_menu],0
 mov dword [wm_system_menu],0
 mov dword [console_menu],0
 mov dword [app_menu_owner],0
 mov byte [app_menu_cache161],0
 mov byte [app_menu_uncached161],0
 mov ebp,[popup_owner_slot383]
 test ebp,ebp
 jz .popups_done
 call popup_clear383
 mov byte [mdi_blur359+ebp-1],1
.popups_done:
 mov dword [popup_dirty_top383],-1
 mov dword [popup_dirty_bottom383],0

 mov eax,[comp_width259]
 dec eax
 cmp [gfx_cursor_x],eax
 jbe .cursor_y
 mov [gfx_cursor_x],eax
.cursor_y:
 mov eax,[comp_height259]
 dec eax
 cmp [gfx_cursor_y],eax
 jbe .windows
 mov [gfx_cursor_y],eax
.windows:
 ; Keep desktop shortcuts reachable after reducing the work area.
 mov edi,desk_positions237
 mov ecx,DESK_N237
 mov ebx,[comp_width259]
 sub ebx,DESK_W237
 mov edx,[comp_work_h352]
 sub edx,DESK_H237
.icons:
 cmp [edi],ebx
 jbe .icon_y
 mov [edi],ebx
.icon_y:
 cmp [edi+4],edx
 jbe .next_icon
 mov [edi+4],edx
.next_icon:
 add edi,8
 loop .icons
 mov eax,1
.next:
 call wm_get
 jc .advance
 call wm_is_maximized
 jnc .normal
 push edi
 mov ebx,eax
 dec ebx
 shl ebx,4
 lea edi,[wm_restore_rects+ebx]
 call wm_fit_rect392
 pop edi
 mov dword [edi+WM_X],0
 mov dword [edi+WM_Y],0
 mov ebx,[comp_width259]
 mov [edi+WM_W],ebx
 mov ebx,[comp_work_h352]
 mov [edi+WM_H],ebx
 jmp .advance
.normal:
 call wm_fit_rect392
.advance:
 inc eax
 cmp eax,WM_MAX155
 jbe .next
 ret

; Keep ordinary window dimensions when they fit, moving the title and
; client back into view if the work area shrinks.
wm_fit_rect392:
 mov ebx,[comp_width259]
 cmp [edi+WM_W],ebx
 jbe .width
 mov [edi+WM_W],ebx
.width:
 sub ebx,[edi+WM_W]
 cmp [edi+WM_X],ebx
 jbe .y
 mov [edi+WM_X],ebx
.y:
 mov ebx,[comp_work_h352]
 cmp [edi+WM_H],ebx
 jbe .height
 mov [edi+WM_H],ebx
.height:
 sub ebx,[edi+WM_H]
 cmp [edi+WM_Y],ebx
 jbe .done
 mov [edi+WM_Y],ebx
.done:
 ret

COMP_LAYOUT_WORDS392 equ (comp_hw_base-comp_surface_bytes260)/4
align 4
comp_previous392 times COMP_LAYOUT_WORDS392 dd 0
comp_next392 times COMP_LAYOUT_WORDS392 dd 0
comp_output_mapped391 dd (800*600*2+4095)&0xfffff000
comp_relayout392 db 0
