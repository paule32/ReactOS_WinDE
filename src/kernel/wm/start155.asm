; Stage 155 classic desktop. Values, drawing and hit tests share panel geometry.
; All routines run in idle context. Icons are editable BMP-derived RGB565 data.
SM155_X equ 4
SM155_W equ 220
SM155_H equ 256
; Boot self-tests exercise the BIOS start geometry.
SM155_Y equ SH_BAR-SM155_H
SM155_BRAND_Y equ SH_BAR-12
SM155_ROW equ 36
SM155_SUB_X equ SM155_X+SM155_W+2
SM155_SUB_W equ 184
SM155_SUB_ROW equ 24
SM155_THIRD_X equ SM155_SUB_X+SM155_SUB_W+2
SM155_BRAND_X equ 12
SM155_TASK_X equ 92
SM155_TASK_END equ 690
SM155_TASK_MAX equ 144
SM155_COLS equ 4
SM155_CELL equ 76
SM155_TS_W equ 320
SM155_TS_ROW equ 58
SM157_CACHE_W equ 600 ; all three panels end at x=596

; EAX x, EBX y, EDX icon id, ECX scale 1 or 2. Clipped transparent blit.
sm_icon155:
 pushad
 cmp edx,SM_ICON_COUNT155
 jae .done
 cmp ecx,1
 jb .done
 cmp ecx,2
 ja .done
 ; Destination width/height and source step. Real ISO icons use native size.
 mov ebp,ecx
 shl ecx,4
 cmp eax,[gfx_width]
 jae .done
 cmp ebx,[gfx_height]
 jae .done
 mov esi,[gfx_width]
 sub esi,eax
 cmp esi,ecx
 jbe .clip_width
 mov esi,ecx
.clip_width:
 mov edi,[gfx_height]
 sub edi,ebx
 cmp edi,ecx
 jbe .clip_height
 mov edi,ecx
.clip_height:
 push edi ; clipped height
 push esi ; clipped width
 push ecx ; destination dimension
 push ebp ; fallback scale
 cmp byte [COMP_ICONS_READY157],1
 jne .fallback
 cmp ebp,2
 jne .iso16
 shl edx,11
 add edx,COMP_ICON32_157
 jmp .iso
.iso16:
 shl edx,9
 add edx,COMP_ICON16_157
.iso:
 mov dword [esp],1
 jmp .source
.fallback:
 shl edx,9
 add edx,sm_icons155
 mov dword [esp+4],16
.source:
 call gfx_address
 push edi ; destination row
 push edx ; source base
 xor ebp,ebp ; output row
.row157:
 mov eax,ebp
 xor edx,edx
 div dword [esp+8]
 imul eax,[esp+12]
 add eax,eax
 add eax,[esp]
 mov esi,eax
 mov edi,[esp+4]
 xor ecx,ecx
.pixel157:
 mov eax,ecx
 cmp dword [esp+8],1
 je .sample157
 shr eax,1
.sample157:
 mov dx,[esi+eax*2]
 cmp dx,0xf81f
 je .skip157
 mov [edi+ecx*2],dx
.skip157:
 inc ecx
 cmp ecx,[esp+16]
 jb .pixel157
 mov eax,[gfx_pitch]
 add [esp+4],eax
 inc ebp
 cmp ebp,[esp+20]
 jb .row157
 add esp,24
.done: popad
 ret

; EAX handle -> EDX icon. Window type determined by the existing application
; slots or by the title of a generic information window.
sm_window_icon155:
 mov edx,SM_ICON_WINDOW
 cmp eax,3
 jne .settings
 mov edx,SM_ICON_CONSOLE
 ret
.settings:
 cmp eax,2
 jne .one
 mov edx,SM_ICON_SETTINGS
 ret
.one:
 cmp eax,1
 jne .extra
 cmp byte [native_view],1
 jne .done
 mov edx,SM_ICON_FONT
 cmp byte [exp_active],1
 jne .done
 mov edx,SM_ICON_EXPLORER
 ret
.extra:
 push edi
 call wm_get
 jc .extra_done
 cmp byte [sm_window_kind155+eax-1],1
 jne .calc
 mov edx,SM_ICON_TEXT
 jmp .extra_done
.calc:
 cmp byte [sm_window_kind155+eax-1],2
 jne .help
 mov edx,SM_ICON_CALCULATOR
 jmp .extra_done
.help:
%ifdef SHELL54
 push ecx
 movzx ecx,byte [sm_window_kind155+eax-1]
 cmp ecx,DISPLAY_KIND359
 jne .standard_icon359
 mov ecx,10
.standard_icon359:
 cmp ecx,3
 jb .help159
 cmp ecx,14
 je .help159
 cmp ecx,20
 ja .help159
 mov edx,[sm_app_icons160+ecx*4-12]
 pop ecx
 jmp .extra_done
.help159:
 pop ecx
%endif
 cmp dword [edi+WM_TITLE],sm_help_title155
 jne .info
 mov edx,SM_ICON_HELP
 jmp .extra_done
.info:
 cmp dword [edi+WM_TITLE],sm_info_title155
 jne .network
 mov edx,SM_ICON_INFO
 jmp .extra_done
.network:
 cmp dword [edi+WM_TITLE],sm_network_title155
 jne .recycle
 mov edx,SM_ICON_NETWORK
 jmp .extra_done
.recycle:
 cmp dword [edi+WM_TITLE],sm_recycle_title155
 jne .extra_done
 mov edx,SM_ICON_RECYCLE
.extra_done:
 pop edi
.done: ret

; EBP level 0..2 -> EAX x, EBX y, ECX width, ESI row height,
; EDI count + {title, icon, action} entries. CF for absent panel.
sm_panel155:
 test ebp,ebp
 jnz .sub
 mov eax,SM155_X+32
 mov ebx,[comp_work_h352]
 sub ebx,SM155_H-2
 mov ecx,SM155_W-34
 mov esi,SM155_ROW
 mov edi,sm_main155
 clc
 ret
.sub:
 cmp ebp,1
 jne .third
 mov edi,[sm_sub155]
 test edi,edi
 jz .bad
 mov edi,[sm_group_tables155+edi*4]
 movzx ebx,byte [sh_hover]
 dec ebx
 imul ebx,SM155_ROW
 add ebx,[comp_work_h352]
 sub ebx,SM155_H-2
 mov eax,SM155_SUB_X+2
 jmp .bounds
.third:
 mov edi,[sm_third155]
 test edi,edi
 jz .bad
 mov edi,[sm_group_tables155+edi*4]
 mov ebx,[sm_sub_sel155]
 dec ebx
 imul ebx,SM155_SUB_ROW
 add ebx,[sm_sub_y155]
 mov eax,SM155_THIRD_X+2
.bounds:
 mov esi,SM155_SUB_ROW
 mov ecx,[edi]
 imul ecx,esi
 add ecx,ebx
 mov edx,[comp_work_h352]
 sub edx,2
 cmp ecx,edx
 jbe .fits
 sub ecx,edx
 sub ebx,ecx
.fits:
 mov ecx,SM155_SUB_W-4
 cmp ebp,1
 jne .third_y
 mov [sm_sub_y155],ebx
 jmp .ok
.third_y: mov [sm_third_y155],ebx
.ok: clc
 ret
.bad: stc
 ret

; EAX,EBX screen coordinates -> EAX panel (1..3 or 0), EDX 1-based row,
; ECX action. Deepest panel wins. All non-result registers preserved.
sm_hit155:
 pushad
 mov ebp,2
.scan:
 call sm_panel155
 jc .next
 mov edx,[esp+28]
 sub edx,eax
 cmp edx,ecx
 jae .next
 mov eax,[esp+16]
 sub eax,ebx
 jc .next
 xor edx,edx
 div esi
 cmp eax,[edi]
 jae .next
 imul ecx,eax,12
 mov ecx,[edi+ecx+12]
 inc eax
 mov [esp+20],eax
 mov [esp+24],ecx
 inc ebp
 mov [esp+28],ebp
 popad
 ret
.next:
 dec ebp
 jns .scan
 mov dword [esp+28],0
 mov dword [esp+24],0
 mov dword [esp+20],0
 popad
 ret

; EAX panel, EDX row, ECX action. Open the selected child on hover. The
; current branch remains visible across the small gap between the panels.
sm_select155:
 pushad
 mov [sm_key_level155],eax
 cmp eax,1
 jne .sub
 cmp dl,[sh_hover]
 jne .new_main
 cmp ecx,128
 jb .done
 cmp dword [sm_sub155],0
 jne .done
.new_main:
 mov [sh_hover],dl
 mov dword [sm_sub155],0
 mov dword [sm_sub_sel155],0
 mov dword [sm_third155],0
 mov dword [sm_third_sel155],0
 cmp ecx,128
 jb .dirty
 sub ecx,128
 mov [sm_sub155],ecx
 mov ebp,1
 call sm_panel155
 jmp .dirty
.sub:
 cmp eax,2
 jne .third
 cmp edx,[sm_sub_sel155]
 jne .new_sub
 cmp ecx,128
 jb .done
 cmp dword [sm_third155],0
 jne .done
.new_sub:
 mov [sm_sub_sel155],edx
 mov dword [sm_third155],0
 mov dword [sm_third_sel155],0
 cmp ecx,128
 jb .dirty
 sub ecx,128
 mov [sm_third155],ecx
 mov ebp,2
 call sm_panel155
 jmp .dirty
.third:
 cmp edx,[sm_third_sel155]
 je .done
 mov [sm_third_sel155],edx
.dirty:
 call sm_request157
.done: popad
 ret

sm_reset155:
 mov byte [sh_hover],0
 mov dword [sm_sub155],0
 mov dword [sm_third155],0
 mov dword [sm_sub_sel155],0
 mov dword [sm_third_sel155],0
 mov dword [sm_key_level155],1
 ret

sm_close155:
 mov byte [sh_menu],0
 call sm_reset155
 mov byte [comp_dirty],1
 ret
; Closing alone doesn't change the underlying window stack.
sm_close_only157:
 mov byte [sh_menu],0
 call sm_reset155
 jmp sm_request157
; Share the existing drag background buffer, but only when no capture or
; competing overlay owns it. All non-menu changes keep dirty=1/2/3 priority.
sm_safe157:
%ifdef SHELL54
 cmp byte [launch_modal160],0
 jne .bad
%endif
 ; sh_selftest opens the menu before comp_init maps COMP_DESK.
 ; Never touch the desktop/drag surfaces until allocation has succeeded.
 cmp byte [comp_ready],1
 jne .bad
 cmp byte [gfx_active],1
 jne .bad
 cmp dword [wm_drag],0
 jne .bad
 cmp dword [wm_resize_id],0
 jne .bad
 cmp byte [wm_switch_active154],0
 jne .bad
 cmp dword [app_menu_owner],0
 jne .bad
%ifdef SHELL54
 cmp byte [app_menu_cache161],0
 jne .bad
 cmp byte [app_menu_uncached161],0
 jne .bad
%endif
 cmp dword [wm_system_menu],0
 jne .bad
 cmp byte [console_menu],0
 jne .bad
 clc
 ret
.bad: stc
 ret
; Snapshot clean desktop under the menu panels. Called before drawing the
; overlay, or directly from a clean frame on opening. No extra mapped pages.
sm_cache_capture157:
 pushad
 mov byte [sm_cache_valid157],0
 call sm_safe157
 jc .done
 mov esi,[comp_work_h352]
 sub esi,SM155_H
 imul esi,[comp_pitch259]
 add esi,COMP_DESK
 mov edi,COMP_MOVE_BG
 mov edx,SM155_H
 cld
.row157:
 mov ecx,SM157_CACHE_W/2
 rep movsd
 add esi,[comp_pitch259]
 sub esi,SM157_CACHE_W*2
 dec edx
 jnz .row157
 mov byte [sm_cache_valid157],1
.done: popad
 ret

sm_request157:
 cmp byte [sm_cache_valid157],1
 jne .full
 call sm_safe157
 jc .full
 cmp byte [comp_dirty],0
 je .fast
 cmp byte [comp_dirty],4
 jne .full
.fast: mov byte [comp_dirty],4
 ret
.full: mov byte [comp_dirty],1
 ret
; Only the lower work area and taskbar are affected. Restore the cached
; background, then redraw shell (not any of the application's surfaces).
sm_fast_paint157:
 pushad
 cmp byte [comp_ready],1
 jne .not_ready157
 cmp byte [gfx_active],1
 jne .not_ready157
 cmp byte [sm_cache_valid157],1
 jne .full
 call sm_safe157
 jc .full
 call comp_target
 mov esi,COMP_MOVE_BG
 mov edi,[comp_work_h352]
 sub edi,SM155_H
 imul edi,[comp_pitch259]
 add edi,COMP_DESK
 mov edx,SM155_H
 cld
.row157:
 mov ecx,SM157_CACHE_W/2
 rep movsd
 add edi,[comp_pitch259]
 sub edi,SM157_CACHE_W*2
 dec edx
 jnz .row157
 call sh_start_button157
 call sh_menu_paint157
 mov eax,[comp_work_h352]
 sub eax,SM155_H
 mov [comp_move_y0],eax
 mov eax,[comp_height259]
 mov [comp_move_y1],eax
 mov byte [comp_only_cursor],2
 call comp_publish
 inc dword [sm_fast_frames157]
 cmp byte [sh_menu],1
 je .done
 mov byte [sm_cache_valid157],0
.done: popad
 ret
.not_ready157:
 mov byte [sm_cache_valid157],0
 mov byte [comp_dirty],1
 popad
 ret
.full: popad
 jmp wm_paint
sm_cache_valid157 db 0
sm_fast_frames157 dd 0

sh_hover155:
 pushad
 cmp byte [sh_menu],1
 jne .done
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 call sm_hit155
 test eax,eax
 jz .done
 call sm_select155
.done: popad
 ret

; Rebuild taskbar's compact list (live handles only, including minimized).
; Slots 1..3 retain their historic x positions while all three are present.
sm_tasks155:
 pushad
 xor ecx,ecx
 mov eax,1
.scan:
 call wm_get
 jc .next
 mov [sm_task_ids155+ecx],al
 inc ecx
.next:
 inc eax
 cmp eax,WM_MAX155+1
 jb .scan
 mov [sm_task_total238],ecx
 cmp ecx,12
 jbe .small238
 mov eax,[wm_focus]
 cmp eax,[sm_task_focus238]
 je .page238
 mov [sm_task_focus238],eax
 xor edx,edx
.focus238:
 cmp edx,ecx
 jae .page238
 cmp al,[sm_task_ids155+edx]
 je .found238
 inc edx
 jmp .focus238
.found238:
 mov eax,edx
 xor edx,edx
 mov ebx,12
 div ebx
 imul eax,12
 mov [sm_task_first238],eax
.page238:
 mov eax,[sm_task_first238]
 cmp eax,ecx
 jb .valid238
 mov dword [sm_task_first238],0
 xor eax,eax
.valid238:
 sub ecx,eax
 cmp ecx,12
 jbe .count238
 mov ecx,12
.count238:
 mov [sm_task_count155],ecx
 mov dword [sm_task_stride155],46
 jmp .done238
.small238:
 mov dword [sm_task_first238],0
 mov dword [sm_task_focus238],-1
 mov [sm_task_count155],ecx
 mov eax,150
 cmp ecx,4
 jbe .stride
 mov eax,[sm_task_end392]
 sub eax,SM155_TASK_X
 xor edx,edx
 div ecx
.stride:
 mov [sm_task_stride155],eax
.done238:
 popad
 ret

; EAX,EBX fresh left click. CF if handled by shell.
sh_click155:
 pushad
 cmp ebx,[comp_work_h352]
 jb .menu
 cmp eax,84
 jae .task
 cmp byte [sh_menu],0
 jne .toggle157
 mov byte [sm_cache_valid157],0
 cmp byte [comp_dirty],0
 jne .toggle157
 call sm_cache_capture157
.toggle157:
 xor byte [sh_menu],1
 call sm_reset155
 call sm_request157
 jmp .handled157
.task:
%ifdef SHELL54
 ; Closing overlays still requires a full composition. Plain taskbar
 ; clicks and page changes must not invalidate the desktop.
 cmp byte [sh_menu],0
 je .task_open239
 call sm_close155
.task_open239:
 cmp dword [wm_system_menu],0
 je .task_menu239
 mov byte [comp_dirty],1
.task_menu239:
%else
 call sm_close155
%endif
 cmp eax,SM155_TASK_X
 jb .task_noop239
 cmp eax,[sm_task_end392]
 jae .task_noop239
 call sm_tasks155
 cmp dword [sm_task_total238],12
 jbe .task_button238
 mov ecx,[sm_task_end392]
 sub ecx,40
 cmp eax,ecx
 jb .task_button238
 add ecx,20
 cmp eax,ecx
 jae .next_page238
 cmp dword [sm_task_first238],0
 je .task_noop239
 sub dword [sm_task_first238],12
 jmp .task_page239
.next_page238:
 mov eax,[sm_task_first238]
 add eax,12
 cmp eax,[sm_task_total238]
 jae .task_noop239
 mov [sm_task_first238],eax
 jmp .task_page239
.task_button238:
 sub eax,SM155_TASK_X
 xor edx,edx
 div dword [sm_task_stride155]
 mov ecx,[sm_task_stride155]
 sub ecx,6
 cmp edx,ecx
 jae .task_noop239
 cmp eax,[sm_task_count155]
 jae .task_noop239
 add eax,[sm_task_first238]
 movzx eax,byte [sm_task_ids155+eax]
 cmp eax,[wm_focus]
 jne .activate
 call sh_minimize
 jmp .used
.activate:
 call sh_activate
 jmp .used
.task_page239:
%ifdef SHELL54
 mov edx,1
 call task_mark239
 jmp .handled157
%else
 jmp .used
%endif
.task_noop239:
%ifdef SHELL54
 jmp .handled157
%else
 jmp .used
%endif
.menu:
 cmp byte [sh_menu],1
 jne .pass
 call sm_hit155
 test eax,eax
 jz .close
 call sm_select155
%ifdef SHELL54
 cmp ecx,131
 jne .normal159
 cmp byte [wdm_ready153],1
 jne .normal159
 call sm_close155
 mov eax,3
 call sm_action155
 jmp .used
.normal159:
%endif
 test ecx,ecx
 jz .handled157
 cmp ecx,128
 jae .handled157
 call sm_close155
 mov eax,ecx
 call sm_action155
 jmp .used
.close:
 call sm_close_only157
 jmp .handled157
.used:
 mov byte [comp_dirty],1
.handled157:
 popad
 stc
 ret
.pass: popad
 clc
 ret

; Keyboard menu navigation. The submenu follows the selection, but keyboard
; focus enters it only on Right/Enter. Left returns to the parent.
; EDI common key event. Breaks and other keys are consumed while open.
sh_key155:
 cmp byte [sh_menu],1
 jne .pass
 pushad
 test dword [edi+12],1
 jnz .used
 mov eax,[edi+4]
 cmp eax,1
 je .escape
 mov edx,eax
 mov ebp,[sm_key_level155]
 dec ebp
 call sm_panel155
 jc .escape
 mov ecx,[edi]
 mov eax,[sm_key_level155]
 cmp eax,1
 jne .sub
 movzx ebx,byte [sh_hover]
 jmp .key
.sub:
 cmp eax,2
 jne .third
 mov ebx,[sm_sub_sel155]
 jmp .key
.third: mov ebx,[sm_third_sel155]
.key:
 cmp edx,0x48
 je .up
 cmp edx,0x50
 je .down
 cmp edx,0x4b
 je .left
 cmp edx,0x4d
 je .right
 cmp edx,0x1c
 je .enter
 jmp .used
.up:
 dec ebx
 jg .select
 mov ebx,ecx
 jmp .select
.down:
 inc ebx
 cmp ebx,ecx
 jbe .select
 mov ebx,1
.select:
 mov edx,ebx
 dec ebx
 imul ebx,12
 mov ecx,[edi+ebx+12]
 call sm_select155
 jmp .used
.left:
 cmp eax,3
 jne .left_sub
 mov dword [sm_third155],0
 mov dword [sm_third_sel155],0
 jmp .parent
.left_sub:
 cmp eax,2
 jne .escape
 mov dword [sm_sub155],0
 mov dword [sm_third155],0
 mov dword [sm_sub_sel155],0
 mov dword [sm_third_sel155],0
.parent:
 dec dword [sm_key_level155]
 jmp .dirty
.right:
 test ebx,ebx
 jz .down
 dec ebx
 imul ebx,12
 mov ecx,[edi+ebx+12]
 cmp ecx,128
 jb .used
 jmp .child
.enter:
 test ebx,ebx
 jz .down
 dec ebx
 imul ebx,12
 mov ecx,[edi+ebx+12]
 test ecx,ecx
 jz .used
 cmp ecx,128
 jae .child
 call sm_close155
 mov eax,ecx
 call sm_action155
 jmp .used
.child:
 ; Reopen a closed branch then select its first entry.
 ; Use the current 1-based row from state.
 cmp eax,1
 jne .child_sub
 movzx edx,byte [sh_hover]
 jmp .child_open
.child_sub: mov edx,[sm_sub_sel155]
.child_open:
 call sm_select155
 inc eax
 mov [sm_key_level155],eax
 mov ebp,eax
 dec ebp
 call sm_panel155
 jc .escape
 mov eax,[sm_key_level155]
 mov edx,1
 mov ecx,[edi+12]
 call sm_select155
 jmp .used
.escape: call sm_close_only157
 jmp .used
.dirty: call sm_request157
.used: popad
 stc
 ret
.pass: clc
 ret

; Explicitly implemented commands. Unsupported applications are disabled in
; the menu instead of pretending that a graphical program already exists.
sm_action155:
 pushad
 xor ebp,ebp
%ifdef SHELL54
 cmp eax,16
 jne .not_shutdown221
 call shutdown_open221
 jmp .done
.not_shutdown221:
%endif
%ifdef SHELL54
 ; Only normal, initialized GUI mode uses the PE applications.
 cmp byte [wdm_ready153],1
 jne .legacy160
 cmp byte [comp_ready],1
 jne .legacy160
 cmp eax,1
 jb .legacy160
 cmp eax,12
 jbe .direct190
 cmp eax,22
 jne .not_wordpad367
 mov eax,19
 jmp .direct190
.not_wordpad367:
 cmp eax,21
 jne .hostwin_next357
 mov eax,18
 jmp .direct190
.hostwin_next357:
 cmp eax,20
 jne .not_display350
 mov eax,17
 jmp .direct190
.not_display350:
 cmp eax,19
 jne .not_paint247
 mov eax,16
 jmp .direct190
.not_paint247:
 cmp eax,17
 jne .not_ide240
 mov eax,15
 jmp .direct190
.not_ide240:
 cmp eax,15
 jne .not_print207
 mov eax,14
 jmp .direct190
.not_print207:
 cmp eax,14
 jne .legacy160
 mov eax,13
.direct190:
 mov edi,[sm_app_names160+eax*4-4]
 call ul_launch160
 cmp eax,-2
 jne .not_text160
 call launch_message160
 jmp .done
.not_text160:
 test eax,eax
 jz .done
 cmp eax,-1
 je .done
 mov esi,eax
 jmp .catalog160
.legacy160:
 cmp eax,2
 je .done
 cmp eax,4
 je .done
 cmp eax,11
 je .done
%endif
 cmp eax,1
 je .console
 cmp eax,2
 je .explorer
 cmp eax,3
 je .settings
 cmp eax,4
 je .font
 cmp eax,5
 je .help
 cmp eax,6
 je .info
 cmp eax,7
 je .window
 cmp eax,8
 je .network
 cmp eax,9
 je .recycle
 cmp eax,10
 je .text_editor
 cmp eax,11
 je .calculator
%ifdef SHELL54
 cmp eax,12
 je .registry160
 cmp eax,13
 je .catalog160
%endif
 jmp .done
.console: call console_open
 jmp .done
.explorer: mov eax,'e'
 call native_action
 jmp .done
.settings:
%ifdef SHELL54
 cmp byte [wdm_ready153],1
 jne .settings_legacy159
 cmp byte [comp_ready],1
 jne .settings_legacy159
 mov esi,panel_title159
 xor edi,edi
 mov ebp,3
 jmp .new
.settings_legacy159:
%endif
 ; Settings is the original reserved WINDOW 2. Reopen after close.
 mov dword [wm_windows+WM_SIZE+WM_LIVE],1
 mov eax,2
 call sh_activate
 call wm_geometry_dirty
 jmp .done
.font:
 mov eax,'f'
 call native_action
 jmp .done
.help: mov esi,sm_help_title155
%ifdef SHELL54
 cmp byte [wdm_ready153],1
 jne .help_legacy159
 cmp byte [comp_ready],1
 jne .help_legacy159
 xor edi,edi
 mov ebp,20
 jmp .new
.help_legacy159:
%endif
 mov edi,sm_help_body155
 jmp .new
.info: mov esi,sm_info_title155
 mov edi,sm_info_body155
 jmp .new
.window: mov esi,sm_window_title155
 mov edi,sm_window_body155
 jmp .new
.network: mov esi,sm_network_title155
 mov edi,sm_network_body155
 jmp .new
.recycle: mov esi,sm_recycle_title155
 mov edi,sm_recycle_body155
 jmp .new
.text_editor:
 mov esi,sm_text_name155
 xor edi,edi
 mov ebp,1
 jmp .new
%ifdef SHELL54
.registry160:
 mov esi,sm_reg_name160
 xor edi,edi
 mov ebp,5
 jmp .new
.catalog160:
 ; ESI points at trusted static catalog descriptor returned by supervisor.
 mov ebp,[esi]
 add esi,4
 xor edi,edi
 jmp .new
%endif
.calculator:
 mov esi,sm_calc_name155
 xor edi,edi
 mov ebp,2
.new:
 ; Cascade reusable independent slots. Generic clients own their own body
 ; pointer, geometry, focus and minimize/maximize state, not a private app.
 push edi
 mov eax,[sm_cascade155]
 imul eax,24
 add eax,64
 mov ebx,eax
 mov ecx,360
 mov edx,220
 cmp ebp,1
 jne .create158
 mov edx,260
.create158:
%ifdef SHELL54
 cmp ebp,3
 jb .create159
 mov ecx,440
 mov edx,300
 cmp ebp,9
 jne .not_cal168
 mov ecx,254
 mov edx,260
 jmp .create159
.not_cal168:
 cmp ebp,DISPLAY_KIND359
 jne .mdi_size359
 mov edx,424
 mov edi,[comp_width259]
 sub edi,ecx
 jc .create159
 cmp eax,edi
 jbe .clamp_display_y359
 mov eax,edi
.clamp_display_y359:
 mov edi,[comp_work_h352]
 sub edi,edx
 jc .create159
 cmp ebx,edi
 jbe .create159
 mov ebx,edi
 jmp .create159
.mdi_size359:
 cmp ebp,17
 jb .not_ide_size240
 mov eax,26
 mov ebx,20
 mov ecx,748
 mov edx,522
 jmp .create159
.not_ide_size240:
 cmp ebp,6
 jne .not_exp168
 mov eax,64
 mov ebx,64
 mov ecx,580
 mov edx,400
.not_exp168:
 cmp ebp,5
 jne .not_reg374
 mov ecx,560
 jmp .create159
.not_reg374:
 cmp ebp,8
 jne .create159
 mov edx,360
.create159:
 ; Keep cascaded windows inside the usable desktop.
 mov edi,[comp_width259]
 sub edi,ecx
 cmp eax,edi
 jbe .clamp_y238
 mov eax,edi
.clamp_y238:
 mov edi,[comp_work_h352]
 sub edi,edx
 cmp ebx,edi
 jbe .clamped238
 mov ebx,edi
.clamped238:
%endif
 call wm_create
 pop edi
 jc .done
 mov [sm_window_bodies155+eax*4-4],edi
 mov edx,ebp
 mov [sm_window_kind155+eax-1],dl
%ifndef SHELL54
 mov dword [sm_text_len155+eax*4-4],0
 mov ecx,eax
 dec ecx
 shl ecx,9
 mov byte [sm_text_buffers155+ecx],0
%endif
 mov ecx,eax
 dec ecx
 shl ecx,4
%ifndef SHELL54
 mov dword [sm_calc_states155+ecx],0
 mov dword [sm_calc_states155+ecx+4],0
 mov dword [sm_calc_states155+ecx+8],0
 mov dword [sm_calc_states155+ecx+12],0
%endif
 inc dword [sm_cascade155]
 cmp dword [sm_cascade155],9
 jb .created
 mov dword [sm_cascade155],0
.created: call ed_reset158
%ifdef SHELL54
 call panel_reset159
%endif
 call wm_geometry_dirty
.done:
%ifdef SHELL54
 ; Never leak a pending catalog descriptor after a failed allocation.
 cmp byte [wdm_ready153],1
 jne .cleared160
 xor edi,edi
 call ul_launch160
.cleared160:
%endif
 popad
 ret

; Generic client: EBP handle, EDI record. Draw lines from a zero-terminated
; list of zero-terminated strings. Current local surface clips all pixels.
wm_extra_draw155:
 pushad
%ifdef SHELL54
 call panel_draw159
 jc .done
%endif
 mov eax,4
 mov ebx,44
 mov ecx,[gfx_width]
 sub ecx,8
 mov esi,[gfx_height]
 sub esi,48
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 call wm_sunken
 cmp byte [sm_window_kind155+ebp-1],1
 jne .calculator
%ifndef SHELL54
 call sm_text_draw155
%endif
 jmp .done
.calculator:
 cmp byte [sm_window_kind155+ebp-1],2
 jne .body
%ifndef SHELL54
 call sm_calc_draw155
%endif
 jmp .done
.body:
 mov edi,[sm_window_bodies155+ebp*4-4]
 test edi,edi
 jz .done
 mov ebx,53
.line:
 mov esi,[edi]
 test esi,esi
 jz .done
 mov eax,12
 mov ecx,[gfx_width]
 sub ecx,8
 xor edx,edx
 call ui_menu_normal
 add ebx,20
 add edi,4
 cmp ebx,[gfx_height]
 jb .line
.done: popad
 ret

; Additional lightweight clients: per-window scratchpad and keyboard
; integer calculator. They have no shared editing/calculation state.
; All input comes from the existing focus and common keyboard queue.
sm_extra_key155:
 pushad
 mov ebp,[wm_focus]
 cmp ebp,4
 jb .pass
 mov eax,ebp
 call wm_get
 jc .pass
 mov edi,[esp] ; saved event pointer, not the window record
 test dword [edi+12],1
 jz .key_press357
%ifdef SHELL54
 cmp byte [sm_window_kind155+ebp-1],5
 je .send_release382
 cmp byte [sm_window_kind155+ebp-1],HOSTWIN_KIND359
 jb .used
.send_release382:
 call panel_key159
%endif
 jmp .used
.key_press357:
 mov eax,[edi+8]
%ifdef SHELL54
 call panel_key159
 jc .used
%endif
 cmp byte [sm_window_kind155+ebp-1],1
 jne .calc
%ifndef SHELL54
 call sm_text_key155
%endif
 jmp .used
.calc:
 cmp byte [sm_window_kind155+ebp-1],2
 jne .used
%ifndef SHELL54
 call sm_calc_key155
%endif
.used: popad
 stc
 ret
.pass: popad
 clc
 ret

; EBP live extra handle, EAX ASCII. Backspace, newline, printable text.
%ifndef SHELL54
sm_text_key155:
 pushad
 mov ecx,[sm_text_len155+ebp*4-4]
 mov edi,ebp
 dec edi
 shl edi,9
 add edi,sm_text_buffers155
 cmp eax,8
 je .backspace
 cmp eax,13
 je .newline
 cmp eax,32
 jb .done
 cmp eax,126
 ja .done
 jmp .append
.newline: mov eax,10
.append:
 cmp ecx,511
 jae .done
 mov [edi+ecx],al
 inc ecx
 jmp .changed
.backspace:
 test ecx,ecx
 jz .done
 dec ecx
.changed:
 mov byte [edi+ecx],0
 mov [sm_text_len155+ebp*4-4],ecx
 mov eax,ebp
 call wm_geometry_dirty
.done: popad
 ret

sm_text_draw155:
 pushad
 mov eax,12
 mov ebx,49
 mov ecx,[gfx_width]
 sub ecx,8
 mov esi,sm_text_hint155
 mov dx,WIN95_SHADOW
 call ui_menu_normal
 mov ebx,70
 mov esi,ebp
 dec esi
 shl esi,9
 add esi,sm_text_buffers155
 mov eax,[gfx_width]
 sub eax,24
 xor edx,edx
 mov ecx,3
 div ecx
 cmp eax,127
 jbe .width
 mov eax,127
.width:
 test eax,eax
 jz .done
 mov ebp,eax
 cld
.line:
 mov eax,[gfx_height]
 sub eax,16
 cmp ebx,eax
 jae .done
 mov edi,sm_text_line155
 xor ecx,ecx
.copy:
 lodsb
 test al,al
 jz .last
 cmp al,10
 je .render
 stosb
 inc ecx
 mov byte [edi],0
 push esi
 mov esi,sm_text_line155
 call ui_menu_width153
 pop esi
 mov edx,[gfx_width]
 sub edx,24
 cmp eax,edx
 jbe .fit156
 cmp ecx,1
 jbe .render
 dec edi
 dec esi
 jmp .render
.fit156:
 cmp ecx,ebp
 jb .copy
 jmp .render
.last:
 dec esi ; leave terminator for the stop check after rendering
.render:
 mov byte [edi],0
 push esi
 mov esi,sm_text_line155
 mov eax,12
 xor edx,edx
 mov ecx,[gfx_width]
 sub ecx,8
 call ui_menu_normal
 pop esi
 cmp byte [esi],0
 je .done
 add ebx,16
 jmp .line
.done: popad
 ret

%endif
; State: value, accumulator, pending operator, flags (1=start new input,
; 2=error). Signed 32-bit arithmetic with overflow and zero checks.
%ifndef SHELL54
sm_calc_key155:
 pushad
 mov edi,ebp
 dec edi
 shl edi,4
 add edi,sm_calc_states155
 cmp eax,'c'
 je .clear
 cmp eax,'C'
 je .clear
 cmp eax,'0'
 jb .op
 cmp eax,'9'
 ja .op
 sub eax,'0'
 mov edx,eax
 cmp dword [edi+12],2
 jne .digit
 mov dword [edi+4],0
 mov dword [edi+8],0
.digit:
 cmp dword [edi+12],0
 je .append
 mov dword [edi],0
 mov dword [edi+12],0
.append:
 mov eax,[edi]
 imul eax,10
 jo .error
 add eax,edx
 jo .error
 mov [edi],eax
 jmp .changed
.op:
 cmp eax,13
 jne .is_operator
 mov eax,'='
.is_operator:
 cmp eax,'+'
 je .valid
 cmp eax,'-'
 je .valid
 cmp eax,'*'
 je .valid
 cmp eax,'/'
 je .valid
 cmp eax,'='
 jne .done
.valid:
 cmp dword [edi+12],2
 je .done
 mov ebx,eax
 mov ecx,[edi+8]
 test ecx,ecx
 jz .pending
 cmp dword [edi+12],1
 je .pending
 mov eax,[edi+4]
 mov edx,[edi]
 cmp ecx,'+'
 jne .subtract
 add eax,edx
 jo .error
 jmp .result
.subtract:
 cmp ecx,'-'
 jne .multiply
 sub eax,edx
 jo .error
 jmp .result
.multiply:
 cmp ecx,'*'
 jne .divide
 imul eax,edx
 jo .error
 jmp .result
.divide:
 test edx,edx
 jz .error
 cmp eax,0x80000000
 jne .safe_div
 cmp edx,-1
 je .error
.safe_div:
 mov ecx,edx
 cdq
 idiv ecx
.result: mov [edi],eax
.pending:
 mov eax,[edi]
 mov [edi+4],eax
 cmp ebx,'='
 jne .set_operator
 xor ebx,ebx
.set_operator:
 mov [edi+8],ebx
 mov dword [edi+12],1
 jmp .changed
.clear:
 mov dword [edi],0
 mov dword [edi+4],0
 mov dword [edi+8],0
 mov dword [edi+12],0
 jmp .changed
.error: mov dword [edi+12],2
.changed:
 mov eax,ebp
 call wm_geometry_dirty
.done: popad
 ret

sm_calc_draw155:
 pushad
 mov eax,12
 mov ebx,54
 mov ecx,[gfx_width]
 sub ecx,24
 mov esi,32
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_sunken
 mov edi,ebp
 dec edi
 shl edi,4
 add edi,sm_calc_states155
 cmp dword [edi+12],2
 je .error
 mov eax,[edi]
 call sm_signed_text155
 mov esi,sm_calc_text155
 jmp .value
.error: mov esi,sm_calc_error155
.value:
 mov eax,20
 mov ebx,62
 mov ecx,[gfx_width]
 sub ecx,20
 xor edx,edx
 call ui_title_text
 mov eax,12
 mov ebx,96
 mov ecx,[gfx_width]
 sub ecx,8
 mov esi,sm_calc_hint155
 call ui_menu_normal
 popad
 ret

; Convert signed EAX to a terminated decimal string without signed
; overflow for INT_MIN. The scratch buffer is used synchronously.
sm_signed_text155:
 pushad
 mov edi,sm_calc_text155+15
 mov byte [edi],0
 mov ebx,eax
 test eax,eax
 jns .digits
 neg eax
.digits:
 mov ecx,10
.next:
 xor edx,edx
 div ecx
 add dl,'0'
 dec edi
 mov [edi],dl
 test eax,eax
 jnz .next
 test ebx,ebx
 jns .copy
 dec edi
 mov byte [edi],'-'
.copy:
 mov esi,edi
 mov edi,sm_calc_text155
 cld
.copy_next:
 lodsb
 stosb
 test al,al
 jnz .copy_next
 popad
 ret

%endif

; Stage 155 Start menu. Paint on the desktop composition target (no new
; panel-sized allocations). Rotate the system font, with old bitmap fallback.
sh_brand155:
 pushad
 mov eax,SM155_X+2
 mov ebx,[comp_work_h352]
 sub ebx,SM155_H-2
 mov ecx,28
 mov esi,SM155_H-4
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 cmp byte [COMP_BRAND_READY157],1
 jne .old156
 mov eax,SM155_X+4
 mov ebx,[comp_work_h352]
 sub ebx,SM155_H-6
 mov ecx,24
 mov esi,240
 mov ebp,COMP_BRAND157
 mov dx,0xffe0
 call gfx_alpha_mask
 popad
 ret
.old156:
 cmp byte [ui_font_ready],1
 jne .bitmap156
 mov eax,COMP_MENU_TEXT
 mov ecx,120
 mov esi,16
 mov dx,WIN95_ACTIVE_TITLE
 call comp_element_begin
 xor eax,eax
 xor ebx,ebx
 mov ecx,120
 mov esi,sh_vertical
 mov dx,0xffe0
 call ui_title_text
 mov eax,[comp_saved_target]
 mov [gfx_base],eax
 mov eax,[comp_saved_target+4]
 mov [gfx_pitch],eax
 mov eax,[comp_saved_target+8]
 mov [gfx_width],eax
 mov eax,[comp_saved_target+12]
 mov [gfx_height],eax
 mov edi,COMP_MENU_TEXT
 mov eax,SM155_X+8
 mov ebp,16
.ttfrow156:
 mov ebx,[comp_work_h352]
 sub ebx,12
 mov ecx,120
.ttfpixel156:
 mov dx,[edi]
 cmp dx,WIN95_ACTIVE_TITLE
 je .ttfskip156
 push ecx
 mov ecx,1
 mov esi,2
 call gfx_fillrect
 pop ecx
.ttfskip156:
 add edi,2
 sub ebx,2
 loop .ttfpixel156
 inc eax
 dec ebp
 jnz .ttfrow156
 popad
 ret
.bitmap156:
 mov eax,COMP_MENU_TEXT
 mov ecx,90
 mov esi,7
 mov dx,WIN95_ACTIVE_TITLE
 call comp_element_begin
 xor eax,eax
 xor ebx,ebx
 mov esi,sh_vertical
 mov dx,0xffe0
 call gfx_textout
 mov eax,[comp_saved_target]
 mov [gfx_base],eax
 mov eax,[comp_saved_target+4]
 mov [gfx_pitch],eax
 mov eax,[comp_saved_target+8]
 mov [gfx_width],eax
 mov eax,[comp_saved_target+12]
 mov [gfx_height],eax
 mov edi,COMP_MENU_TEXT
 mov eax,SM155_BRAND_X
 mov ebp,7
.row:
 mov ebx,[comp_work_h352]
 sub ebx,12
 mov ecx,90
.pixel:
 cmp word [edi],0xffe0
 jne .skip
 push ecx
 mov ecx,2
 mov esi,2
 mov dx,0xffe0
 call gfx_fillrect
 pop ecx
.skip:
 add edi,2
 sub ebx,2
 loop .pixel
 add eax,2
 dec ebp
 jnz .row
 popad
 ret

; Draw one panel, EBP level. Layout and hit-test use identical constants.
sm_draw_panel155:
 pushad
 call sm_panel155
 jc .done
 ; locals: origin x, y, width, row height, table, selection.
 push eax
 push ebx
 push ecx
 push esi
 push edi
 xor edx,edx
 cmp ebp,0
 jne .sub_sel
 movzx edx,byte [sh_hover]
 jmp .selection
.sub_sel:
 cmp ebp,1
 jne .third_sel
 mov edx,[sm_sub_sel155]
 jmp .selection
.third_sel: mov edx,[sm_third_sel155]
.selection:
 push edx
 test ebp,ebp
 jz .rows
 sub eax,2
 sub ebx,2
 add ecx,4
 imul esi,[edi]
 add esi,4
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
.rows:
 xor ebp,ebp
.row:
 mov edi,[esp+4]
 cmp ebp,[edi]
 jae .finish
 mov eax,[esp+20]
 mov ebx,ebp
 imul ebx,[esp+8]
 add ebx,[esp+16]
 mov ecx,[esp+12]
 mov esi,[esp+8]
 mov dx,WIN95_FACE
 lea edi,[edi+4]
 imul edx,ebp,12
 add edi,edx
 mov dx,WIN95_FACE
 lea edx,[ebp+1]
 cmp edx,[esp]
 jne .face
 cmp dword [edi+8],0
 je .face
 mov dx,WIN95_ACTIVE_TITLE
 jmp .fill
.face: mov dx,WIN95_FACE
.fill: call gfx_fillrect
 ; Separator before Shutdown (main menu only).
 cmp dword [esp+8],SM155_ROW
 jne .icon
 cmp ebp,6
 jne .icon
 mov esi,1
 mov dx,WIN95_SHADOW
 call gfx_fillrect
 inc ebx
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 dec ebx
.icon:
 add eax,5
 mov ecx,1
 cmp dword [esp+8],SM155_ROW
 jne .small
 mov ecx,2
 add ebx,2
 jmp .draw_icon
.small: add ebx,4
.draw_icon:
 mov edx,[edi+4]
 call sm_icon155
 ; Center text vertically. Disabled entries are deliberately grey.
 mov eax,[esp+20]
 add eax,26
 cmp dword [esp+8],SM155_ROW
 jne .text_x
 add eax,16
.text_x:
 mov ebx,ebp
 imul ebx,[esp+8]
 add ebx,[esp+16]
 mov edx,[esp+8]
 sub edx,16
 shr edx,1
 add ebx,edx
 mov esi,[edi]
 mov ecx,[esp+20]
 add ecx,[esp+12]
 sub ecx,16
 xor edx,edx
 cmp dword [edi+8],0
 jne .enabled
 mov dx,WIN95_SHADOW
 jmp .text
.enabled:
 lea edx,[ebp+1]
 cmp edx,[esp]
 jne .black
 mov dx,WIN95_HIGHLIGHT
 jmp .text
.black: xor edx,edx
.text: call ui_title_text ; 13px instead of 12px
 cmp dword [edi+8],128
 jb .next
 ; Right-facing arrow, drawn in the same foreground color.
 mov eax,[esp+20]
 add eax,[esp+12]
 sub eax,10
 add ebx,4
 mov ecx,1
 mov esi,9
 call gfx_fillrect
 inc eax
 inc ebx
 sub esi,2
 call gfx_fillrect
 inc eax
 inc ebx
 sub esi,2
 call gfx_fillrect
 inc eax
 inc ebx
 sub esi,2
 call gfx_fillrect
 inc eax
 inc ebx
 sub esi,2
 call gfx_fillrect
.next: inc ebp
 jmp .row
.finish: add esp,24
.done: popad
 ret

; Draw shell above windows. Shared taskbar list is rebuilt every full paint.
sh_paint155:
 pushad
 mov eax,COMP_BAR
 mov ecx,[comp_width259]
 mov esi,34
 mov dx,WIN95_FACE
 call comp_element_begin
 xor eax,eax
 xor ebx,ebx
 mov esi,1
 mov dx,WIN95_HIGHLIGHT
 call gfx_fillrect
 mov ebx,[comp_work_h352]
 call comp_element_end
 call sh_start_button157
 call sh_tasks_paint239
 call sh_clock_paint239
 call sh_menu_paint157
 popad
 ret

sh_tasks_paint239:
 pushad
 mov eax,SM155_TASK_X
 mov ebx,[comp_work_h352]
 add ebx,5
 mov ecx,[sm_task_end392]
 sub ecx,SM155_TASK_X
 mov esi,24
 mov dx,WIN95_FACE
 call gfx_fillrect
 call sm_tasks155
 xor ebp,ebp
.tasks:
 cmp ebp,[sm_task_count155]
 jae .page_arrows238
 mov eax,ebp
 imul eax,[sm_task_stride155]
 add eax,SM155_TASK_X
 mov ebx,[comp_work_h352]
 add ebx,5
 mov ecx,[sm_task_stride155]
 sub ecx,6
 mov esi,24
 mov edi,ebp
 add edi,[sm_task_first238]
 movzx edi,byte [sm_task_ids155+edi]
 cmp edi,[wm_focus]
 jne .raised
 call wm_sunken
 jmp .task_content
.raised: call wm_bevel
.task_content:
 push eax
 mov eax,edi
 call sm_window_icon155
 pop eax
 add eax,4
 mov ebx,[comp_work_h352]
 add ebx,9
 mov ecx,1
 call sm_icon155
 mov eax,edi
 call wm_get
 jc .task_next
 mov esi,[edi+WM_TITLE]
 mov eax,ebp
 imul eax,[sm_task_stride155]
 add eax,SM155_TASK_X+22
 mov ecx,eax
 add ecx,[sm_task_stride155]
 sub ecx,30
 xor edx,edx
 call ui_title_text
.task_next:
 inc ebp
 jmp .tasks
.page_arrows238:
 cmp dword [sm_task_total238],12
 jbe .clock
 mov eax,[sm_task_end392]
 sub eax,40
 mov ebx,[comp_work_h352]
 add ebx,5
 mov ecx,19
 mov esi,24
 call wm_bevel
 add eax,4
 add ebx,7
 call sm_left_arrow155
 mov eax,[sm_task_end392]
 sub eax,20
 mov ebx,[comp_work_h352]
 add ebx,5
 mov ecx,19
 mov esi,24
 call wm_bevel
 add eax,4
 add ebx,7
 call sm_right_arrow155
.clock:
 popad
 ret

sh_clock_paint239:
 pushad
%ifdef RDP_TRAY280
 ; The clock and the RDP button own disjoint rectangles.
 mov eax,[comp_width259]
 sub eax,54
 mov ecx,50
%else
 mov eax,[comp_width259]
 sub eax,102
 mov ecx,98
%endif
 mov ebx,[comp_work_h352]
 add ebx,5
 mov esi,24
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_sunken
%ifdef RDP_TRAY280
 mov eax,[comp_width259]
 sub eax,49
 mov ecx,[comp_width259]
 sub ecx,7
 add ebx,4
%else
 add eax,12
 add ebx,4
 mov ecx,[comp_width259]
 sub ecx,10
%endif
 mov esi,sm_clock155
 xor edx,edx
 call ui_menu_normal
%ifdef RDP_TRAY280
 ; Last element in both the full and the partial taskbar paths.
 call rdp_icon279
%endif
 popad
 ret

; Isolated shell overlays: don't rebuild the task list on a Start hover.
sh_start_button157:
 pushad
 mov eax,4
 mov ebx,[comp_work_h352]
 add ebx,5
 mov ecx,80
 mov esi,24
 mov dx,WIN95_FACE
 call gfx_fillrect
 cmp byte [sh_menu],0
 jne .start_down
 call wm_bevel
 jmp .start_content
.start_down: call wm_sunken
.start_content:
 mov eax,8
 mov ebx,[comp_work_h352]
 add ebx,9
 mov edx,SM_ICON_START
 mov ecx,1
 call sm_icon155
 mov eax,27
 mov ebx,[comp_work_h352]
 add ebx,9
 mov ecx,81
 mov esi,sm_start_title155
 xor edx,edx
 call ui_title_text
 popad
 ret

sh_menu_paint157:
 pushad
 cmp byte [sh_menu],1
 jne .done
 mov eax,SM155_X
 mov ebx,[comp_work_h352]
 sub ebx,SM155_H
 mov ecx,SM155_W
 mov esi,SM155_H
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 call sh_brand155
 xor ebp,ebp
 call sm_draw_panel155
 inc ebp
 call sm_draw_panel155
 inc ebp
 call sm_draw_panel155
.done: popad
 ret

; RTC time (HH:MM). Read once per second, repaint only when the minute
; changes, and never invalidate a cached drag frame during a capture.
sh_clock_tick155:
 pushad
%ifdef RDP_TRAY280
 call rdp_check280
%endif
 cmp byte [gfx_active],1
 jne .done
 cmp dword [wm_drag],0
 jne .done
 cmp dword [wm_resize_id],0
 jne .done
 mov eax,[timer_ticks]
 mov ebx,eax
 sub eax,[sm_clock_tick155]
 cmp eax,100
 jb .done
 mov [sm_clock_tick155],ebx
 call rtc_read
 jc .done
 movzx ecx,byte [rtc_data+6]
 movzx eax,byte [rtc_data+2]
 mov ebp,eax
 and eax,127
 test ecx,4
 jnz .hour_binary
 call sm_bcd155
.hour_binary:
 test ecx,2
 jnz .hour_ok
 cmp eax,12
 jne .not_noon
 xor eax,eax
.not_noon:
 test ebp,128
 jz .hour_ok
 add eax,12
.hour_ok:
 cmp eax,23
 ja .done
 mov edi,sm_clock_new155
 call sm_two_digits155
 inc edi
 movzx eax,byte [rtc_data+1]
 test ecx,4
 jnz .min_binary
 call sm_bcd155
.min_binary:
 cmp eax,59
 ja .done
 call sm_two_digits155
 mov eax,[sm_clock_new155]
 cmp eax,[sm_clock155]
 jne .update
 mov al,[sm_clock_new155+4]
 cmp al,[sm_clock155+4]
 je .done
.update:
 mov eax,[sm_clock_new155]
 mov [sm_clock155],eax
 mov al,[sm_clock_new155+4]
 mov [sm_clock155+4],al
%ifdef SHELL54
 mov edx,2
 call task_mark239
%else
 mov byte [comp_dirty],1
%endif
.done: popad
 ret

sm_bcd155:
 push edx
 mov edx,eax
 and eax,15
 shr edx,4
 imul edx,10
 add eax,edx
 pop edx
 ret
; EAX 0..99, EDI output, advances EDI by two, preserves ECX.
sm_two_digits155:
 push ecx
 cld
 xor edx,edx
 mov ecx,10
 div ecx
 add al,'0'
 add dl,'0'
 stosb
 mov al,dl
 stosb
 pop ecx
 ret

; Switcher: 4 columns of 32x32 icons, up to 3 rows. Keep the requested
; fixed 32px label clipping. Stage 154's keyboard state machine is retained.
wm_switch_draw155:
 pushad
 cmp byte [wm_switch_active154],1
 jne .done
 mov eax,[wm_switch_selected154]
 xor edx,edx
 mov ecx,12
 div ecx
 imul eax,12
 mov [sm_switch_first238],eax
 mov ecx,[wm_switch_count154]
 sub ecx,eax
 cmp ecx,12
 jbe .count238
 mov ecx,12
.count238:
 mov [sm_switch_visible238],ecx
 mov eax,ecx
 add eax,SM155_COLS-1
 shr eax,2
 imul eax,SM155_TS_ROW
 add eax,54
 mov [sm_switch_h155],eax
 mov ebx,[comp_work_h352]
 sub ebx,eax
 shr ebx,1
 mov [sm_switch_y155],ebx
 mov eax,[comp_width259]
 sub eax,SM155_TS_W
 shr eax,1
 mov [wm_switch_x154],eax
 mov ecx,SM155_TS_W
 mov esi,[sm_switch_h155]
 mov dx,WIN95_FACE
 call gfx_fillrect
 call wm_bevel
 add eax,4
 add ebx,4
 sub ecx,8
 mov esi,21
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_fillrect
 add eax,6
 add ebx,2
 mov ecx,[wm_switch_x154]
 add ecx,SM155_TS_W-8
 mov esi,sm_switch_title155
 mov dx,WIN95_HIGHLIGHT
 call ui_title_text
 ; Sunken icon panel.
 mov eax,[wm_switch_x154]
 add eax,5
 mov ebx,[sm_switch_y155]
 add ebx,28
 mov ecx,SM155_TS_W-10
 mov esi,[sm_switch_h155]
 sub esi,54
 call wm_sunken
 mov ebp,[sm_switch_first238]
.icon:
 mov eax,ebp
 sub eax,[sm_switch_first238]
 cmp eax,[sm_switch_visible238]
 jae .footer
 call sm_switch_cell155
 cmp ebp,[wm_switch_selected154]
 jne .image
 sub eax,4
 sub ebx,4
 mov ecx,40
 mov esi,40
 mov dx,WIN95_ACTIVE_TITLE
 call gfx_rectangle
 inc eax
 inc ebx
 sub ecx,2
 sub esi,2
 call gfx_rectangle
 add eax,3
 add ebx,3
.image:
 push eax
 movzx eax,byte [wm_switch_ids154+ebp]
 call sm_window_icon155
 pop eax
 mov ecx,2
 call sm_icon155
 movzx eax,byte [wm_switch_ids154+ebp]
 call wm_get
 jc .next
 mov esi,[edi+WM_TITLE]
 call sm_switch_cell155
 add ebx,34
 mov ecx,eax
 add ecx,32
 xor edx,edx
 call ui_menu_normal
.next: inc ebp
 jmp .icon
.footer:
 ; Fixed width footer with 2-digit current index / count and navigation.
 mov edi,sm_switch_count_text155+7
 mov eax,[wm_switch_selected154]
 inc eax
 call sm_three_digits238
 mov edi,sm_switch_count_text155+14
 mov eax,[wm_switch_count154]
 call sm_three_digits238
 mov eax,[wm_switch_x154]
 add eax,10
 mov ebx,[sm_switch_y155]
 add ebx,[sm_switch_h155]
 sub ebx,21
 mov ecx,eax
 add ecx,230
 mov esi,sm_switch_count_text155
 xor edx,edx
 call ui_menu_normal
 mov eax,[wm_switch_x154]
 add eax,270
 sub ebx,1
 mov ecx,20
 mov esi,18
 call wm_bevel
 add eax,5
 add ebx,4
 mov ecx,10
 mov esi,10
 xor edx,edx
 call sm_left_arrow155
 add eax,17
 sub ebx,4
 mov ecx,20
 mov esi,18
 call wm_bevel
 add eax,5
 add ebx,4
 call sm_right_arrow155
.done: popad
 ret

; EBP entry index -> EAX icon x, EBX icon y. Preserves other registers.
sm_three_digits238:
 cld
 push ecx
 xor edx,edx
 mov ecx,100
 div ecx
 add al,'0'
 stosb
 mov eax,edx
 pop ecx
 jmp sm_two_digits155

sm_switch_cell155:
 mov eax,ebp
 sub eax,[sm_switch_first238]
 and eax,SM155_COLS-1
 imul eax,SM155_CELL
 add eax,[wm_switch_x154]
 add eax,30
 mov ebx,ebp
 sub ebx,[sm_switch_first238]
 shr ebx,2
 imul ebx,SM155_TS_ROW
 add ebx,[sm_switch_y155]
 add ebx,34
 ret

sm_left_arrow155:
 pushad
 mov ecx,1
 mov esi,1
 add ebx,4
 xor edx,edx
 call gfx_fillrect
 inc eax
 dec ebx
 add esi,2
 call gfx_fillrect
 inc eax
 dec ebx
 add esi,2
 call gfx_fillrect
 inc eax
 dec ebx
 add esi,2
 call gfx_fillrect
 inc eax
 dec ebx
 add esi,2
 call gfx_fillrect
 popad
 ret

sm_right_arrow155:
 pushad
 mov ecx,1
 mov esi,9
 xor edx,edx
 call gfx_fillrect
 inc eax
 inc ebx
 sub esi,2
 call gfx_fillrect
 inc eax
 inc ebx
 sub esi,2
 call gfx_fillrect
 inc eax
 inc ebx
 sub esi,2
 call gfx_fillrect
 inc eax
 inc ebx
 sub esi,2
 call gfx_fillrect
 popad
 ret

; On fresh mouse-down select an icon or footer arrow, but never activate
; the task. Alt release remains the only commit operation.
wm_switch_pointer155:
 pushad
 test dword [edi+12],1
 jz .done
 cmp dword [wm_button],0
 jne .done
 mov eax,[gfx_cursor_x]
 sub eax,[wm_switch_x154]
 cmp eax,SM155_TS_W
 jae .done
 mov ebx,[gfx_cursor_y]
 sub ebx,[sm_switch_y155]
 cmp ebx,[sm_switch_h155]
 jae .done
 mov ecx,[sm_switch_h155]
 sub ecx,22
 cmp ebx,ecx
 jb .icons
 cmp eax,270
 jb .done
 cmp eax,290
 jb .previous
 cmp eax,292
 jb .done
 cmp eax,312
 jae .done
 mov eax,[wm_switch_selected154]
 inc eax
 cmp eax,[wm_switch_count154]
 jb .save
 xor eax,eax
 jmp .save
.previous:
 mov eax,[wm_switch_selected154]
 test eax,eax
 jnz .dec
 mov eax,[wm_switch_count154]
.dec: dec eax
 jmp .save
.icons:
 mov ebp,[sm_switch_first238]
.scan:
 mov eax,ebp
 sub eax,[sm_switch_first238]
 cmp eax,[sm_switch_visible238]
 jae .done
 call sm_switch_cell155
 mov ecx,[gfx_cursor_x]
 sub ecx,eax
 cmp ecx,32
 jae .next
 mov ecx,[gfx_cursor_y]
 sub ecx,ebx
 cmp ecx,50
 jae .next
 mov eax,ebp
 jmp .save
.next: inc ebp
 jmp .scan
.save: mov [wm_switch_selected154],eax
 mov byte [comp_dirty],1
.done: popad
 ret

%ifdef SHELL54
%include "desktopicons237.asm"
%else
; Four desktop shortcuts (2 columns, 2 rows). Hit rectangles are behind
; all live windows. Network and Recycle Bin are informational clients.
; EBP 0..3 -> x,y, EDI row data.
sm_desktop_cell155:
 mov eax,ebp
 and eax,1
 imul eax,104
 add eax,12
 mov ebx,ebp
 shr ebx,1
 imul ebx,88
 add ebx,14
 imul edi,ebp,16
 add edi,sm_desktop_items155
 ret

desktop_icons155:
 pushad
 xor ebp,ebp
.loop:
 call sm_desktop_cell155
 add eax,32
 mov edx,[edi]
 mov ecx,2
 call sm_icon155
 call sm_desktop_cell155
 add ebx,34
 mov esi,[edi+4]
 mov ecx,eax
 add ecx,100
 mov dx,WIN95_HIGHLIGHT
 call ui_menu_normal
 add ebx,15
 mov esi,[edi+8]
 call ui_menu_normal
 inc ebp
 cmp ebp,4
 jb .loop
 popad
 ret

desktop_shortcut155:
 pushad
 xor ebp,ebp
.loop:
 call sm_desktop_cell155
 mov ecx,[gfx_cursor_x]
 sub ecx,eax
 cmp ecx,100
 jae .next
 mov ecx,[gfx_cursor_y]
 sub ecx,ebx
 cmp ecx,67
 jae .next
 lea eax,[ebp+0x101]
 call wm_double_click
 jnc .used
 mov eax,[edi+12]
 call sm_action155
.used: popad
 stc
 ret
.next: inc ebp
 cmp ebp,4
 jb .loop
 popad
 clc
 ret

%endif

; Main and child menus. Action 0 disabled, 1..7 actual commands,
; 128+group opens a submenu. All labels and icon IDs remain separate data.
sm_desktop_items155:
 dd SM_ICON_SHUTDOWN,sm_my155,sm_computer155,2
 dd SM_ICON_DOCUMENTS,sm_my155,sm_docs155,2
 dd SM_ICON_NETWORK,sm_network155,sm_neighborhood155,8
 dd SM_ICON_RECYCLE,sm_recycle155,sm_bin155,9
sm_my155 db 'My',0
sm_computer155 db 'Computer',0
sm_docs155 db 'Documents',0
sm_network155 db 'Network',0
sm_neighborhood155 db 'Neighborhood',0
sm_recycle155 db 'Recycle',0
sm_bin155 db 'Bin',0
sm_network_title155 db 'Network Neighborhood',0
sm_recycle_title155 db 'Recycle Bin',0
sm_network_body155 dd sm_network_line1,sm_network_line2,0
sm_network_line1 db 'Network Neighborhood',0
sm_network_line2 db 'Network browsing is not installed.',0
sm_recycle_body155 dd sm_recycle_line1,sm_recycle_line2,0
sm_recycle_line1 db 'Recycle Bin',0
sm_recycle_line2 db 'No recycle-bin storage service installed.',0
sm_group_tables155 dd sm_main155,sm_programs155,sm_documents155,sm_settings155,sm_find155,sm_run155,sm_accessories155,sm_startup155
sm_main155 dd 7
 dd sm_programs_name155,SM_ICON_PROGRAMS,129
 dd sm_documents_name155,SM_ICON_DOCUMENTS,130
 dd sm_settings_name155,SM_ICON_SETTINGS,131
 dd sm_find_name155,SM_ICON_FIND,132
 dd sm_help_name155,SM_ICON_HELP,5
 dd sm_run_name155,SM_ICON_RUN,133
%ifdef SHELL54
 dd sm_shutdown_name155,SM_ICON_SHUTDOWN,16
%else
 dd sm_shutdown_name155,SM_ICON_SHUTDOWN,0
%endif
%ifdef SHELL54
sm_programs155 dd 8
%else
sm_programs155 dd 6
%endif
 dd sm_accessories_name155,SM_ICON_PROGRAMS,134
 dd sm_startup_name155,SM_ICON_PROGRAMS,135
 dd sm_console_name155,SM_ICON_CONSOLE,1
 dd sm_explorer_name155,SM_ICON_EXPLORER,2
 dd sm_text_name155,SM_ICON_TEXT,10
%ifdef SHELL54
 dd sm_paint_name155,SM_ICON_PAINT,19
%else
 dd sm_paint_name155,SM_ICON_PAINT,0
%endif
%ifdef SHELL54
 dd sm_ide_name240,SM_ICON_PROGRAMS,17
 dd sm_hostwin_name357,SM_ICON_WINDOW,21
sm_hostwin_name357 db 'Win32 Controls Demo',0
sm_ide_name240 db 'dBASE Project Manager',0
%endif
sm_documents155 dd 1,sm_browse_name155,SM_ICON_DOCUMENTS,2
%ifdef SHELL54
sm_settings155 dd 4,sm_control_name155,SM_ICON_SETTINGS,3,sm_font_name155,SM_ICON_FONT,4,sm_reg_name160,SM_ICON_SETTINGS,12,sm_display350_name,SM_ICON_SETTINGS,20
sm_display350_name db 'Display Settings',0
sm_reg_name160 db 'Registry Editor',0
%else
sm_settings155 dd 2,sm_control_name155,SM_ICON_SETTINGS,3,sm_font_name155,SM_ICON_FONT,4
%endif
sm_find155 dd 2,sm_browse_name155,SM_ICON_EXPLORER,2,sm_search_name155,SM_ICON_FIND,0
sm_run155 dd 6,sm_console_name155,SM_ICON_CONSOLE,1,sm_explorer_name155,SM_ICON_EXPLORER,2,sm_font_name155,SM_ICON_FONT,4,sm_window_name155,SM_ICON_WINDOW,7,sm_text_name155,SM_ICON_TEXT,10,sm_calc_name155,SM_ICON_CALCULATOR,11
%ifdef SHELL54
sm_accessories155 dd 8
 dd sm_wordpad_name367,SM_ICON_TEXT,22
%else
sm_accessories155 dd 7
%endif
 dd sm_font_name155,SM_ICON_FONT,4,sm_info_name155,SM_ICON_INFO,6,sm_window_name155,SM_ICON_WINDOW,7,sm_calc_name155,SM_ICON_CALCULATOR,11,sm_help_name155,SM_ICON_HELP,5,sm_volume190,SM_ICON_SETTINGS,14,sm_print207,SM_ICON_SETTINGS,15
%ifdef SHELL54
sm_wordpad_name367 db 'WordPad',0
%endif
sm_startup155 dd 1,sm_empty_name155,SM_ICON_PROGRAMS,0
sm_programs_name155 db 'Program',0
sm_documents_name155 db 'Documents',0
sm_settings_name155 db 'Settings',0
sm_find_name155 db 'Find ...',0
sm_help_name155 db 'Help',0
sm_run_name155 db 'Run...',0
sm_shutdown_name155 db 'Shut Down ...',0
sm_accessories_name155 db 'Accessories',0
sm_startup_name155 db 'StartUp',0
sm_console_name155 db 'DOS Prompt',0
sm_explorer_name155 db 'Explorer',0
sm_text_name155 db 'Text Editor',0
sm_paint_name155 db 'Paint',0
sm_browse_name155 db 'Browse Documents',0
sm_control_name155 db 'Control Panel',0
sm_font_name155 db 'Font Viewer',0
sm_search_name155 db 'Files or Folders...',0
sm_info_name155 db 'System Information',0
sm_window_name155 db 'New Window',0
sm_calc_name155 db 'Calculator',0
sm_volume190 db 'Volume Control',0
sm_print207 db 'Print Manager',0
sm_empty_name155 db '(Empty)',0
sm_start_title155 db 'Start',0
sm_help_title155 db 'ReactOS DE Help',0
sm_info_title155 db 'System Information',0
sm_window_title155 db 'New Window',0
sm_help_body155 dd sm_help_line1,sm_help_line2,sm_help_line3,sm_help_line4,sm_help_line5,0
sm_info_body155 dd sm_info_line1,sm_info_line2,sm_info_line3,sm_info_line4,0
sm_window_body155 dd sm_window_line1,sm_window_line2,sm_window_line3,0
sm_help_line1 db 'ReactOS DE 2026',0
sm_help_line2 db 'Start - select a program or submenu.',0
sm_help_line3 db 'Alt+Tab - select a window; release Alt.',0
sm_help_line4 db 'Double click title to maximize or restore.',0
sm_help_line5 db 'Mouse wheel scrolls the console.',0
sm_info_line1 db 'ReactOS DE 2026 / IA-32',0
sm_info_line2 db 'Desktop: RGB565',0
%ifdef SHELL54
sm_info_line3 db 'Window slots: 128 (3 reserved)',0
%else
sm_info_line3 db 'Window slots: 12 (3 reserved)',0
%endif
sm_info_line4 db 'WDM policy host / kernel compositor',0
sm_window_line1 db 'ReactOS DE 2026',0
sm_window_line2 db 'Independent desktop window.',0
sm_window_line3 db 'Move, resize, minimize or close.',0
%ifndef SHELL54
sm_calc_hint155 db 'Type digits, + - * / =, or C to clear.',0
sm_calc_error155 db 'Error (overflow or division by zero)',0
%endif
sm_text_hint155 db 'Scratchpad (511 characters; no disk save)',0
sm_switch_title155 db 'Alt+Tab - Switch To Window',0
sm_switch_count_text155 db 'Window 000 of 000',0
sm_switch_first238 dd 0
sm_switch_visible238 dd 0
sm_clock155 db '--:--',0
sm_clock_new155 db '--:--',0
align 4
sm_sub155 dd 0
sm_third155 dd 0
sm_sub_sel155 dd 0
sm_third_sel155 dd 0
sm_sub_y155 dd 0
sm_third_y155 dd 0
sm_key_level155 dd 1
sm_task_end392 dd SM155_TASK_END
sm_task_count155 dd 0
sm_task_stride155 dd 150
sm_task_total238 dd 0
sm_task_first238 dd 0
sm_task_focus238 dd -1
sm_task_ids155 times WM_MAX155 db 0
sm_cascade155 dd 0
sm_window_bodies155 times WM_MAX155 dd 0
sm_window_kind155 times WM_MAX155 db 0
align 4
%ifndef SHELL54
sm_text_len155 times WM_MAX155 dd 0
sm_text_buffers155 times WM_MAX155*512 db 0
%endif
%ifndef SHELL54
sm_calc_states155 times WM_MAX155*16 db 0
%endif
sm_text_line155 times 128 db 0
%ifndef SHELL54
sm_calc_text155 times 16 db 0
%endif
sm_switch_y155 dd 0
sm_switch_h155 dd 0
sm_clock_tick155 dd 0
%include "starticons155.inc"

%ifdef SHELL54
%include "modal221.asm"
%include "savefile362.asm"
%endif

%ifdef SHELL54
align 4
sm_app_names160 dd sm_cmd160,sm_exp160,sm_set160,sm_font160,sm_help160,sm_sys160,sm_win160,sm_net160,sm_rec160,sm_edit160,sm_calc160,sm_reg160,sm_vol160,sm_print160,sm_ide240,sm_paint247,sm_display350_exe,sm_hostwin_exe357,sm_wordpad_exe367
sm_wordpad_exe367 db 'WORDPAD.EXE',0
sm_hostwin_exe357 db 'HWNDEMO.EXE',0
sm_display350_exe db 'DISPLAY.EXE',0
sm_paint247 db 'PAINT.EXE',0
sm_ide240 db 'DBIDE.EXE',0
sm_app_icons160 dd SM_ICON_SETTINGS,SM_ICON_HELP,SM_ICON_SETTINGS,SM_ICON_EXPLORER,SM_ICON_CONSOLE,SM_ICON_FONT,SM_ICON_CALCULATOR,SM_ICON_INFO,SM_ICON_WINDOW,SM_ICON_NETWORK,SM_ICON_RECYCLE,SM_ICON_SETTINGS,SM_ICON_SETTINGS,SM_ICON_SETTINGS,SM_ICON_PROGRAMS,SM_ICON_WINDOW,SM_ICON_PAINT,SM_ICON_HELP
sm_cmd160 db 'CMD.EXE',0
sm_exp160 db 'EXPLORER.EXE',0
sm_set160 db 'SETTINGS.EXE',0
sm_font160 db 'FONTVIEW.EXE',0
sm_help160 db 'HELP.EXE',0
sm_sys160 db 'SYSINFO.EXE',0
sm_win160 db 'WINDOW.EXE',0
sm_net160 db 'NETWORK.EXE',0
sm_rec160 db 'RECYCLE.EXE',0
sm_edit160 db 'EDIT.EXE',0
sm_calc160 db 'CALC.EXE',0
sm_reg160 db 'REGEDIT.EXE',0
sm_vol160 db 'SNDVOL32.EXE',0
sm_print160 db 'PRINTMGR.EXE',0
%endif
