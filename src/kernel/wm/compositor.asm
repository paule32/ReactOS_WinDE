; Supervisor-only surfaces: 4 MiB through Stage 29; extended at Stage 30.
; All operations from idle/boot, never interrupt context.
WIN95_DESKTOP equ 0x0410 ; #008080
WIN95_FACE equ 0xc618    ; #C0C0C0
WIN95_LIGHT equ 0xdefb   ; #DFDFDF
WIN95_HIGHLIGHT equ 0xffff
WIN95_SHADOW equ 0x8410  ; #808080
WIN95_DARK equ 0x0000
WIN95_ACTIVE_TITLE equ 0x0010 ; #000080
COMP_BASE equ 0x54000000
COMP_DESK equ 0x59000000
COMP_SHADOW equ 0x5a000000
COMP_WIN2 equ COMP_BASE+0x280000 ; legacy Stage 28/29 second window
COMP_BIG_BYTES equ 0x500000
COMP_CON_STATE equ COMP_BASE+0x600000
COMP_CON_VIEW equ COMP_CON_STATE+0x10000
COMP_CLIPBOARD equ COMP_CON_VIEW+0x2000 ; guest clipboard (length + bounded ASCII text)
COMP_CON_CELLS equ COMP_BASE+0x615000 ; 64 rows * 128 VGA-like words (16 KiB)
COMP_PING_IMAGE equ COMP_BASE+0x620000 ; 8 KiB trusted PE32 image
COMP_UI_ATLAS equ COMP_BASE+0x722000 ; 3 cached Microsoft Sans Serif styles + ready flag
COMP_ARIAL221 equ COMP_BASE+0x835000 ; dedicated 3-style Arial atlas
COMP_EXT_BYTES equ 0x847000
; Fixed legacy reservation also anchors the separate retro surfaces.
COMP_BOOT_FB equ COMP_BASE+COMP_EXT_BYTES
COMP_BOOT_END equ COMP_BOOT_FB+0x100000

; Stage 30 reserves six independent 4 MiB virtual slots. Only the pages
; required by the active geometry (or the small-cache minimum) are mapped.
COMP353_FRAME_CAP equ 0x400000
COMP353_TITLE_CAP equ 0x12000 ; 1920*19*2, page-rounded
COMP353_BAR_CAP equ 0x20000   ; 1920*34*2, page-rounded
COMP353_EXTRA_MIN equ 0x100000 ; four 256 KiB generic-window caches
COMP353_BOOT equ 0x57800000
COMP_CTL equ COMP_BASE+0x300000
%if STAGE >= 30
COMP_WIN1 equ 0x55400000
COMP_BIG_WIN2 equ 0x55800000
COMP_WIN3 equ 0x55c00000
COMP_EXTRA155 equ 0x56000000
COMP_MOVE_BG equ 0x57400000
COMP_TITLE1 equ 0x57c00000
COMP_TITLE2 equ 0x57c12000
COMP_BAR equ 0x57c24000
%else
COMP_WIN1 equ COMP_BASE+0x200000
COMP_BIG_WIN2 equ COMP_BASE+0x400000
COMP_WIN3 equ COMP_BASE+0x500000
COMP_MOVE_BG equ COMP_BASE+0x622000
COMP_EXTRA155 equ COMP_BASE+0x735000
COMP_TITLE1 equ COMP_CTL+0x10000
COMP_TITLE2 equ COMP_CTL+0x18000
COMP_BAR equ COMP_CTL+0x30000
%endif
; All current UI elements get distinct packed RGB565 surfaces.
COMP_TASK3 equ COMP_CTL+0x28000
COMP_CLOSE1 equ COMP_CTL+0x20000 ; 4 KiB each
COMP_CLOSE2 equ COMP_CTL+0x21000
COMP_LABEL1 equ COMP_CTL+0x22000
COMP_LABEL2 equ COMP_CTL+0x23000
COMP_MIN1 equ COMP_CTL+0x24000
COMP_MIN2 equ COMP_CTL+0x25000
COMP_MAX1 equ COMP_CTL+0x26000
COMP_MAX2 equ COMP_CTL+0x27000
COMP_MENU equ COMP_CTL+0x60000 ; 64 KiB
COMP_START equ COMP_CTL+0x48000
COMP_TASK1 equ COMP_CTL+0x49000 ; 8 KiB
COMP_TASK2 equ COMP_CTL+0x4b000
COMP_STATUS equ COMP_CTL+0x4d000
COMP_BRAND equ COMP_CTL+0x4e000
COMP_MENU_LABEL1 equ COMP_CTL+0x4f000
COMP_MENU_LABEL2 equ COMP_CTL+0x50000
COMP_MENU_LABEL3 equ COMP_CTL+0x51000
COMP_CURSOR_ROW equ COMP_CTL+0x52000
COMP_MENU_STRIP equ COMP_CTL+0x53000
COMP_MENU_TEXT equ COMP_CTL+0x55000
COMP_ICON16_157 equ COMP_CTL+0x2a000 ; 18*16*16*2 = 9216
COMP_ICON32_157 equ COMP_CTL+0x56000 ; 18*32*32*2 = 36864
COMP_ICONS_READY157 equ COMP_CTL+0x5f000
COMP_BRAND157 equ COMP_MENU_STRIP ; 24*240 coverage bytes, Stage 30 only
COMP_BRAND_READY157 equ COMP_BRAND157+5760
COMP_MENU_BUTTON1 equ COMP_CTL+0x70000
COMP_MENU_BUTTON2 equ COMP_CTL+0x73000
COMP_MENU_BUTTON3 equ COMP_CTL+0x76000
COMP_FONT_PREVIEW equ COMP_CTL+0x80000 ; 256 KiB, cached font preview
COMP_FONT_STAGING equ COMP_CTL+0xc0000 ; 256 KiB, candidate preview
COMP_BYTES equ 0x400000

; EAX width, ECX height; all registers preserved, CF on rejection.
; Compute the backing sizes before publishing any geometry. The caller
; owns the layout until teardown and cannot resize existing mappings here.
comp_layout352:
 pushad
 cmp eax,800
 jb .bad
%if STAGE >= 30
 cmp eax,1920
 ja .bad
 cmp ecx,1080
 ja .bad
%else
 cmp eax,862
 ja .bad
%endif
 test eax,1                 ; row publisher copies whole DWORDs
 jnz .bad
 cmp ecx,600
 jb .bad
 mov esi,eax
 mov edx,2
 call video260_surface_size
 jc .bad
%if STAGE >= 30
 cmp edx,COMP353_FRAME_CAP
 ja .bad
 ; Width <= 1920 bounds these products, including the rounding addition.
 imul ebx,eax,19
 add ebx,4095
 and ebx,0xfffff000
 cmp ebx,COMP353_TITLE_CAP
 ja .bad
 imul ebp,eax,34
 add ebp,4095
 and ebp,0xfffff000
 cmp ebp,COMP353_BAR_CAP
 ja .bad
 cmp eax,4096               ; existing cursor overlay scanline
 ja .bad
 mov [comp_title_bytes353],ebx
 mov [comp_bar_bytes353],ebp
 mov ebx,COMP353_EXTRA_MIN
 cmp edx,ebx
 jbe .extra
 mov ebx,edx
.extra:
 mov [comp_extra_bytes353],ebx
%else
 cmp edx,0x100000
 ja .bad
%endif
 mov edi,eax
 imul edi,ecx
 mov [comp_width259],esi
 mov [comp_height259],ecx
 mov [comp_pitch259],eax
 shr eax,2
 mov [comp_dwords259],eax
 mov [comp_visible_bytes352],edi
 mov [comp_surface_bytes260],edx
%if STAGE >= 30
 add edx,COMP353_BOOT
 mov [comp_boot_end352],edx
%endif
 sub ecx,34
 mov [comp_work_h352],ecx
 sub ecx,21
 mov [comp_max_y352],ecx
 sub esi,21
 mov [comp_max_x352],esi
 popad
 clc
 ret
.bad:
 popad
 stc
 ret

comp_init:
 pushfd
 cli
 pushad
 ; The current BIOS binding and remaining fixed UI paths still require
 ; 800x600. Do not treat successful layout planning as hardware support.
 mov eax,[gfx_width]
 cmp eax,800
 jne .bad
 mov ecx,[gfx_height]
 cmp ecx,600
 jne .bad
 cmp dword [gfx_pitch],1600
 jb .bad
 call comp_layout352
 jc .bad
%if STAGE >= 30
 call comp_map_graphics353
 jc .bad
%else
 mov ebx,COMP_DESK
 mov ecx,[comp_surface_bytes260]
 call comp_map_region353
 jc .bad
 mov ebx,COMP_SHADOW
 call comp_map_region353
 jc .desk_failed
 mov ebx,COMP_WIN1
 mov ecx,COMP_BASE+COMP_BYTES-COMP_WIN1
 call comp_map_region353
 jc .shadow_failed
%endif
 mov eax,[gfx_base]
 mov [comp_hw_base],eax
 mov eax,[gfx_pitch]
 mov [comp_hw_pitch],eax
%if STAGE >= 30
 call comp_boot_begin
%endif
 mov byte [comp_ready],1
 mov esi,comp_ok
 call debug_string
 popad
 popfd
 clc
 ret
%if STAGE >= 30
%else
.shadow_failed:
 mov ebx,COMP_SHADOW
 mov ecx,[comp_surface_bytes260]
 call comp_free_region353
.desk_failed:
 mov ebx,COMP_DESK
 mov ecx,[comp_surface_bytes260]
 call comp_free_region353
%endif
.bad:
 mov esi,comp_error
 call debug_string
 popad
 popfd
 stc
 ret

; EBX = base, ECX = page-rounded length. Roll back only pages this
; call mapped. A failed map never removes a pre-existing mapping.
comp_map_region353:
 pushad
 mov esi,ebx
.loop:
 call alloc_page
 jc .rollback
 mov edx,eax
 mov eax,esi
 call map_page
 jc .failed_page
 add esi,4096
 sub ecx,4096
 jnz .loop
 popad
 clc
 ret
.failed_page:
 mov eax,edx
 call free_page
.rollback:
 cmp esi,ebx
 je .failed
 sub esi,4096
 mov eax,esi
 call unmap_page
 jc .rollback
 mov eax,edx
 call free_page
 jmp .rollback
.failed:
 popad
 stc
 ret

; EBX = base, ECX = page-rounded length. Preserve all registers.
comp_free_region353:
 pushad
 mov esi,ebx
 mov ebp,ecx
.loop:
 test ebp,ebp
 jz .done
 mov eax,esi
 call unmap_page
 jc .next
 mov eax,edx
 call free_page
.next:
 add esi,4096
 sub ebp,4096
 jmp .loop
.done:
 popad
 ret

%if STAGE >= 30
; Map the persistent regions followed by the temporary boot buffer.
; Reverse only the completed rows on failure (the current row cleans itself).
comp_map_graphics353:
 pushad
 mov edi,comp_regions353
.loop:
 mov ebx,[edi]
 mov ecx,[edi+4]
 mov ecx,[ecx]
 call comp_map_region353
 jc .rollback
 add edi,8
 cmp edi,comp_regions_end353
 jb .loop
 popad
 clc
 ret
.rollback:
 cmp edi,comp_regions353
 je .bad
 sub edi,8
 call comp_free_entry353
 jmp .rollback
.bad:
 popad
 stc
 ret

; Environment teardown after first frame. Boot owns its own release path.
comp_release_graphics353:
 pushad
 mov edi,comp_regions353
.loop:
 call comp_free_entry353
 add edi,8
 cmp edi,comp_region_boot353
 jb .loop
 popad
 ret

comp_free_entry353:
 mov ebx,[edi]
 mov ecx,[edi+4]
 mov ecx,[ecx]
 jmp comp_free_region353

align 4
comp_regions353:
 dd COMP_DESK,comp_surface_bytes260
 dd COMP_SHADOW,comp_surface_bytes260
 dd COMP_CTL,comp_ctl_bytes353
 dd COMP_CON_STATE,comp_console_bytes353
 dd COMP_UI_ATLAS,comp_ui_atlas_bytes353
 dd COMP_ARIAL221,comp_arial_bytes353
 dd COMP_WIN1,comp_surface_bytes260
 dd COMP_BIG_WIN2,comp_surface_bytes260
 dd COMP_WIN3,comp_surface_bytes260
 dd COMP_MOVE_BG,comp_surface_bytes260
 dd COMP_EXTRA155,comp_extra_bytes353
 dd COMP_TITLE1,comp_title_bytes353
 dd COMP_TITLE2,comp_title_bytes353
 dd COMP_BAR,comp_bar_bytes353
comp_region_boot353:
 dd COMP353_BOOT,comp_surface_bytes260
comp_regions_end353:
comp_ctl_bytes353 dd 0x100000
comp_console_bytes353 dd 0x22000
comp_ui_atlas_bytes353 dd 0x13000
comp_arial_bytes353 dd 0x12000
%endif

; Set drawing target to desktop composition buffer.
comp_target:
 mov dword [gfx_base],COMP_DESK
 push eax
 mov eax,[comp_pitch259]
 mov [gfx_pitch],eax
 mov eax,[comp_width259]
 mov [gfx_width],eax
 mov eax,[comp_height259]
 mov [gfx_height],eax
 pop eax
 ret
; EAX handle. Rebuild window surface only when its visual state changes.
comp_window:
 pushad
 call sh_visible
 jc .done
 mov ebp,eax
 mov ebx,COMP_WIN1
 cmp eax,1
 je .buffer
%if STAGE >= 30
 mov ebx,COMP_BIG_WIN2
 cmp eax,2
 je .buffer
 mov ebx,COMP_WIN3
 cmp eax,3
 je .buffer
 ; Four 256 KiB packed caches share the first MiB. A larger window
 ; borrows the entire slot and invalidates their owners.
 mov ebx,COMP_EXTRA155
 mov [comp_extra_owner155],eax
 mov ecx,[edi+WM_W]
 imul ecx,[edi+WM_H]
 cmp ecx,0x20000
 ja .large157
 mov ecx,[comp_extra_large157]
 test ecx,ecx
 jz .small157
 mov byte [comp_valid+ecx-1],0
 mov dword [comp_extra_large157],0
.small157:
 mov ecx,eax
 sub ecx,4
 and ecx,3
 mov edx,[comp_extra_slots157+ecx*4]
 cmp edx,eax
 je .slot157
 test edx,edx
 jz .assign157
 mov byte [comp_valid+edx-1],0
.assign157:
 mov [comp_extra_slots157+ecx*4],eax
 mov byte [comp_valid+eax-1],0
.slot157:
 shl ecx,18
 add ebx,ecx
 jmp .buffer
.large157:
 cmp eax,[comp_extra_large157]
 je .buffer
 push ecx
 push edx
 xor ecx,ecx
.evict238:
 mov edx,[comp_extra_slots157+ecx*4]
 test edx,edx
 jz .next238
 mov byte [comp_valid+edx-1],0
.next238:
 inc ecx
 cmp ecx,4
 jb .evict238
 mov edx,[comp_extra_large157]
 test edx,edx
 jz .evicted238
 mov byte [comp_valid+edx-1],0
.evicted238:
 pop edx
 pop ecx
 mov dword [comp_extra_slots157],0
 mov dword [comp_extra_slots157+4],0
 mov dword [comp_extra_slots157+8],0
 mov dword [comp_extra_slots157+12],0
 mov [comp_extra_large157],eax
%else
 mov ebx,COMP_WIN2
%endif
.buffer:
 mov ecx,[wm_focus]
 cmp ecx,ebp
 je .focused157
 cmp [comp_focus+ebp*4-4],ebp
 je .render
 jmp .focus_ok157
.focused157:
 cmp [comp_focus+ebp*4-4],ebp
 jne .render
.focus_ok157:
 cmp byte [comp_valid+ebp-1],0
 je .render
 cmp ebp,2
 jne .copy
 mov ecx,[dlg_clicks]
 cmp ecx,[comp_clicks]
 jne .render
 mov cl,[dlg_checked]
 cmp cl,[comp_checked]
 je .copy
.render:
 mov ecx,[wm_focus]
 mov [comp_focus+ebp*4-4],ecx
 cmp ebp,2
 jne .local
 mov ecx,[dlg_clicks]
 mov [comp_clicks],ecx
 mov cl,[dlg_checked]
 mov [comp_checked],cl
.local:
 ; Save position; render existing primitives in local coordinates.
 push dword [edi+WM_X]
 push dword [edi+WM_Y]
 mov dword [edi+WM_X],0
 mov dword [edi+WM_Y],0
 mov [gfx_base],ebx
 mov ecx,[edi+WM_W]
 mov [gfx_width],ecx
 add ecx,ecx
 mov [gfx_pitch],ecx
 mov ecx,[edi+WM_H]
 mov [gfx_height],ecx
 mov eax,ebp
 call wm_draw_one
 inc dword [comp_render_count]
 pop dword [edi+WM_Y]
 pop dword [edi+WM_X]
 mov byte [comp_valid+ebp-1],1
 call comp_target
.copy:
 mov eax,[edi+WM_X]
 mov ecx,[edi+WM_W]
 mov esi,[edi+WM_H]
 mov ebp,ebx
 mov ebx,[edi+WM_Y]
 call comp_window_blit
.done:
 popad
 ret
; Clip right/bottom while retaining the original packed source stride.
; EAX x, EBX y, ECX source width, ESI source height, EBP source.
comp_window_blit:
 pushad
 cmp eax,[comp_width259]
 jae .done
 cmp ebx,[comp_work_h352]
 jae .done
 mov edx,ecx
 add edx,edx
 mov edi,[comp_width259]
 sub edi,eax
 cmp ecx,edi
 jbe .width
 mov ecx,edi
.width:
 mov edi,[comp_work_h352]
 sub edi,ebx
 cmp esi,edi
 jbe .height
 mov esi,edi
.height:
 test ecx,ecx
 jz .done
 test esi,esi
 jz .done
 call gfx_address
 jc .done
 mov ebx,esi
 mov esi,ebp
 cld
.row:
 push esi
 push edi
 push ecx
 shr ecx,1
 rep movsd
 pop ecx
 test ecx,1
 jz .even157
 movsw
.even157:
 pop edi
 pop esi
 add esi,edx
 add edi,[gfx_pitch]
 dec ebx
 jnz .row
.done:
 popad
 ret
 ; Shadow contains the last displayed image INCLUDING cursor. Compose the
; new masked cursor into a scratch scanline before any hardware write.
; Cursor-only path visits only old/new cursor rows, not the whole desktop.
comp_present_cursor:
 mov byte [comp_only_cursor],1
 jmp comp_publish

comp_present:
 mov byte [comp_only_cursor],0

comp_publish:
 pushad
%if STAGE >= 30
 mov eax,[timer_ticks]
 mov [video292_start],eax
%endif
%if STAGE >= 30
 call gfx_cursor_origin
%endif
 mov eax,[comp_hw_base]
 mov [gfx_base],eax
 mov eax,[comp_hw_pitch]
 mov [gfx_pitch],eax
 mov esi,COMP_DESK
 mov ebx,COMP_SHADOW
 mov ebp,[comp_hw_base]
 xor edx,edx
 mov dword [comp_changed],0
%ifdef SHELL54
 mov dword [comp_min280],-1
 mov dword [comp_max280],0
%endif
%if STAGE >= 30
 mov dword [comp_written_bytes152],0
%endif
 cld
.row:
 cmp byte [comp_only_cursor],0
 je .consider
%ifdef SHELL54
 cmp edx,[popup_dirty_top383]
 jb .base_dirty383
 cmp edx,[popup_dirty_bottom383]
 jb .consider
.base_dirty383:
%endif
%if STAGE >= 30
 cmp byte [comp_only_cursor],2
 jb .cursor_rows
 cmp edx,[comp_move_y0]
 jb .cursor_rows
 cmp edx,[comp_move_y1]
 jb .consider
.cursor_rows:
%endif
 mov eax,edx
 sub eax,[gfx_cursor_draw_y]
%if STAGE >= 30
 cmp eax,[gfx_cursor_draw_h]
%else
 cmp eax,CUR_H
%endif
 jb .consider
 mov eax,edx
%if STAGE >= 30
 sub eax,[gfx_cursor_origin_y]
 cmp eax,[gfx_cursor_origin_h]
%else
 sub eax,[gfx_cursor_y]
 cmp eax,CUR_H
%endif
 jae .next
.consider:
 push esi
%ifdef SHELL54
 call desk_row237
 call popup_scanline383
 cmp esi,COMP_CURSOR_ROW
 jne .normal_row237
 ; ESI points at the scratch row with the desktop overlays.
 mov eax,edx
 sub eax,[gfx_cursor_origin_y]
 cmp eax,[gfx_cursor_origin_h]
 jae .compare
 mov edi,COMP_CURSOR_ROW
 call gfx_cursor_overlay_row
 mov esi,COMP_CURSOR_ROW
 jmp .compare
.normal_row237:
%endif
 mov eax,edx
%if STAGE >= 30
 sub eax,[gfx_cursor_origin_y]
 cmp eax,[gfx_cursor_origin_h]
%else
 sub eax,[gfx_cursor_y]
 cmp eax,CUR_H
%endif
 jae .compare
 ; Copy clean row, then apply black shape and colored interior.
 push eax
 mov edi,COMP_CURSOR_ROW
 mov ecx,[comp_dwords259]
 rep movsd
 pop eax
%if STAGE >= 30
 mov edi,COMP_CURSOR_ROW
 call gfx_cursor_overlay_row
%else
 movzx ecx,word [gfx_cursor_outline+eax*2]
 movzx eax,word [gfx_cursor_mask+eax*2]
 mov esi,[gfx_cursor_x]
 lea edi,[COMP_CURSOR_ROW+esi*2]
 mov esi,CUR_W
.mask:
 test ecx,16384
 jz .transparent
 mov word [edi],0
 test eax,16384
 jz .transparent
 mov word [edi],CUR_COLOR
.transparent:
 shl ecx,1
 shl eax,1
 add edi,2
 dec esi
 jnz .mask
%endif
 mov esi,COMP_CURSOR_ROW
.compare:
%ifdef SHELL54
 cmp dword [comp_output_width391],800
 jne .scaled391
%endif
 cmp byte [comp_first],0
 je .copy
%ifdef SHELL54
 cmp byte [comp_only_cursor],3
 jne .normal_compare238
 cmp edx,[popup_dirty_top383]
 jb .client_span383
 cmp edx,[popup_dirty_bottom383]
 jb .normal_compare238
.client_span383:
 mov eax,edx
 sub eax,[gfx_cursor_draw_y]
 cmp eax,[gfx_cursor_draw_h]
 jb .normal_compare238
 mov eax,edx
 sub eax,[gfx_cursor_origin_y]
 cmp eax,[gfx_cursor_origin_h]
 jb .normal_compare238
 ; Compare only the dirty horizontal span, excluding the other pane.
 mov eax,[exp_pub_x0238]
 mov ecx,[exp_pub_x1238]
 sub ecx,eax
 jbe .row_done
 push esi
 lea esi,[esi+eax*2]
 lea edi,[ebx+eax*2]
 repe cmpsw
 pop esi
 je .row_done
 ; Find the exact changed word span inside that pane.
 mov eax,[exp_pub_x1238]
 sub eax,ecx
 dec eax
 mov edi,[exp_pub_x1238]
 dec edi
 push edx
.last238:
 cmp edi,eax
 jbe .span238
 mov dx,[esi+edi*2]
 cmp dx,[ebx+edi*2]
 jne .span238
 dec edi
 jmp .last238
.span238:
 pop edx
 sub edi,eax
 inc edi
 mov ecx,edi
 inc dword [comp_changed]
%ifdef SHELL54
 call comp_mark280
%endif
 lea edi,[ecx*2]
 add [comp_written_bytes152],edi
 push esi
 lea esi,[esi+eax*2]
 lea edi,[ebp+eax*2]
 push esi
 push ecx
 push edx
 mov edx,1
 call video260_convert_row
 pop edx
 pop ecx
 pop esi
 lea edi,[ebx+eax*2]
 rep movsw
 pop esi
 jmp .row_done
.normal_compare238:
%endif
 push esi
 mov edi,ebx
 mov ecx,[comp_dwords259]
 repe cmpsd
 pop esi
 je .row_done
%if STAGE >= 30
 ; Compare the clean/cursor-composed row once, then publish only the
 ; changed DWORD span. Unchanged left/right pixels never hit the LFB.
 ; REPE stopped at the first mismatch: index = row DWORDs - 1 - ECX.
 neg ecx
 add ecx,[comp_dwords259]
 dec ecx
 push eax
 mov eax,[comp_dwords259]
 dec eax
.last_difference152:
 cmp eax,ecx
 jbe .span152
 mov edi,[esi+eax*4]
 cmp edi,[ebx+eax*4]
 jne .span152
 dec eax
 jmp .last_difference152
.span152:
 sub eax,ecx
 inc eax
 inc dword [comp_changed]
%ifdef SHELL54
 call comp_mark280
%endif
 lea edi,[eax*4]
 add [comp_written_bytes152],edi
 push esi
 lea esi,[esi+ecx*4]
 lea edi,[ebp+ecx*4]
 push esi
 push ecx
 lea ecx,[eax*2]
 push edx
 mov edx,1
 call video260_convert_row
 pop edx
 pop ecx
 pop esi
 lea edi,[ebx+ecx*4]
 mov ecx,eax
 rep movsd
 pop esi
 pop eax
 jmp .row_done
%endif
%ifdef SHELL54
.scaled391:
 cmp byte [comp_first],0
 je .write_scaled391
 push esi
 mov edi,ebx
 mov ecx,[comp_dwords259]
 repe cmpsd
 pop esi
 je .row_done
.write_scaled391:
 inc dword [comp_changed]
 call comp_scale_row391
 mov edi,ebx
 mov ecx,[comp_dwords259]
 rep movsd
 jmp .row_done
%endif

.copy:
 inc dword [comp_changed]
%ifdef SHELL54
 call comp_mark280
%endif
%if STAGE >= 30
 push eax
 mov eax,[comp_pitch259]
 add [comp_written_bytes152],eax
 pop eax
%endif
 push esi
 mov edi,ebp
 mov ecx,[comp_width259]
 push edx
 mov edx,1 ; active scanout remains RGB565
 call video260_convert_row
 pop edx
 pop esi
 mov edi,ebx
 mov ecx,[comp_dwords259]
 rep movsd
.row_done:
 pop esi
.next:
 add esi,[comp_pitch259]
 add ebx,[comp_pitch259]
 add ebp,[comp_hw_pitch]
 inc edx
 cmp edx,[comp_height259]
 jb .row
%if STAGE >= 30
 mov eax,[gfx_cursor_origin_x]
 mov [gfx_cursor_draw_x],eax
 mov eax,[gfx_cursor_origin_h]
 mov [gfx_cursor_draw_h],eax
 mov eax,[gfx_cursor_origin_y]
%else
 mov eax,[gfx_cursor_x]
 mov [gfx_cursor_draw_x],eax
 mov eax,[gfx_cursor_y]
%endif
 mov [gfx_cursor_draw_y],eax
 mov byte [gfx_cursor_visible],0 ; legacy save/restore no longer owns screen
 mov byte [comp_first],1
%ifdef SHELL54
 mov dword [popup_dirty_top383],-1
 mov dword [popup_dirty_bottom383],0
 call comp_notify280
%endif
%if STAGE >= 30
 call video292_record
%endif
 popad
 ret
; Raised classic 2-pixel bevel: EAX x, EBX y, ECX w, ESI h.
; Caller supplies dimensions >= 4; drawing clipped by existing primitives.
wm_bevel:
 pushad
 mov dx,0x0000
 call gfx_rectangle
 mov dx,WIN95_LIGHT
 push esi
 mov esi,1
 call gfx_fillrect
 pop esi
 push ecx
 mov ecx,1
 call gfx_fillrect
 pop ecx
 inc eax
 inc ebx
 sub ecx,2
 sub esi,2
 mov dx,WIN95_SHADOW
 call gfx_rectangle
 mov dx,WIN95_HIGHLIGHT
 push esi
 mov esi,1
 call gfx_fillrect
 pop esi
 mov ecx,1
 call gfx_fillrect
 popad
 ret
 ; Sunken 2-pixel classic edge for a client area or checkbox.
wm_sunken:
 pushad
 mov dx,WIN95_HIGHLIGHT
 call gfx_rectangle
 mov dx,WIN95_SHADOW
 push esi
 mov esi,1
 call gfx_fillrect
 pop esi
 push ecx
 mov ecx,1
 call gfx_fillrect
 pop ecx
 inc eax
 inc ebx
 sub ecx,2
 sub esi,2
 mov dx,WIN95_LIGHT
 call gfx_rectangle
 xor edx,edx
 push esi
 mov esi,1
 call gfx_fillrect
 pop esi
 mov ecx,1
 call gfx_fillrect
 popad
 ret
; EAX surface base, ECX width, ESI height, DX fill color.
; Non-nested element transaction. Called with trusted fixed slot sizes.
comp_element_begin:
 pushad
 mov edi,[gfx_base]
 mov [comp_saved_target],edi
 mov edi,[gfx_pitch]
 mov [comp_saved_target+4],edi
 mov edi,[gfx_width]
 mov [comp_saved_target+8],edi
 mov edi,[gfx_height]
 mov [comp_saved_target+12],edi
 mov [gfx_base],eax
 mov [gfx_width],ecx
 mov [gfx_height],esi
 lea edi,[ecx*2]
 mov [gfx_pitch],edi
 xor eax,eax
 xor ebx,ebx
 call gfx_fillrect
 popad
 ret
; EAX destination X, EBX destination Y in the parent surface.
comp_element_end:
 pushad
 mov ebp,[gfx_base]
 mov ecx,[gfx_width]
 mov esi,[gfx_height]
 mov edi,[comp_saved_target]
 mov [gfx_base],edi
 mov edi,[comp_saved_target+4]
 mov [gfx_pitch],edi
 mov edi,[comp_saved_target+8]
 mov [gfx_width],edi
 mov edi,[comp_saved_target+12]
 mov [gfx_height],edi
 call gfx_bitblt
 popad
 ret
; EAX/EBX dest, ECX/ESI dimensions, EBP slot, EDI caption, DX bg.
; Text white for teal desktop, black for other classic backgrounds.
comp_label:
 pushad
 push eax
 push ebx
 mov eax,ebp
 call comp_element_begin
 xor eax,eax
 xor ebx,ebx
 mov esi,edi
 cmp dx,WIN95_DESKTOP
 jne .black
 mov dx,WIN95_HIGHLIGHT
 jmp .text
.black: xor edx,edx
.text:
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
 pop ebx
 pop eax
 call comp_element_end
 popad
 ret
; EBP window id, EDI window record, target is its local surface.
comp_decor:
 pushad
 ; White, recessed client area for the first window (dialog stays gray).
 cmp ebp,1
 jne .title
 mov eax,3
 mov ebx,25
 mov ecx,[edi+WM_W]
 sub ecx,6
 mov esi,[edi+WM_H]
 sub esi,28
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
.title:
 mov eax,COMP_TITLE1
 cmp ebp,1
 je .title_slot
 mov eax,COMP_TITLE2
.title_slot:
 mov ecx,[edi+WM_W]
 sub ecx,6
 mov esi,19
 mov dx,WIN95_SHADOW
 cmp ebp,[wm_focus]
 jne .title_color
 mov dx,WIN95_ACTIVE_TITLE
.title_color:
 call comp_element_begin
%if STAGE >= 30
 call wm_caption_icon
 mov eax,22
%else
 mov eax,5
%endif
 mov esi,[edi+WM_TITLE]
 mov dx,WIN95_HIGHLIGHT
%if STAGE >= 30
 mov ebx,1
 mov ecx,[gfx_width]
 sub ecx,54 ; reserve caption buttons
 call ui_title_text
%else
 mov ebx,6
 call gfx_textout
%endif
 mov eax,3
 mov ebx,3
 call comp_element_end
 ; Raised caption close button, its own surface.
 mov eax,COMP_CLOSE1
 cmp ebp,1
 je .close_slot
 mov eax,COMP_CLOSE2
.close_slot:
%if STAGE >= 30
 mov ecx,16
 mov esi,16
%else
 mov ecx,14
 mov esi,14
%endif
 mov dx,WIN95_FACE
 call comp_element_begin
 xor eax,eax
 xor ebx,ebx
%if STAGE >= 30
%ifdef SHELL54
 mov edx,3
 call frame_bevel221
%else
 call wm_bevel
%endif
%else
 call wm_bevel
%endif
%if STAGE >= 30
 mov eax,4
 mov ebx,4
 mov ecx,11
 mov esi,11
 xor edx,edx
 call gfx_line
 mov eax,11
 mov ecx,4
 call gfx_line
 ; Adjacent stroke on each diagonal (same 16x16 button).
 mov eax,5
 mov ebx,4
 mov ecx,12
 mov esi,11
 call gfx_line
 mov eax,12
 mov ecx,5
 call gfx_line
 mov eax,[edi+WM_W]
 sub eax,20
%else
 mov eax,4
 mov ebx,3
 mov esi,wm_close_text
 xor edx,edx
 call gfx_textout
 mov eax,[edi+WM_W]
 sub eax,18
%endif
 mov ebx,4
 call comp_element_end
%if STAGE >= 30
 call wm_extra_buttons
 cmp ebp,3
 jae .done
%endif
 ; Window label has a dedicated backing surface as well.
 mov ecx,[edi+WM_W]
 sub ecx,16
 cmp ecx,120
 jbe .label_width
 mov ecx,120
.label_width:
 mov eax,12
%if STAGE >= 30
 mov ebx,48
%else
 mov ebx,36
%endif
%if STAGE >= 30
 mov esi,16
%else
 mov esi,9
%endif
 mov dx,WIN95_HIGHLIGHT
 cmp ebp,1
 je .label1
 mov ebp,COMP_LABEL2
 mov dx,WIN95_FACE
 jmp .label
.label1: mov ebp,COMP_LABEL1
.label: mov edi,wm_body
 call comp_label
.done: popad
 ret
; One boot-time integration check, away from the mouse overlay.
comp_selftest:
 pushad
 cmp byte [comp_first],1
 jne .bad
 cmp dword [comp_render_count],2
 jne .bad
 cmp word [COMP_DESK],WIN95_DESKTOP
 jne .bad
 cmp word [COMP_SHADOW],WIN95_DESKTOP
 jne .bad
 xor eax,eax
 xor ebx,ebx
 call gfx_getpixel
 jc .bad
 cmp eax,WIN95_DESKTOP
 jne .bad
 ; Repainting unchanged state must not rebuild window surfaces or copy rows.
 call wm_paint
 cmp dword [comp_render_count],2
 jne .bad
 cmp dword [comp_changed],0
 jne .bad
 ; Cursor-only update must restore old pixels and preserve clean desktop.
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 push eax
 push ebx
 add dword [gfx_cursor_x],20
 call comp_present_cursor
 pop ebx
 pop eax
 call gfx_getpixel
 jc .bad
 mov edi,ebx
 imul edi,[comp_pitch259]
 lea edi,[COMP_DESK+edi]
 ; Recompute old X from logical position (getpixel clobbers EAX).
 mov ecx,[gfx_cursor_x]
 sub ecx,20
 movzx ecx,word [edi+ecx*2]
 cmp eax,ecx
 jne .bad
 cmp dword [comp_changed],CUR_H*2
 ja .bad
 mov eax,[gfx_cursor_x]
 inc eax
 mov ebx,[gfx_cursor_y]
 inc ebx
 call gfx_getpixel
 jc .bad
 cmp eax,CUR_COLOR
 jne .bad
 sub dword [gfx_cursor_x],20
 call comp_present_cursor
 ; Check the actual rotated menu output and its full-height navy strip.
 mov byte [sh_menu],1
 call wm_paint
%if STAGE >= 30
 mov eax,8
 mov ebx,SM155_Y+3
%else
 mov eax,6
 mov ebx,SH_MENU+2
%endif
 call gfx_getpixel
 jc .bad
 cmp eax,WIN95_ACTIVE_TITLE
 jne .bad
%if STAGE >= 30
 mov eax,8
%else
 mov eax,6
%endif
 mov ebx,SH_BAR-3
 call gfx_getpixel
 jc .bad
 cmp eax,WIN95_ACTIVE_TITLE
 jne .bad
%if STAGE >= 30
 mov eax,SM155_BRAND_X+0
 mov ebx,SM155_BRAND_Y
%else
 mov eax,14
 mov ebx,SH_MENU+100
%endif
 call gfx_getpixel
 jc .bad
 cmp eax,0xffe0
 jne .bad
 mov byte [sh_menu],0
 call wm_paint
 ; Move the active window. Content surfaces must be reused.
 mov eax,2
 mov ebx,260
 mov ecx,190
 call wm_move
 jc .bad
 call wm_paint
 cmp dword [comp_render_count],2
 jne .bad
 cmp dword [comp_changed],0
 je .bad
 ; Check clipped window corner: 21x21 pixels remain above the bar.
 mov eax,2
 mov ebx,779
 mov ecx,545
 call wm_move
 jc .bad
 call wm_paint
 cmp dword [comp_render_count],2
 jne .bad
 cmp word [COMP_DESK+548*1600+782*2],WIN95_ACTIVE_TITLE
 jne .bad
 ; Last visible column uses the original source stride.
%if STAGE >= 30
 mov ax,[COMP_BIG_WIN2+20*420*2+20*2]
%else
 mov ax,[COMP_WIN2+20*420*2+20*2]
%endif
 cmp word [COMP_DESK+565*1600+799*2],ax
 jne .bad
 cmp word [COMP_DESK+566*1600+799*2],WIN95_HIGHLIGHT
 jne .bad
 ; Restore the original position and verify active title color.
 mov eax,2
 mov ebx,250
 mov ecx,180
 call wm_move
 jc .bad
 call wm_paint
 mov eax,253
 mov ebx,183
 call gfx_getpixel
 jc .bad
 cmp eax,WIN95_ACTIVE_TITLE
 jne .bad
 mov esi,comp_test_ok
 call debug_string
 popad
 clc
 ret
.bad:
 mov esi,comp_test_error
 call debug_string
 popad
 stc
 ret
comp_surface_bytes260 dd 0
comp_width259 dd 800
comp_height259 dd 600
comp_pitch259 dd 1600
comp_dwords259 dd 400
comp_visible_bytes352 dd 960000
%if STAGE >= 30
comp_boot_end352 dd COMP353_BOOT+962560
comp_extra_bytes353 dd 0x100000
comp_title_bytes353 dd 32768
comp_bar_bytes353 dd 57344
%endif
comp_work_h352 dd 566
comp_max_x352 dd 779
comp_max_y352 dd 545
comp_hw_base dd 0
comp_hw_pitch dd 0
comp_ready db 0
comp_first db 0
%if STAGE >= 30
comp_valid times WM_MAX155 db 0
comp_focus times WM_MAX155 dd 0
comp_extra_owner155 dd 0
comp_extra_slots157 times 4 dd 0
comp_extra_large157 dd 0
%else
comp_valid db 0,0,0
comp_focus dd 0,0,0
%endif
comp_clicks dd 0
comp_checked db 0
comp_ok db 'COMPOSITOR INIT OK',10,0
comp_error db 'COMPOSITOR INIT ERROR',10,0
comp_saved_target times 4 dd 0
comp_render_count dd 0
comp_changed dd 0
%if STAGE >= 30
comp_written_bytes152 dd 0
%endif
comp_only_cursor db 0
comp_dirty db 0
comp_cursor_dirty db 0
comp_test_ok db 'COMPOSITOR SELFTEST OK',10,0
comp_test_error db 'COMPOSITOR SELFTEST ERROR',10,0

%if STAGE >= 30
%include "move30.asm"
%include "consolepaint152.asm"
%include "bootvideo30.asm"
%endif

%ifdef SHELL54
; EDX = changed scanline. No register changes.
comp_mark280:
 cmp edx,[comp_min280]
 jae .max
 mov [comp_min280],edx
.max:
 mov [comp_max280],edx
 ret
; Full-width bounding rectangle; software writes already completed.
comp_notify280:
 cmp dword [comp_output_width391],800
 jne .done
 ; A cooperative load callback is already inside the supervisor. Never
 ; re-enter a PE or the video acceleration service from its cursor blit.
 cmp byte [input_yield_active357],0
 jne .done
 cmp dword [comp_changed],0
 je .done
 mov eax,[comp_hw_base]
 cmp eax,[video258_mode+4]
 jne .done
 mov [comp_request280],eax
 mov eax,[comp_hw_pitch]
 cmp eax,[video258_mode+8]
 jne .done
 mov [comp_request280+4],eax
 mov eax,[comp_width259]
 mov [comp_request280+8],eax
 mov [comp_request280+24],eax
 mov eax,[comp_height259]
 mov [comp_request280+12],eax
 mov eax,[comp_min280]
 mov [comp_request280+20],eax
 mov eax,[comp_max280]
 sub eax,[comp_min280]
 inc eax
 mov [comp_request280+28],eax
 mov edx,comp_request280
 call ul_video_present280
.done:
 ret
align 4
comp_min280 dd -1
comp_max280 dd 0
comp_request280 times 8 dd 0
%include "display_scanout391.asm"
%endif

%if STAGE >= 30
%include "video_stats292.asm"
%endif
