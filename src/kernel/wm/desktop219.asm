; Live desktop handoff. Called from idle after the shell event has returned
; to supervisor CR3. Never call firmware or change a stored text preference.
textui30_switch219:
 pushfd
 cli
 pushad
 cmp byte [textui30_gui_pending219],1
 jne .done
 mov byte [textui30_gui_pending219],0
 cmp byte [textui30_ready],1
 jne .done
 cmp dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI
 jne .done
 cmp dword [BI+BI_VIDEO],0
 jne .done
 mov dword [gui219_failure+4],3
 cmp dword [BI+BI_GUI219_MAGIC],GUI219_MAGIC
 jne .report
 mov ebx,[BI+BI_GUI219_FB]
 cmp ebx,0x80000000
 jb .report
 cmp ebx,0xfff15000
 ja .report
 test ebx,4095
 jnz .report
 ; Allocate all supervisor mappings before creating the WDM host. The old
 ; shell cannot use the new mappings and remains live on a failed switch.
 mov dword [gui219_failure+4],4
 xor ecx,ecx
.map:
 mov eax,ecx
 shl eax,12
 add eax,ebx
 mov edx,eax
 call map_page
 jc .unmap_partial
 inc ecx
 cmp ecx,235
 jb .map
 ; Preserve the text/previous target on a rejected handoff.
 push dword [gfx_base]
 push dword [gfx_pitch]
 push dword [gfx_width]
 push dword [gfx_height]
 mov [gfx_base],ebx
 mov dword [gfx_pitch],1600
 mov dword [gfx_width],800
 mov dword [gfx_height],600
 call comp_init
 jc .restore_gfx352
 call ui_font_init
 call ul_start_gui219
 cmp eax,1
 jne .rejected
 add esp,16                 ; discard saved target on commit
 ; Commit: no further events may reach the text shell. The C handoff has
 ; verified and cleared the native RGB565 LFB, and prepared WDMHOST.EXE.
 mov byte [textui30_ready],0
 mov eax,[input_head]
 mov [input_tail],eax
 mov dword [BI+BI_TARGET],BOOT_TARGET_DESKTOP
 mov dword [BI+BI_FB],ebx
 mov dword [BI+BI_PITCH],1600
 mov dword [BI+BI_WIDTH],800
 mov dword [BI+BI_HEIGHT],600
 mov dword [BI+BI_VIDEO],1
 call gfx_init
 jc fatal
 ; Use the existing compositor's hidden first frame, then native scanout.
 mov dword [gfx_base],COMP353_BOOT
 mov dword [gfx_pitch],1600
 mov byte [wdm_ready153],1
 call desktop_remove_fixture237
 call wm_paint
 call comp_boot_finish
 jc fatal
 call ui_font_finish156
 call ul_video_restore394
 mov esi,wm_ready
 call debug_string
 jmp .done
.rejected:
 mov [gui219_failure+4],eax
 mov byte [comp_ready],0
 ; No framebuffer publication on failure. Release the compositor's pages.
 call comp_release_graphics353
 push ebx
 mov ebx,COMP353_BOOT
 mov ecx,[comp_surface_bytes260]
 call comp_free_region353
 pop ebx
.restore_gfx352:
 pop dword [gfx_height]
 pop dword [gfx_width]
 pop dword [gfx_pitch]
 pop dword [gfx_base]
.unmap_full:
 mov ecx,235
.unmap_partial:
 test ecx,ecx
 jz .report
 dec ecx
 mov eax,ecx
 shl eax,12
 add eax,ebx
 call unmap_page
 jmp .unmap_partial
.report:
 mov edi,gui219_failure
 call textui30_event
.done:
 popad
 popfd
 ret
textui30_gui_pending219 db 0
align 4
gui219_failure dd 4,0,0,0

; GUI environment switch: consume the pending choice only in the kernel
; idle loop, after all input and Ring-3 callbacks have returned.
environment_switch221:
 pushfd
 cli
 pushad
 mov ebp,[environment_pending221]
 test ebp,ebp
 jz .done
 mov dword [environment_pending221],0
 cmp dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI
 jne .desktop
 cmp ebp,5
 jne .done
 cmp byte [textui30_ready],1
 jne .done
 jmp .persist
.desktop:
 cmp dword [BI+BI_TARGET],BOOT_TARGET_DESKTOP
 jne .done
 cmp byte [wdm_ready153],1
 jne .reject
 cmp byte [comp_ready],1
 jne .reject
 cmp byte [gfx_active],1
 jne .reject
.persist:
 ; Persist the original boot registry if it owns a native CM snapshot.
 call native_save
 cmp byte [native_ready],1
 jne .prepare
 cmp dword [native_last_error],0
 jne .reject
.prepare:
 mov eax,ebp
 call ul_switch_environment221
 cmp ebp,5
 je .power228
 cmp eax,1
 jne .reject
 cmp ebp,BOOT_TARGET_TEXTUI
 je .text
 ; Native retro renderers use the hardware framebuffer, not COMP_DESK.
 mov eax,[comp_hw_base]
 mov [gfx_base],eax
 mov eax,[comp_hw_pitch]
 mov [gfx_pitch],eax
 mov eax,ebp
 call retro_boot
 jc .abort_retro
 mov eax,ebp
 or eax,0x100
 call ul_switch_environment221
 cmp eax,1
 jne .abort_retro
 mov [BI+BI_TARGET],ebp
 jmp .commit
.abort_retro:
 mov eax,ebp
 or eax,0x200
 call ul_switch_environment221
 mov byte [retro_wb_active],0
 mov byte [retro_c64_active],0
 mov byte [retro_pe174],0
 jmp .reject
.text:
 ; Unmap just the old RGB565 LFB mapping (validated QEMU pitch) so the
 ; existing text->GUI path can allocate it again on a later round trip.
 mov ebx,[BI+BI_FB]
 mov ecx,235
.unmap_fb:
 mov eax,ebx
 call unmap_page
 add ebx,4096
 loop .unmap_fb
 mov dword [BI+BI_VIDEO],0
 mov dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI
 mov dword [BI+BI_FB],0xb8000
 mov dword [BI+BI_PITCH],160
 mov dword [BI+BI_WIDTH],80
 mov dword [BI+BI_HEIGHT],25
.commit:
 mov byte [gfx_active],0
 mov byte [wdm_ready153],0
 mov byte [native_ready],0
 mov byte [comp_ready],0
 mov byte [comp_dirty],0
 mov byte [gfx_cursor_visible],0
 mov dword [wm_button],0
 mov byte [desktop_icon_capture],0
 mov byte [desk_cancel237],0
 mov dword [font_capture237],0
 mov dword [wm_drag],0
 mov dword [wm_resize_id],0
 mov byte [btn_state167],0
 mov byte [dlg_button_state154],0
 mov dword [frame_capture221],0
 mov eax,[input_head]
 mov [input_tail],eax
 ; No process retains an application compositor surface; page tables are
 ; shared but not reclaimed by unmap_page. The retro surface is separate.
 call comp_release_graphics353
 mov edi,comp_valid
 xor eax,eax
 mov ecx,WM_MAX155
 rep stosb
 cmp ebp,BOOT_TARGET_TEXTUI
 jne .done
 call textui30_init
 jnc .done
 call textui_draw
 jmp .done
.power228:
 ; Supervisor returns a validated PM1 control port only after disk sync.
 test eax,eax
 jle .reject
 mov edx,eax
 in ax,dx
 and ax,0xc3ff
 or ax,0x2000
 out dx,ax
 ; On QEMU the guest shutdown request terminates the VM. If it is
 ; ignored, return to the desktop rather than force a reset.
 jmp .reject
.reject:
 cmp dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI
 jne .reject_gui
 mov edi,power_failure228
 call textui30_event
 jmp .done
.reject_gui:
 mov eax,3
 cmp ebp,5
 jne .show
 mov eax,4
.show:
 call modal_open221
 ; If a staged text-mode init failed, the supervisor has restored graphics.
 mov byte [comp_first],0
 call wm_paint
.done:
 popad
 popfd
 ret

align 4
power_failure228 dd 5,0,0,0
