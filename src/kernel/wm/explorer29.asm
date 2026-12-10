; Explorer uses reserved window 1; independent C directory/preview state.
; All operations run in idle context, never in an IRQ.
exp_action:
 pushad
 cmp eax,'e'
 je .open
 cmp eax,'E'
 je .open
 cmp eax,'f'
 je .font
 cmp eax,'F'
 je .font
 cmp eax,27
 je .back
 cmp eax,0x100
 je .close
 cmp byte [native_ready],1
 jne .dirty
 cmp eax,'n'
 je .next
 cmp eax,'p'
 je .prev
 cmp eax,'u'
 je .up
 cmp eax,'r'
 je .refresh
 cmp eax,'0'
 jb .done
 cmp eax,'9'
 ja .done
 cmp byte [exp_preview],0
 jne .done
 sub eax,'0'
 cmp eax,[exp_rows]
 jae .done
 NC_ENTER
 push eax
 call [NATIVE_BASE+56]
 NC_EXIT
 cmp eax,11
 jne .result
 mov byte [exp_preview],1
 jmp .dirty
.open:
 mov byte [exp_active],1
 mov byte [native_view],1
 mov dword [wm_windows+WM_LIVE],1
 mov dword [wm_windows+WM_TITLE],exp_title
 mov eax,1
 call sh_activate
 mov esi,exp_open_msg
 call debug_string
 xor eax,eax
 jmp .list
.font:
 mov byte [exp_active],0
 mov eax,'f'
 call native_action
 jmp .done
.back:
 cmp byte [exp_preview],1
 je .refresh
.close:
 mov byte [exp_active],0
 mov eax,0x100
 call native_action
 jmp .done
.next: mov eax,1
 jmp .list
.prev: mov eax,2
 jmp .list
.up: mov eax,3
 jmp .list
.refresh: mov eax,4
.list:
 mov byte [exp_preview],0
 cmp byte [native_ready],1
 jne .offline
 NC_ENTER
 push eax
 call [NATIVE_BASE+48]
 NC_EXIT
.result:
 mov [exp_rows],eax
 jmp .dirty
.offline:
 mov dword [exp_rows],-1
.dirty:
 mov byte [comp_valid],0
 mov byte [comp_dirty],1
.done: popad
 ret

exp_draw:
 pushad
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
 mov esi,exp_menu
 xor edx,edx
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
%endif
 mov esi,exp_header
 cmp byte [exp_preview],0
 je .header
 mov esi,exp_preview_header
.header:
 mov eax,10
 mov ebx,48
 xor edx,edx
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
 cmp dword [exp_rows],0
 jg .rows
 mov esi,exp_empty
 je .message
 mov esi,exp_error
.message:
 mov eax,12
 mov ebx,65
 xor edx,edx
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
 jmp .done
.rows:
 xor ebx,ebx
.row:
 mov ecx,[exp_rows]
 cmp byte [exp_preview],0
 je .limit
 mov ecx,10
.limit:
 cmp ebx,ecx
 jae .done
 NC_ENTER
 push dword exp_buffer
 push ebx
 cmp byte [exp_preview],0
 jne .read_preview
 call [NATIVE_BASE+52]
 jmp .read_done
.read_preview:
 call [NATIVE_BASE+60]
.read_done:
 NC_EXIT
 test eax,eax
 jnz .error
 ; Bitmap font has only a few lowercase glyphs. Normalize display only.
 mov esi,exp_buffer
.upper:
 mov al,[esi]
 test al,al
 jz .upper_done
 cmp al,'a'
 jb .upper_next
 cmp al,'z'
 ja .upper_next
 sub byte [esi],32
.upper_next:
 inc esi
 jmp .upper
.upper_done:
 push ebx
 imul ebx,18
 add ebx,65
 mov eax,12
 mov esi,exp_buffer
 xor edx,edx
%if STAGE >= 30
 call ui_control_text156
%else
 call gfx_textout
%endif
 pop ebx
 inc ebx
 jmp .row
.error:
 mov esi,exp_error
 jmp .message
.done: popad
 ret
exp_active db 0
exp_preview db 0
exp_rows dd 0
exp_buffer times 64 db 0
exp_title db 'EXPLORER',0
exp_menu db 'UP     PREV     NEXT     REFRESH     CLOSE',0
exp_header db 'NAME             SIZE BYTES - 0-9 OPEN',0
exp_preview_header db 'FILE PREVIEW - HEX AND ASCII - ESC BACK',0
exp_empty db 'EMPTY DIRECTORY',0
exp_error db 'FAT32 DISK OR READ ERROR',0
exp_open_msg db 'EXPLORER OPEN',10,0
