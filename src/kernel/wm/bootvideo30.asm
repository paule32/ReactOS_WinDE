; Stage 30: keep the actual VESA framebuffer black until the final desktop.
; All normal boot-time drawing/readback (including cursor selftests) uses a
; separate, mapped RGB565 scanout. The actual LFB stays available via BI for
; fatal/STOP output. No VGA-specific display blanking or BIOS call is needed.
comp_boot_begin:
 pushad
 mov eax,[comp_hw_base]
 mov [comp_boot_real_base],eax
 mov eax,[comp_hw_pitch]
 mov [comp_boot_real_pitch],eax
 mov dword [comp_hw_base],COMP353_BOOT
 mov eax,[comp_pitch259]
 mov [comp_hw_pitch],eax
 mov dword [gfx_base],COMP353_BOOT
 mov [gfx_pitch],eax
 mov byte [comp_first],0
 mov esi,comp_boot_hidden_msg
 call debug_string
 popad
 ret

; Restore the physical target. Shadow contains the last *RAM* frame, so
; force every visible row to be published even if no desktop pixel changed.
; Return CF on a failed publication/readback. Cursor overlay is unchanged.
comp_boot_publish:
 pushad
 mov eax,[comp_boot_real_base]
 mov [comp_hw_base],eax
 mov eax,[comp_boot_real_pitch]
 mov [comp_hw_pitch],eax
 mov byte [comp_first],0
 call comp_present
 mov eax,[comp_height259]
 cmp [comp_changed],eax
 jne .bad
 ; Verify actual hardware readback at both ends using its original pitch.
 xor eax,eax
 xor ebx,ebx
 call gfx_getpixel
 jc .bad
 cmp ax,[COMP_SHADOW]
 jne .bad
 mov eax,[comp_width259]
 dec eax
 mov ebx,[comp_height259]
 dec ebx
 call gfx_getpixel
 jc .bad
 mov edi,[comp_visible_bytes352]
 cmp ax,[COMP_SHADOW+edi-2]
 jne .bad
 mov byte [comp_dirty],0
 mov byte [comp_cursor_dirty],0
 popad
 clc
 ret
.bad:
 popad
 stc
 ret

; Boot scratch is no longer needed. Release only its own physical pages;
; the desktop, shadow, move cache and permanent surfaces remain mapped.
comp_boot_finish:
 pushfd
 cli
 pushad
 mov ebx,COMP353_BOOT
.release:
 mov eax,ebx
 call unmap_page
 jc .bad
 mov eax,edx
 call free_page
 jc .bad
 add ebx,4096
 cmp ebx,[comp_boot_end352]
 jb .release
 call comp_boot_publish
 jc .bad
 mov esi,comp_boot_ok_msg
 call debug_string
 popad
 popfd
 clc
 ret
.bad:
 mov esi,comp_boot_error_msg
 call debug_string
 popad
 popfd
 stc
 ret

comp_boot_real_base dd 0
comp_boot_real_pitch dd 0
comp_boot_hidden_msg db 'DESKTOP BOOT BUFFER READY',10,0
comp_boot_ok_msg db 'DESKTOP FIRST FRAME OK',10,0
comp_boot_error_msg db 'DESKTOP FIRST FRAME ERROR',10,0
