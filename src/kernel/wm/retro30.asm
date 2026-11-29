; Stage 30 Fix 15. Native C screens use the same validated 800x600 RGB565
; geometry as the Windows desktop, but do not initialize its compositor.
RETRO_MAGIC equ NATIVE_BASE+0x8c
RETRO_C64 equ NATIVE_BASE+0x90
RETRO_WB_START equ NATIVE_BASE+0x94
RETRO_WB_MOUSE equ NATIVE_BASE+0x98
RETRO_SURFACE equ COMP_BOOT_END
RETRO_END equ RETRO_SURFACE+0x100000
; EAX=3 C64, 4 Workbench. Keep RAM only for the interactive Workbench.
retro_boot:
 pushfd
 cli
 pushad
 mov [retro_target],eax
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
 cmp dword [C64_ROM_BASE],C64_ROM_MAGIC
 jne .release_bad
 cmp dword [C64_ROM_BASE+4],C64_ROM_BYTES
 jne .release_bad
 NC_ENTER
 push dword RETRO_SURFACE
 push dword C64_ROM_BASE+8
 call [RETRO_C64]
 NC_EXIT
 push ebx
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov ebp,RETRO_SURFACE
 call gfx_bitblt
 pop ebx
 mov ebp,1
 jmp .release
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
 mov esi,retro_c64_ok
 call debug_string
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
; EDI common input event, only from idle, no window manager call.
retro_wb_event:
 pushad
 cmp byte [retro_wb_active],1
 jne .done
 NC_ENTER
 push dword [timer_ticks]
 push dword [edi+12]
 push dword [edi+8]
 push dword [edi+4]
 call [RETRO_WB_MOUSE]
 NC_EXIT
 cmp byte [retro_wb_mouse_seen],0
 jne .done
 mov byte [retro_wb_mouse_seen],1
 mov esi,retro_wb_mouse_ok
 call debug_string
.done:
 popad
 ret
retro_target dd 0
retro_wb_active db 0
retro_wb_mouse_seen db 0
retro_c64_ok db 'C64 ROM DISPLAY OK',10,0
retro_wb_ok db 'AMIGA WORKBENCH DISPLAY OK',10,0
retro_wb_mouse_ok db 'AMIGA WORKBENCH MOUSE OK',10,0
retro_error db 'RETRO SURFACE OR ABI ERROR',10,0
