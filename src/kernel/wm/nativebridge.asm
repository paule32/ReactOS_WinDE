; Private cdecl interface, fixed module loaded by BIOS. Boot/idle only.
NATIVE_BASE equ NATIVE_LOAD_BASE
NATIVE_STACK equ NATIVE_STACK_TOP
NATIVE_START_IDE_IO381 equ -10 ; See native.h.
%macro NC_ENTER 0
 pushad
 mov ebp,esp
 mov esp,NATIVE_STACK
 cld
%endmacro
%macro NC_EXIT 0
 mov esp,ebp
 mov [esp+28],eax
 popad
%endmacro
native_boot:
 pushad
 mov esi,native_enabled_msg
 call debug_string
 cmp dword [NATIVE_BASE],0x344e4452
 jne .bad
 cmp dword [NATIVE_BASE+4],1
 jne .bad
%if STAGE >= 30
 cmp dword [NATIVE_BASE+NATIVE_META_OFFSET],NATIVE_META_MAGIC
 jne .bad
 mov esi,native119_relocated_msg
 call debug_string
%else
 mov edi,NATIVE_BSS_BASE
 xor eax,eax
 mov ecx,(NATIVE_BSS_END-NATIVE_BSS_BASE)/4
 rep stosd
%endif
 ; Stage 30 loader clears the relocated image/BSS before kernel entry.
%if STAGE >= 30
 ; Text-mode DOS owns primary slave exclusively; no stale registry handles.
 cmp dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI
 je .done
.attach381:
%endif
 NC_ENTER
 push dword cm_next
 push dword CM_KBASE
 call [NATIVE_BASE+8]
 NC_EXIT
%if STAGE >= 30
 ; A failed initial IDENTIFY or sector-zero read has made no disk writes.
 ; The boot recovery gate permits at most one reset across both checks.
 cmp eax,NATIVE_START_IDE_IO381
 jne .result381
 call ata_boot_recover381
 jc .attach381
.result381:
%endif
 cmp eax,-2
 je .mirror
 test eax,eax
 js .bad
 mov byte [native_ready],1
 mov esi,native_mount_msg
 call debug_string
 call native_save
 jmp .done
.mirror:
 mov esi,native_mirror_msg
 call debug_string
 jmp .done
.bad:
 mov esi,native_fail_msg
 call debug_string
.done:
 popad
 ret

native_save:
 cmp byte [native_ready],1
 jne .done
 NC_ENTER
 push dword [cm_next]
 push dword CM_KBASE
 call [NATIVE_BASE+12]
 NC_EXIT
 call native_save_result
 ; Measure the next retry from completion, not the beginning of slow I/O.
 mov eax,[timer_ticks]
 mov [native_last],eax
.done: ret
; EAX = native_sync return value. Negative values are specific errors.
; Suppress identical repeated diagnostics, NOT the actual retry. A successful
; commit or unchanged saved snapshot restores the ordinary one-second poll.
native_save_result:
 pushad
 test eax,eax
 js .failed
 mov dword [native_save_interval],100
 cmp dword [native_last_error],0
 je .saved
 mov dword [native_last_error],0
 push eax
 mov esi,native_save_recovered
 call debug_string
 pop eax
.saved:
 cmp eax,1
 jne .done
 mov esi,native_save_msg
 call debug_string
 jmp .done
.failed:
 cmp eax,[native_last_error]
 je .backoff
 mov [native_last_error],eax
 mov esi,native_save_error
 neg eax
 cmp eax,9
 ja .log
 mov esi,[native_save_errors+eax*4-4]
.log:
 call debug_string
.backoff:
 mov eax,[native_save_interval]
 cmp eax,500
 jae .double
 mov eax,500
 jmp .store
.double:
 add eax,eax
 cmp eax,6000
 jbe .store
 mov eax,6000
.store:
 mov [native_save_interval],eax
.done:
 popad
 ret

native_idle:
 pushad
 cmp byte [native_ready],1
 jne .done
 mov eax,[timer_ticks]
 sub eax,[native_last]
 cmp eax,[native_save_interval]
 jb .done
 call native_save
.done: popad
 ret
; F opens the root file picker, I installs, Esc returns to preview or exits.
; All drawing stays in window 1's cached compositor surface.
native_key:
 pushad
 cmp byte [gfx_active],1
 jne .done
 mov eax,[edi+8]
 call native_action
.done: popad
 ret
; EAX ASCII command. Called by keyboard and viewer menu.
native_action:
%ifdef SHELL54
 cmp byte [wdm_ready153],1
 jne .legacy160
 cmp byte [comp_ready],1
 jne .legacy160
 cmp eax,'e'
 je .explorer160
 cmp eax,'E'
 je .explorer160
 cmp eax,'f'
 je .font160
 cmp eax,'F'
 jne .legacy160
.font160:
 push eax
 mov eax,4
 call sm_action155
 pop eax
 ret
.explorer160:
 push eax
 mov eax,2
 call sm_action155
 pop eax
 ret
.legacy160:
 cmp eax,'e'
 je .no_app168
 cmp eax,'E'
 je .no_app168
 cmp eax,'f'
 je .no_app168
 cmp eax,'F'
 jne .other168
.no_app168: ret
.other168:
%endif
%if STAGE >= 29
 cmp eax,'e'
 je exp_action
 cmp eax,'E'
 je exp_action
 cmp byte [exp_active],1
 je exp_action
%endif
 pushad
 cmp eax,'F'
 je .open
 cmp eax,'f'
 je .open
 cmp byte [native_view],0
 je .done
 cmp eax,27
 je .escape
 cmp eax,0x100
 je .close
 cmp eax,'I'
 je .install
 cmp eax,'i'
 je .install
 cmp eax,'L'
 je .installed
 cmp eax,'l'
 je .installed
 cmp eax,'N'
 je .next
 cmp eax,'n'
 je .next
 cmp eax,'P'
 je .prev
 cmp eax,'p'
 je .prev
 cmp byte [native_ready],1
 jne .done
 cmp byte [native_picker],1
 jne .done
 cmp eax,'0'
 jb .done
 cmp eax,'9'
 ja .done
 sub eax,'0'
.select:
 cmp eax,[native_count]
 jae .done
 ; Build the new preview in a second RAM surface; preserve the old one
 ; until the candidate font and its rasterized preview are both valid.
 cmp byte [comp_ready],1
 jne .done
 mov ebx,eax
 mov esi,native_select_begin_msg
 call debug_string
 mov edi,COMP_FONT_STAGING
 mov eax,0xffffffff
 mov ecx,380*260/2
 cld
 rep stosd
 NC_ENTER
 push dword 260
 push dword 380
 push dword COMP_FONT_STAGING
 push ebx
 call [NATIVE_BASE+44]
 NC_EXIT
 mov byte [native_status],4
 mov esi,native_select_error_msg
 test eax,eax
 jz .selected
 cmp eax,-2
 jne .check_raster
 mov byte [native_status],5
 mov esi,native_read_error_msg
 jmp .select_log
.check_raster:
 cmp eax,-3
 jne .select_log
 mov byte [native_status],6
 mov esi,native_raster_error_msg
 jmp .select_log
.selected:
 mov esi,COMP_FONT_STAGING
 mov edi,COMP_FONT_PREVIEW
 mov ecx,380*260/2
 cld
 rep movsd
 mov byte [native_picker],0
 mov byte [native_has_font],1
 mov byte [native_preview_valid],1
 mov byte [native_status],1
 mov esi,native_select_ok_msg
.select_log:
 call debug_string
 jmp .dirty
.install:
 cmp byte [native_ready],1
 jne .done
 cmp byte [native_picker],1
 je .done
 NC_ENTER
 call [NATIVE_BASE+40]
 NC_EXIT
 mov byte [native_status],3
 test eax,eax
 jnz .dirty
 mov byte [native_status],2
 jmp .dirty
.open:
 mov eax,1
 call wm_get
 jnc .live
 ; Restore only the reserved first slot, never allocate a new handle.
 mov dword [wm_windows+WM_LIVE],1
.live:
 mov byte [native_view],1
 mov esi,native_view_msg
 call debug_string
 mov dword [wm_windows+WM_TITLE],native_title
 mov eax,1
 call sh_activate
 mov dword [native_mode],0
 jmp .reset
.installed:
 mov dword [native_mode],1
.reset:
 mov dword [native_page],0
 jmp .list
.next:
 cmp byte [native_picker],1
 jne .done
 cmp dword [native_count],10
 jne .done
 inc dword [native_page]
 jmp .list
.prev:
 cmp byte [native_picker],1
 jne .done
 cmp dword [native_page],0
 je .done
 dec dword [native_page]
.list:
 cmp byte [native_ready],1
 jne .offline
 mov byte [native_picker],1
 mov byte [native_status],0
 NC_ENTER
 push dword [native_page]
 push dword [native_mode]
 call [NATIVE_BASE+28]
 NC_EXIT
 test eax,eax
 js .list_error
 jnz .count
 ; If the last page contained exactly ten entries, Next must not
 ; leave the picker on an empty page.
 cmp dword [native_page],0
 je .count
 dec dword [native_page]
 jmp .list
.list_error:
 mov byte [native_status],5
 mov esi,native_list_error_msg
 call debug_string
 xor eax,eax
.count:
 mov [native_count],eax
 push eax
 mov esi,native_list_count_msg
 call debug_string
 pop eax
 cmp eax,10
 jne .single_digit
 mov al,'1'
 out 0xe9,al
 xor eax,eax
.single_digit:
 add al,'0'
 out 0xe9,al
 mov al,10
 out 0xe9,al
 ; Keep the list visible, even for one font. Selection is explicit.
 jmp .dirty
.offline:
 mov byte [native_picker],0
 mov byte [native_status],0
 mov dword [native_count],0
 jmp .dirty
.escape:
 cmp byte [native_picker],1
 jne .close
 cmp byte [native_has_font],1
 jne .close
 mov byte [native_picker],0
 mov byte [native_status],1
 jmp .dirty
.close:
 mov byte [native_view],0
 mov byte [native_picker],0
 mov dword [wm_windows+WM_TITLE],wm_title1
.dirty:
 mov byte [comp_valid],0
 mov byte [comp_dirty],1
.done: popad
 ret

native_draw:
%if STAGE >= 29
 cmp byte [exp_active],1
 je exp_draw
%endif
 pushad
 ; Clear default label, preserve caption and border.
 mov eax,6
 mov ebx,29
 mov ecx,[gfx_width]
 sub ecx,12
 mov esi,[gfx_height]
 sub esi,35
 mov dx,0xffff
 call gfx_fillrect
%if STAGE < 30
 mov eax,10
 mov ebx,32
 mov esi,native_menu
 xor edx,edx
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
%endif
 cmp byte [native_ready],1
 je .online
 mov eax,10
 mov ebx,48
 mov esi,native_disk_error
 xor edx,edx
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
 mov eax,10
 mov ebx,65
 mov esi,native_disk_hint
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
 jmp .done
.online:
 cmp byte [native_picker],1
 je .picker
 mov esi,native_no_font
 cmp byte [native_status],0
 je .status
 mov esi,native_loaded
 cmp byte [native_status],1
 je .status
 mov esi,native_installed_msg
 cmp byte [native_status],2
 je .status
 mov esi,native_error
 cmp byte [native_status],3
 je .status
 mov esi,native_parse_error
 cmp byte [native_status],4
 je .status
 mov esi,native_read_error
.status:
 mov eax,10
 mov ebx,43
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
 cmp byte [native_status],0
 je .done
 cmp byte [native_status],4
 jae .done
 ; Cache the fully rasterized preview in an unused compositor region.
%if STAGE < 30
 ; Legacy window has fixed dimensions.
 cmp dword [gfx_width],380
 jne .direct
 cmp dword [gfx_height],260
 jne .direct
%endif
 cmp byte [native_preview_valid],1
 je .preview_copy
 mov edi,COMP_FONT_PREVIEW
 mov eax,0xffffffff
 mov ecx,380*260/2
 cld
 rep stosd
 NC_ENTER
 push dword 260
 push dword 380
 push dword COMP_FONT_PREVIEW
 call [NATIVE_BASE+20]
 NC_EXIT
 test eax,eax
 jnz .raster_failed
 mov byte [native_preview_valid],1
.preview_copy:
%if STAGE >= 30
 ; Copy a clipped, fixed-size preview, keeping menu/frame untouched.
 ; A new window stride does not invalidate the expensive glyph cache.
 mov esi,COMP_FONT_PREVIEW+54*760+12
 mov edi,[gfx_base]
 mov eax,[gfx_pitch]
 imul eax,54
 lea edi,[edi+eax+12]
 mov ebp,[gfx_width]
 sub ebp,12
 cmp ebp,368
 jbe .preview_width
 mov ebp,368
.preview_width:
 mov ebx,[gfx_height]
 sub ebx,60
 cmp ebx,200
 jbe .preview_height
 mov ebx,200
.preview_height:
 cld
.preview_row30:
 push esi
 push edi
 mov ecx,ebp
 rep movsw
 pop edi
 pop esi
 add esi,760
 add edi,[gfx_pitch]
 dec ebx
 jnz .preview_row30
 jmp .done
%else
 ; Only copy the inner client area, below the menu/status row.
 mov esi,COMP_FONT_PREVIEW+54*760+12
 mov edi,[gfx_base]
 add edi,54*760+12
 mov ebx,200 ; rows 54..253, preserving the bottom frame
 cld
.preview_row:
 mov ecx,184 ; 368 RGB565 pixels
 rep movsd
 add esi,24
 add edi,24
 dec ebx
 jnz .preview_row
 jmp .done
.direct:
 NC_ENTER
 push dword [gfx_height]
 push dword [gfx_width]
 push dword [gfx_base]
 call [NATIVE_BASE+20]
 NC_EXIT
 test eax,eax
 jz .done
%endif
.raster_failed:
 mov eax,10
 mov ebx,75
 mov esi,native_raster_error
 xor edx,edx
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
 mov esi,native_raster_error_msg
 call debug_string
 jmp .done
.picker:
 mov eax,10
 mov ebx,48
 mov esi,native_pick_hint
 cmp dword [native_mode],0
 je .picker_hint
 mov esi,native_installed_hint
.picker_hint:
 xor edx,edx
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
 cmp dword [native_count],0
 jne .has_rows
 mov eax,12
 mov ebx,65
 mov esi,native_empty
 cmp dword [native_mode],0
 je .empty_mode
 mov esi,native_no_installed
.empty_mode:
 cmp byte [native_status],5
 jne .empty_msg
 mov esi,native_list_error_text
 cmp dword [native_mode],0
 je .empty_msg
 mov esi,native_installed_error_text
.empty_msg:
 xor edx,edx
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
 jmp .done
.has_rows:
 xor ebx,ebx
.row:
 cmp ebx,[native_count]
 jae .picker_status
 NC_ENTER
 push dword native_namebuf+2
 push ebx
 call [NATIVE_BASE+32]
 NC_EXIT
 test eax,eax
 jnz .done
 mov eax,ebx
 add al,'0'
 mov [native_namebuf],al
 push ebx
 imul ebx,18
 add ebx,65
 mov eax,12
 mov esi,native_namebuf
 xor edx,edx
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
 pop ebx
 inc ebx
 jmp .row
.picker_status:
 cmp byte [native_status],4
 jb .done
 mov esi,native_parse_error
 cmp byte [native_status],4
 je .picker_error
 mov esi,native_read_error
 cmp byte [native_status],5
 je .picker_error
 mov esi,native_raster_error
.picker_error:
 mov eax,12
 mov ebx,244
 xor edx,edx
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
.done: popad
 ret
native_picker db 0
native_mode dd 0
native_page dd 0
native_count dd 0
native_namebuf db '0 ',0,0,0,0,0,0,0,0,0,0,0,0,0
native_pick_hint db 'ROOT TTF  0-9  P PREV  N NEXT',0
native_installed_hint db 'INSTALLED TTF  0-9  P PREV  N NEXT',0
native_list_error_text db 'DIRECTORY READ ERROR',0
native_installed_error_text db 'FONTS MISSING OR READ ERROR',0
native_has_font db 0
native_preview_valid db 0
native_ready db 0
native_view db 0
native_status db 0
native_last dd 0
native_last_error dd 0
native_save_interval dd 100
native_title db 'FONT VIEWER',0
native_menu db 'OPEN FONT     INSTALL       FONTS      CLOSE',0
native_no_font db 'FONT TTF NOT LOADED',0
native_loaded db 'FONT LOADED',0
native_installed_msg db 'FONT INSTALLED',0
native_error db 'INSTALL ERROR OR EXISTS',0
native_microsoft db 'Microsoft',0
native_windows db 'Windows',0
native_currentversion db 'CurrentVersion',0
native_fonts_key db 'Fonts',0
native_font_value db 'SystemFont',0
native_installed db 'SYSTEM.TTF',0

native_installed_end:
native_mount_msg db 'NATIVE FAT32 MOUNT OK',10,0
native_fail_msg db 'NATIVE FAT32 NOT AVAILABLE',10,0
native_mirror_msg db 'NATIVE FAT32 MIRROR ERROR - OFFLINE CHECK REQUIRED',10,0
native_save_msg db 'NATIVE REGISTRY SAVED',10,0
native_save_error db 'NATIVE REGISTRY SAVE ERROR: UNKNOWN STATUS',10,0
native_save_recovered db 'NATIVE REGISTRY SAVE RECOVERED',10,0
native_reg_invalid db 'NATIVE REGISTRY SAVE ERROR: INVALID RAM SNAPSHOT',10,0
native_reg_sequence db 'NATIVE REGISTRY SAVE ERROR: SEQUENCE LIMIT',10,0
native_reg_header db 'NATIVE REGISTRY SAVE ERROR: HIVE HEADER I/O',10,0
native_reg_payload db 'NATIVE REGISTRY SAVE ERROR: HIVE PAYLOAD I/O',10,0
native_reg_commit db 'NATIVE REGISTRY SAVE ERROR: HIVE COMMIT I/O',10,0
native_reg_capacity db 'NATIVE REGISTRY SAVE ERROR: HIVE CAPACITY',10,0
native_reg_load db 'NATIVE REGISTRY SAVE ERROR: HIVE READ I/O AT BOOT - REBOOT AFTER REPAIR',10,0
native_reg_unmounted db 'NATIVE REGISTRY SAVE ERROR: NOT MOUNTED',10,0
native_reg_locked db 'NATIVE REGISTRY SAVE ERROR: FAT WRITES LOCKED - REBOOT AFTER OFFLINE CHECK',10,0
native_save_errors dd native_reg_invalid,native_reg_sequence,native_reg_header,native_reg_payload
 dd native_reg_commit,native_reg_capacity,native_reg_load,native_reg_unmounted,native_reg_locked

native_view_msg db "NATIVE FONT VIEWER OPEN",10,0
native_disk_error db "FAT32 DISK NOT AVAILABLE",0
native_disk_hint db "ATTACH REDE PRIMARY SLAVE",0
native_empty db "NO TTF FILES FOUND",0
native_no_installed db "NO INSTALLED TTF - OPEN FONT",0
native_enabled_msg db "NATIVE FONT MODULE ENABLED",10,0
%if STAGE >= 30
native119_relocated_msg db "NATIVE119 RELOCATED",10,0
%endif

native_list_error_msg db "NATIVE FONT LIST ERROR",10,0
native_list_count_msg db "NATIVE FONT LIST COUNT=",0
native_parse_error db "TTF FORMAT ERROR - OPEN FONT",0
native_read_error db "FILE READ ERROR - OPEN FONT",0
native_raster_error db "GLYPH RASTER ERROR",0
native_select_error_msg db "NATIVE FONT SELECT ERROR",10,0
native_read_error_msg db "NATIVE FONT FILE ERROR",10,0
native_select_begin_msg db "NATIVE FONT SELECT BEGIN",10,0
native_select_ok_msg db "NATIVE FONT LOAD OK",10,0
native_raster_error_msg db "NATIVE FONT RASTER ERROR",10,0

%if STAGE >= 29
%include "explorer29.asm"
%endif
