; Stage 30 Fix 15. Native C screens use the same validated 800x600 RGB565
; geometry as the Windows desktop, but do not initialize its compositor.
RETRO_MAGIC equ NATIVE_BASE+0x8c
RETRO_C64 equ NATIVE_BASE+0x90
RETRO_WB_START equ NATIVE_BASE+0x94
RETRO_WB_MOUSE equ NATIVE_BASE+0x98
RETRO_KEY_MAGIC equ NATIVE_BASE+0xdc
RETRO_WB_KEY equ NATIVE_BASE+0xe0
RETRO_EXCHANGE174 equ NATIVE_BASE+0xe4
RETRO_SURFACE equ COMP_BOOT_END
RETRO_END equ RETRO_SURFACE+0x100000
; EAX=3 C64, 4 Workbench. Keep RAM for interactive retro targets.
retro_boot:
 pushfd
 cli
 pushad
 mov [retro_target],eax
 mov byte [retro_wb_active],0
 mov byte [retro_c64_active],0
 cmp dword [NATIVE_BASE],0x344e4452
 jne .bad
 cmp dword [RETRO_MAGIC],0x31544552
 jne .bad
 mov ebx,RETRO_SURFACE
.alloc:
 call alloc_page
 jc .release_bad
 mov edx,eax
 mov eax,ebx
 call map_page
 jc .free_failed
 add ebx,4096
 cmp ebx,RETRO_END
 jb .alloc
 cmp dword [retro_target],BOOT_TARGET_C64
 jne .wb
 call retro_c64_begin
 test eax,eax
 jnz .release_bad
 mov esi,retro_c64_ok
 call debug_string
 popad
 popfd
 clc
 ret
.wb:
 NC_ENTER
 push dword [pmm_free]
 push dword gfx_font_rows
 push dword gfx_font_chars
 push dword [gfx_pitch]
 push dword [gfx_base]
 push dword RETRO_SURFACE
 call [RETRO_WB_START]
 NC_EXIT
 test eax,eax
 jnz .release_bad
 mov byte [retro_wb_active],1
%ifdef SHELL54
 cmp dword [RETRO_EXCHANGE174],NATIVE_LOAD_BASE
 jb .pe_ready174
 cmp dword [RETRO_EXCHANGE174],NATIVE_CODE_END
 jae .pe_ready174
 call ul_amiga_start174
 cmp eax,1
 jne .no_pe174
 NC_ENTER
 push dword 0
 call [RETRO_EXCHANGE174]
 NC_EXIT
 mov byte [retro_pe174],1
 call retro_exchange174
 jmp .pe_ready174
.no_pe174:
 NC_ENTER
 push dword 3
 call [RETRO_EXCHANGE174]
 NC_EXIT
.pe_ready174:
%endif
 mov esi,retro_wb_ok
 call debug_string
 popad
 popfd
 clc
 ret
.free_failed:
 mov eax,edx
 call free_page
.release_bad:
 xor ebp,ebp
.release:
 cmp ebx,RETRO_SURFACE
 je .released
 sub ebx,4096
 mov eax,ebx
 call unmap_page
 jc .bad
 mov eax,edx
 call free_page
 jc .bad
 jmp .release
.released:
 test ebp,ebp
 jz .bad
 popad
 popfd
 clc
 ret
.bad:
 mov esi,retro_error
 call debug_string
 popad
 popfd
 stc
 ret

retro_c64_begin:
 cmp dword [C64_ROM_BASE],C64_ROM_MAGIC
 jne .bad
 cmp dword [C64_ROM_BASE+4],C64_ROM_BYTES
 jne .bad
 mov eax,cr0
 and eax,0xfffffff3
 or eax,2
 mov cr0,eax
 fninit
 NC_ENTER
 push dword [gfx_pitch]
 push dword [gfx_base]
 push dword RETRO_SURFACE
 push dword C64_ROM_BASE+8
 call [RETRO_C64]
 NC_EXIT
 test eax,eax
 jnz .done
 mov byte [retro_c64_active],1
 mov edx,[timer_ticks]
 mov [retro_run_last185],edx
 mov dword [retro_blink_phase185],0
.done:
 ret
.bad:
 mov eax,1
 ret
; EDI common input event, only from idle, no window manager call.
retro_wb_event:
 pushad
 cmp byte [retro_wb_active],1
 je .active
 cmp byte [retro_c64_active],1
 jne .done
.active:
 NC_ENTER
 push dword [timer_ticks]
 push dword [edi+12]
 push dword [edi+8]
 push dword [edi+4]
 call [RETRO_WB_MOUSE]
 NC_EXIT
 cmp byte [retro_c64_active],1
 jne .workbench
 cmp byte [retro_c64_mouse_seen191],0
 jne .done
 mov byte [retro_c64_mouse_seen191],1
 mov esi,retro_c64_mouse_ok191
 call debug_string
 jmp .done
.workbench:
 call retro_exchange174
 cmp byte [retro_wb_mouse_seen],0
 jne .done
 mov byte [retro_wb_mouse_seen],1
 mov esi,retro_wb_mouse_ok
 call debug_string
.done:
 popad
 ret
; EDI common keyboard event from USB HID or PS/2, in idle context.
retro_wb_key173:
 pushad
 cmp byte [retro_wb_active],1
 je .active
 cmp byte [retro_c64_active],1
 jne .done
.active:
 cmp dword [RETRO_KEY_MAGIC],0x33374257
 jne .done
 cmp dword [RETRO_WB_KEY],NATIVE_LOAD_BASE
 jb .done
 cmp dword [RETRO_WB_KEY],NATIVE_CODE_END
 jae .done
 NC_ENTER
 push dword [edi+12]
 push dword [edi+8]
 push dword [edi+4]
 call [RETRO_WB_KEY]
 NC_EXIT
 call retro_exchange174
.done:
 popad
 ret

retro_exchange174:
%ifdef SHELL54
 cmp byte [retro_pe174],1
 jne .done
.next:
 cmp byte [retro_switch_pending],0
 jne .done
 NC_ENTER
 push dword 1
 call [RETRO_EXCHANGE174]
 NC_EXIT
 test eax,eax
 jz .done
 mov edi,eax
 call ul_amiga_event174
 cmp eax,1
 je .apply
 mov byte [retro_pe174],0
 mov edx,3
 jmp .reply
.apply:
 mov edx,2
.reply:
 NC_ENTER
 push edx
 call [RETRO_EXCHANGE174]
 NC_EXIT
 cmp eax,1
 jb .again
 cmp eax,3
 ja .again
 mov [retro_switch_pending],al
 ret
.again:
 cmp byte [retro_pe174],1
 je .next
.done:
%endif
 ret

%ifdef SHELL54
; Run the transition on the idle stack, after the last Workbench callback.
retro_environment_switch:
 pushfd
 cli
 pushad
 movzx ebp,byte [retro_switch_pending]
 mov byte [retro_switch_pending],0
 cmp dword [BI+BI_TARGET],BOOT_TARGET_AMIGA
 jne .done
 test ebp,ebp
 jz .done
 cmp ebp,BOOT_TARGET_DESKTOP
 jne .other
 call comp_init
 jc .failed
 call ui_font_init
 mov eax,ebp
 call ul_switch_environment221
 cmp eax,1
 jne .gui_failed
 call .leave
 mov [BI+BI_TARGET],ebp
 ; Workbench already owns the verified 800x600 scanout. Compose the first
 ; GUI frame off-screen while the live framebuffer still contains Workbench.
 mov byte [gfx_active],1
 mov byte [gfx_cursor_visible],0
 mov dword [gfx_cursor_x],400
 mov dword [gfx_cursor_y],300
 mov dword [gfx_base],COMP353_BOOT
 mov dword [gfx_pitch],1600
 mov byte [wdm_ready153],1
 call desktop_remove_fixture237
 call wm_paint
 call comp_boot_finish
 jc fatal
 call ui_font_finish156
 call ul_video_restore394
 jmp .done
.gui_failed:
 mov byte [comp_ready],0
 call comp_release_graphics353
 mov ebx,COMP353_BOOT
 mov ecx,[comp_surface_bytes260]
 call comp_free_region353
 mov eax,[BI+BI_FB]
 mov [gfx_base],eax
 jmp .failed
.other:
 mov eax,ebp
 call ul_switch_environment221
 cmp eax,1
 jne .failed
 cmp ebp,BOOT_TARGET_C64
 jne .text
 call retro_c64_begin
 test eax,eax
 jnz .c64_failed
 mov eax,0x100+BOOT_TARGET_C64
 call ul_switch_environment221
 mov byte [retro_pe174],0
 mov byte [retro_wb_active],0
 mov [BI+BI_TARGET],ebp
 mov eax,[input_head]
 mov [input_tail],eax
 mov esi,retro_c64_ok
 call debug_string
 jmp .done
.c64_failed:
 mov eax,0x200+BOOT_TARGET_C64
 call ul_switch_environment221
 jmp .failed
.text:
 call .leave
 mov ebx,[BI+BI_FB]
 mov ecx,235
.unmap:
 mov eax,ebx
 call unmap_page
 add ebx,4096
 loop .unmap
 mov dword [BI+BI_VIDEO],0
 mov [BI+BI_TARGET],ebp
 mov dword [BI+BI_FB],0xb8000
 mov dword [BI+BI_PITCH],160
 mov dword [BI+BI_WIDTH],80
 mov dword [BI+BI_HEIGHT],25
 mov byte [gfx_active],0
 mov byte [native_ready],0
 call textui30_init
 jmp .done
.leave:
 mov byte [retro_pe174],0
 mov byte [retro_wb_active],0
 mov eax,[input_head]
 mov [input_tail],eax
 mov ebx,RETRO_SURFACE
.free:
 mov eax,ebx
 call unmap_page
 jc .next_page
 mov eax,edx
 call free_page
.next_page:
 add ebx,4096
 cmp ebx,RETRO_END
 jb .free
 ret
.failed:
 NC_ENTER
 push dword 16
 call [RETRO_EXCHANGE174]
 NC_EXIT
.done:
 popad
 popfd
 ret
%endif
; Called from idle (not the IRQ). Poll at 4 Hz, the supervisor only
; updates an open clock when its decoded RTC seconds actually change.
retro_tick181:
 pushad
 cmp byte [retro_c64_active],1
 jne .amiga_tick
 ; C64 KERNAL toggles its cursor after 20 60-Hz jiffies.
 ; 100-Hz PIT: accumulate 3 units per tick, toggle at 100.
 mov eax,[timer_ticks]
 mov edx,eax
 sub eax,[retro_run_last185]
 jz .done
 mov [retro_run_last185],edx
 ; Recover up to eight missed 10 ms ticks; bound work on the idle stack.
 mov ecx,eax
 cmp ecx,8
 jbe .bounded188
 mov ecx,8
.bounded188:
 mov [retro_steps188],ecx
 imul eax,eax,3
 add eax,[retro_blink_phase185]
 xor edx,edx
 mov ecx,100
 div ecx
 mov [retro_blink_phase185],edx
 test eax,1
 jz .c64_step
 NC_ENTER
 push dword 5
 call [RETRO_EXCHANGE174]
 NC_EXIT
.c64_step:
 NC_ENTER
 push dword 6
 call [RETRO_EXCHANGE174]
 NC_EXIT
 dec dword [retro_steps188]
 jnz .c64_step
 jmp .done
.amiga_tick:
%ifdef SHELL54
 cmp byte [retro_pe174],1
 jne .done
 ; 100 Hz cooperative network service, independent of the 4 Hz RTC.
 mov eax,[timer_ticks]
 cmp eax,[retro_net_last232]
 je .done
 mov [retro_net_last232],eax
 NC_ENTER
 push dword 13
 call [RETRO_EXCHANGE174]
 NC_EXIT
 test eax,eax
 jz .clock232
 call retro_exchange174
.clock232:
 mov eax,[timer_ticks]
 mov edx,eax
 sub eax,[retro_tick_last181]
 cmp eax,25
 jb .done
 mov [retro_tick_last181],edx
 NC_ENTER
 push dword 4
 call [RETRO_EXCHANGE174]
 NC_EXIT
 call retro_exchange174
%endif
.done:
 popad
 ret
retro_steps188 dd 0
retro_run_last185 dd 0
retro_blink_phase185 dd 0
retro_tick_last181 dd 0
retro_net_last232 dd 0
retro_pe174 db 0
retro_target dd 0
retro_wb_active db 0
retro_switch_pending db 0
retro_c64_active db 0
retro_wb_mouse_seen db 0
retro_c64_mouse_seen191 db 0
retro_c64_mouse_ok191 db 'C64 MOUSE EVENT OK',10,0
retro_c64_ok db 'C64 ROM DISPLAY OK',10,0
retro_wb_ok db 'AMIGA WORKBENCH DISPLAY OK',10,0
retro_wb_mouse_ok db 'AMIGA WORKBENCH MOUSE OK',10,0
retro_error db 'RETRO SURFACE OR ABI ERROR',10,0

; Common audio polling, reached from idle in all four boot targets.
pcm_idle187:
 pushad
 cmp dword [NATIVE_BASE],0x344e4452
 jne .done
 cmp dword [RETRO_EXCHANGE174],NATIVE_LOAD_BASE
 jb .done
 cmp dword [RETRO_EXCHANGE174],NATIVE_CODE_END
 jae .done
 NC_ENTER
 push dword 7
 call [RETRO_EXCHANGE174]
 NC_EXIT
 mov eax,[timer_ticks]
 cmp eax,[pcm_tick188]
 je .done
 mov [pcm_tick188],eax
 NC_ENTER
 push dword 9
 call [RETRO_EXCHANGE174]
 NC_EXIT
.done:
 popad
 ret
pcm_tick188 dd 0
