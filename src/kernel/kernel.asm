bits 32
%ifndef STAGE
%define STAGE 30
%endif
%ifdef SHELL54
 %define RDP_TRAY280 1 ; local status is independent of the optional server
 %define USERLAND_TEST50 1 ; reuse the ring-3 fault bridge, not the fixture test
%endif
%include "bootinfo.inc"
%include "bootlayout.inc"
org KERNEL

start:
 cld
 cmp esi,BI
 jne fatal
 cmp dword [esi],BI_MAGIC
 jne fatal
 cmp dword [esi+4],BI_SIZE
 jne fatal
%if STAGE >= 30
 mov eax,[esi+BI_TARGET]
 cmp eax,BOOT_TARGET_TEXTUI
 jb .boot_target_default
 cmp eax,BOOT_TARGET_AMIGA
 jbe .boot_target_ok
.boot_target_default:
 cmp dword [BI+BI_VIDEO],1
 jne .boot_target_text
 mov dword [BI+BI_TARGET],BOOT_TARGET_DESKTOP
 jmp .boot_target_ok
.boot_target_text:
 mov dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI
.boot_target_ok:

%endif
%if STAGE >= 3
 call idt_init
 call idt_selftest
 jc fatal
%if STAGE >= 30
 mov esi,release160fix1
 call debug_string
%endif
%endif
 call pmm_init
 jc fatal
 call alloc_page
 jc fatal
 mov [page_a],eax
 call alloc_page
 jc fatal
 cmp eax,[page_a]
 je fatal
 mov [page_b],eax
 mov edi,eax
 mov dword [edi],0x12345678
 cmp dword [edi],0x12345678
 jne fatal
 mov eax,[page_a]
 call free_page
 jc fatal
 mov eax,[page_a]
 call free_page
 jnc fatal
 mov eax,KERNEL
 call free_page
 jnc fatal
 call alloc_page
 jc fatal
 cmp eax,[page_a]
 jne fatal
 call free_page
 jc fatal
 mov eax,[page_b]
 call free_page
 jc fatal
 mov eax,[pmm_free]
 cmp eax,[pmm_total]
 jne fatal
 mov esi,video_text
 cmp dword [BI+BI_VIDEO],1
 jne .report
 mov esi,video_graphics
.report:
 call debug_string
%if STAGE >= 5
 call vmm_init
 jc vmm_failure
 call vmm_selftest
 jc vmm_failure
%endif
%if STAGE >= 6
 call heap_init
 jc heap_failure
 call heap_selftest
 jc heap_failure
%endif
%ifdef TEST_PAGEFAULT
 mov eax,[VMM_ALIAS]
%endif
%ifdef TEST_FAULT
 ; Genuine #GP: invalid selector outside the GDT.
 mov ax,0x18
 mov ds,ax
%endif
%if STAGE >= 4
 call irq_selftest
 jc fatal
%if STAGE >= 30
 call ata_boot_recover381
%endif
%endif
%if STAGE >= 7
 call scheduler_selftest
 jc fatal
%endif
%if STAGE >= 8
 call fs_selftest
 jc fatal
%endif
%if STAGE >= 9
 call pe_selftest
 jc fatal
%endif
%if STAGE >= 10
 call hal_selftest
 jc fatal
%if STAGE >= 25
 call video255_scan
 call video291_init
 call bochs256_probe
 jc .video257_done
 call video257_init
.video257_done:
%endif
%endif
%if STAGE >= 11
 call ob_selftest
 jc fatal
%endif
%if STAGE >= 12
 call io_selftest
 jc fatal
%endif
%if STAGE >= 13
 call nt_selftest
 jc fatal
%endif
%if STAGE >= 15
 call pnp_selftest
 jc fatal
%elif STAGE >= 14
 call wdm_selftest
 jc fatal
%endif
%if STAGE >= 18
 call ps_selftest
 jc fatal
%elif STAGE >= 16
 call user_selftest
 jc fatal
%endif
%if STAGE >= 21
 call cm_selftest
 jc fatal
%endif
%if STAGE >= 22
 call abi22_selftest
 jc fatal
%endif
%if STAGE >= 23
 call fatw_selftest
 jc fatal
%endif
%if STAGE >= 24
 call input_selftest
 jc fatal
 call ps2_init
 jc .ps2_bad
 mov esi,ps2_ok
 call debug_string
 jmp .ps2_done
.ps2_bad:
 mov esi,ps2_error
 call debug_string
.ps2_done:
%endif
%if STAGE >= 25
 call gfx_selftest
 jc fatal
%if STAGE >= 26
 call wm_selftest
 jc fatal
%if STAGE >= 27
 call dlg_selftest
 jc fatal
%if STAGE >= 28
 call sh_selftest
 jc fatal
%endif
%endif
%endif
%ifdef USERLAND_TEST50
 %ifndef SHELL54
 call ul_boot_test50
 %endif
%endif
%ifdef NATIVE28
 call native_boot
%if STAGE >= 30
 call audio_dma190_boot
 call net30_boot
 %ifndef USB_STORAGE69
 call usb30_boot
 %endif
%endif
%endif
 cmp dword [BI+BI_VIDEO],1
 jne .gfx_checked
 call gfx_init
 jc fatal
 call video291_boot_active
 call video293_boot
%if STAGE >= 30
 mov eax,[BI+BI_TARGET]
 cmp eax,BOOT_TARGET_C64
 je .gfx_c64
 cmp eax,BOOT_TARGET_AMIGA
 je .gfx_amiga

%endif
%if STAGE >= 28
 call comp_init
 jc fatal
%if STAGE >= 30
 call ui_font_init
%endif
%endif
%if STAGE >= 26
 call wm_paint
%if STAGE >= 28
 call comp_selftest
 jc fatal
%if STAGE >= 30
 call wm_frame_selftest
 jc fatal
 call wm_cursor_selftest
 jc fatal
 ; All destructive GUI checks have used the RAM scanout. Compose the
 ; restored desktop once more before the only real framebuffer publish.
%ifdef SHELL54
 call desktop_remove_fixture237
%endif
 call wm_paint
 call comp_boot_finish
 jc fatal
%ifdef SHELL54
 ; Start the separate GUI policy process only after hardware selftests.
 cmp dword [BI+BI_TARGET],BOOT_TARGET_DESKTOP
 jne .no_wdm153
 call wdm_start153
 call ui_font_finish156
 call ul_video_restore394
.no_wdm153:
%endif
%endif
%endif
 mov esi,wm_ready
 call debug_string
%if STAGE >= 28
 mov esi,sh_ready
 call debug_string
%endif
%endif
%if STAGE >= 30
 jmp .gfx_checked
.gfx_c64:
 call retro_pm32_start
 jc fatal
%ifdef NATIVE28
 mov eax,BOOT_TARGET_C64
 call retro_boot
 jnc .c64_ready
%endif
 call boot_draw_c64
.c64_ready:
 mov byte [gfx_active],0
 jmp .gfx_checked
.gfx_amiga:
 call retro_pm32_start
 jc fatal
%ifdef NATIVE28
 cmp dword [BI+BI_AMIGA_SPLASH],AMIGA_SPLASH_MAGIC
 jne .draw_amiga_png
 mov esi,amiga_png_ok
 call debug_string
 jmp .amiga_ready
.draw_amiga_png:
 call boot_png_amiga
 jnc .amiga_ready
%endif
 ; Legacy drawing remains the safe fallback if the decoder rejects the PNG.
 call boot_draw_amiga
.amiga_ready:
 call wb_wait_splash
%ifdef NATIVE28
 mov eax,BOOT_TARGET_AMIGA
 call retro_boot
 jnc .gfx_checked
%endif
 ; Keep the prior Workbench as a static fallback on allocation/ABI failure.
 call boot_workbench
 mov byte [gfx_active],0

%endif
.gfx_checked:
%endif
 mov esi,ready
 call debug_string
 cmp dword [BI+BI_VIDEO],1
 je .gfx
%if STAGE >= 30
 cmp dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI
 jne .legacy_text
%ifdef NATIVE28
 call textui30_init
 jnc idle
%endif
 call textui_draw
 jmp idle
.legacy_text:

%endif
 mov edi,0xb8000
 mov esi,ready
 call text_string
 add edi,160
 mov esi,pages_msg
 call text_string
 mov eax,[pmm_free]
 call hex32
%if STAGE >= 4
 jmp idle
%else
 jmp halt
%endif
.gfx:
%if STAGE < 25
 mov ax,0x07e0
 call fill_screen
%endif
%if STAGE >= 4
 jmp idle
%else
 jmp halt
%endif
%if STAGE >= 6
heap_failure:
 mov esi,heap_error
 call debug_string
 jmp fatal
%endif
%if STAGE >= 5
vmm_failure:
 mov esi,vmm_error
 call debug_string
%endif
fatal:
 cli
 mov esi,failed
 call debug_string
 cmp dword [BI+BI_VIDEO],1
 je .red
 mov edi,0xb8000
 mov esi,failed
 call text_string
 jmp halt
.red:
 mov ax,0xf800
 call fill_screen
 jmp halt
%if STAGE >= 4
idle:
 sti
.loop:
%ifdef SHELL54
 cmp byte [ul_disk_pending370],0
 jne .disk_slice370
%endif
 hlt
%ifdef SHELL54
.disk_slice370:
%endif
%if STAGE >= 24
%if STAGE >= 30
 call usb30_idle
%endif
 call input_idle
%if STAGE >= 30
%ifdef SHELL54
 call textui30_switch219
 call environment_switch221
 call retro_environment_switch
%endif
%endif
%endif
%ifdef NATIVE28
 call native_idle
%if STAGE >= 30
 call pcm_idle187
 call net30_idle
%ifdef RDP278
 ; Independent of local window dragging. Keep offset 44 for the existing API.
 pushad
 mov edx,278
 call rdp_call279
 popad
%endif
 %ifdef SHELL54
 call textui30_idle70
 call ul_ftp_idle370
 %endif
 call console_tick
%endif
%endif
 cmp dword [BI+BI_VIDEO],1
 je .loop
%if STAGE >= 30
 cmp dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI
 je .loop

%endif
 mov edi,0xb8000+4*160
 mov esi,ticks_msg
 call text_string
 call timer_now
 call hex32
%if STAGE >= 7
 mov edi,0xb8000+5*160
 mov esi,switch_msg
 call text_string
 mov eax,[scheduler_switches]
 call hex32
%endif
%if STAGE >= 10
 mov edi,0xb8000+6*160
 mov esi,hal_pci_msg
 call text_string
 mov eax,[pci_count]
 call hex32
%endif
%if STAGE >= 15
 mov edi,0xb8000+7*160
 mov esi,pnp_count_msg
 call text_string
 mov eax,[pnp_count]
 call hex32
%endif
 jmp .loop
%endif
halt:
 cli
 hlt
 jmp halt

text_string:
 mov ah,0x0f
.next:
 lodsb
 test al,al
 jz .done
 stosw
 jmp .next
.done: ret

hex32:
 mov edx,eax
 mov ecx,8
.next:
 rol edx,4
 mov eax,edx
 and eax,15
 mov al,[digits+eax]
 mov ah,0x0f
 stosw
 loop .next
 ret

fill_screen:
 mov edi,[BI+BI_FB]
 mov edx,[BI+BI_PITCH]
 mov ebx,600
.row:
 push edi
 mov ecx,800
 rep stosw
 pop edi
 add edi,edx
 dec ebx
 jnz .row
 ret

%if STAGE >= 30
text_string_attr:
 push eax
.next:
 lodsb
 test al,al
 jz .done
 stosw
 jmp .next
.done:
 pop eax
 ret

textui_draw:
%ifdef SHELL54
 pushad
 mov edi,0xb8000
 mov ax,0x0720
 mov ecx,80*25
 rep stosw
 mov edi,0xb8000
 mov esi,shell54_failed
 mov ah,0x07
 call text_string_attr
 popad
 ret
%else
 pushad
 mov edi,0xb8000
 mov ax,0x1e20
 mov ecx,80*25
 rep stosw
 mov edi,0xb8000
 mov ax,0x7020
 mov ecx,80
 rep stosw
 mov edi,0xb8000+2
 mov esi,tv_menu
 mov ah,0x70
 call text_string_attr
 mov edi,0xb8000+24*160
 mov ax,0x3020
 mov ecx,80
 rep stosw
 mov edi,0xb8000+24*160+2
 mov esi,tv_status
 mov ah,0x30
 call text_string_attr
 mov edi,0xb8000+4*160+18*2
 mov esi,tv_box1
 mov ah,0x1f
 call text_string_attr
 mov edi,0xb8000+5*160+18*2
 mov esi,tv_box2
 mov ah,0x1e
 call text_string_attr
 mov edi,0xb8000+6*160+18*2
 mov esi,tv_box3
 mov ah,0x1e
 call text_string_attr
 mov edi,0xb8000+7*160+18*2
 mov esi,tv_box4
 mov ah,0x1e
 call text_string_attr
 mov edi,0xb8000+8*160+18*2
 mov esi,tv_box5
 mov ah,0x1e
 call text_string_attr
 mov edi,0xb8000+11*160+11*2
 mov esi,tv_msg1
 mov ah,0x1e
 call text_string_attr
 mov edi,0xb8000+13*160+11*2
 mov esi,tv_msg2
 mov ah,0x1e
 call text_string_attr
 mov edi,0xb8000+15*160+11*2
 mov esi,tv_msg3
 mov ah,0x1e
 call text_string_attr
 popad
 ret
%endif

boot_draw_c64:
 pushad
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov dx,0x51aa
 call gfx_fillrect
 mov eax,70
 mov ebx,55
 mov ecx,580
 mov esi,430
 mov dx,0x0017
 call gfx_fillrect
 mov dx,0xbdf7
 call gfx_rectangle
 mov eax,225
 mov ebx,30
 mov esi,c64_title
 mov dx,0xffff
 call gfx_textout
 mov edi,0
.c64_rows:
 mov eax,92
 mov ebx,92
 mov ecx,edi
 imul ecx,16
 add ebx,ecx
 mov esi,c64_row_a
 mov dx,0x7fff
 test edi,1
 jz .c64_text
 mov esi,c64_row_b
 mov dx,0x07ff
.c64_text:
 call gfx_textout
 inc edi
 cmp edi,18
 jb .c64_rows
 mov eax,170
 mov ebx,530
 mov esi,c64_footer
 mov dx,0xffff
 call gfx_textout
 popad
 ret

boot_draw_amiga:
 pushad
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov dx,0xdefb
 call gfx_fillrect
 mov eax,302
 mov ebx,170
 mov ecx,190
 mov esi,180
 mov dx,0x5a92
 call gfx_fillrect
 mov dx,0x0000
 call gfx_rectangle
 mov eax,371
 mov ebx,176
 mov ecx,72
 mov esi,52
 mov dx,0xbdf7
 call gfx_fillrect
 mov dx,0x0000
 call gfx_rectangle
 mov eax,392
 mov ebx,188
 mov ecx,24
 mov esi,28
 mov dx,0x0017
 call gfx_fillrect
 mov dx,0x0000
 call gfx_rectangle
 mov eax,347
 mov ebx,266
 mov ecx,98
 mov esi,44
 mov dx,0xc618
 call gfx_fillrect
 mov dx,0x0000
 call gfx_rectangle
 mov eax,340
 mov ebx,285
 mov esi,amiga_text1
 mov dx,0x0000
 call gfx_textout
 mov eax,340
 mov ebx,298
 mov esi,amiga_text2
 mov dx,0x0000
 call gfx_textout
 mov eax,324
 mov ebx,344
 mov esi,amiga_title
 mov dx,0x0000
 call gfx_textout
 mov eax,250
 mov ebx,360
 mov ecx,84
 mov esi,108
 mov dx,0xe71c
 call gfx_fillrect
 mov dx,0x0000
 call gfx_rectangle
 mov eax,228
 mov ebx,406
 mov ecx,24
 mov esi,54
 mov dx,0xe71c
 call gfx_fillrect
 mov dx,0x0000
 call gfx_rectangle
 mov eax,236
 mov ebx,440
 mov ecx,72
 mov esi,18
 mov dx,0xe71c
 call gfx_fillrect
 mov dx,0x0000
 call gfx_rectangle
 mov eax,308
 mov ebx,372
 mov ecx,12
 mov esi,72
 mov dx,0x0000
 call gfx_fillrect
 mov eax,238
 mov ebx,402
 mov ecx,72
 mov esi,12
 mov dx,0x0000
 call gfx_fillrect
 popad
 ret
%endif
debug_string:
.next:
 lodsb
 test al,al
 jz .done
 out 0xe9,al
 jmp .next
.done: ret
%if STAGE >= 30
%ifdef SHELL54
shell54_failed db 'SHELL32.EXE unavailable. See debug log; legacy build is optional.',0
%else
tv_menu db ' File  Edit  Search  Run  Window  Help',0
tv_status db ' F1 Help  F10 Menu  Alt-X Exit  Turbo Vision Style Preview',0
tv_box1 db '+------------------------------------------+',0
tv_box2 db '|          dBASE 2026 Text-Mode 80x25      |',0
tv_box3 db '|------------------------------------------|',0
tv_box4 db '|     Blue/Yellow text desktop preview     |',0
tv_box5 db '+------------------------------------------+',0
tv_msg1 db 'Boot target 1 selected from the new cursor-key loader menu.',0
tv_msg2 db 'Use this text-mode shell as the Turbo Vision like environment.',0
tv_msg3 db 'Stage 30 Fix 9 keeps the menu and status line permanently visible.',0
%endif
c64_title db 'COMMODORE C64 SIMULATOR',0
c64_row_a db 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 <>[]{}#$%&*-+=',0
c64_row_b db '0123456789 ABCDEFGHIJKLMNOPQRSTUVWXYZ ()/\:;.,!?@',0
c64_footer db 'READY.    PRESS RESET TO RETURN TO THE BOOT MENU.',0
amiga_text1 db 'AMIGA',0
amiga_text2 db 'WORKBENCH',0
amiga_title db 'AMIGA 500 SIMULATOR PREVIEW',0

%endif
video_text db 'VIDEO=TEXT ',0
video_graphics db 'VIDEO=GRAPHICS ',0
%if STAGE >= 30
release160fix1 db 'REACTOS DE STAGE 335',10,0
%endif
%if STAGE >= 30
ready db 'ReactOS DE Stage 30: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 30: PMM ERROR',0
%elif STAGE >= 29
ready db 'ReactOS DE Stage 29: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 29: PMM ERROR',0
%elif STAGE >= 28
ready db 'ReactOS DE Stage 28: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 28: PMM ERROR',0
%elif STAGE >= 27
ready db 'ReactOS DE Stage 27: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 27: PMM ERROR',0
%elif STAGE >= 26
ready db 'ReactOS DE Stage 26: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 26: PMM ERROR',0
%elif STAGE >= 25
ready db 'ReactOS DE Stage 25: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 25: PMM ERROR',0
%elif STAGE >= 24
ready db 'ReactOS DE Stage 24: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 24: PMM ERROR',0
%elif STAGE >= 23
ready db 'ReactOS DE Stage 23: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 23: PMM ERROR',0
%elif STAGE >= 22
ready db 'ReactOS DE Stage 22: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 22: PMM ERROR',0
%elif STAGE >= 21
ready db 'ReactOS DE Stage 21: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 21: PMM ERROR',0
%elif STAGE >= 20
ready db 'ReactOS DE Stage 20: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 20: PMM ERROR',0
%elif STAGE >= 19
ready db 'ReactOS DE Stage 19: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 19: PMM ERROR',0
%elif STAGE >= 18
ready db 'ReactOS DE Stage 18: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 18: PMM ERROR',0
%elif STAGE >= 17
ready db 'ReactOS DE Stage 17: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 17: PMM ERROR',0
%elif STAGE >= 16
ready db 'ReactOS DE Stage 16: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 16: PMM ERROR',0
%elif STAGE >= 15
ready db 'ReactOS DE Stage 15: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 15: PMM ERROR',0
%elif STAGE >= 14
ready db 'ReactOS DE Stage 14: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 14: PMM ERROR',0
%elif STAGE >= 13
ready db 'ReactOS DE Stage 13: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 13: PMM ERROR',0
%elif STAGE >= 12
ready db 'ReactOS DE Stage 12: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 12: PMM ERROR',0
%elif STAGE >= 11
ready db 'ReactOS DE Stage 11: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 11: PMM ERROR',0
%elif STAGE >= 10
ready db 'ReactOS DE Stage 10: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 10: PMM ERROR',0
%elif STAGE >= 9
ready db 'ReactOS DE Stage 9: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 9: PMM ERROR',0
%elif STAGE >= 8
ready db 'ReactOS DE Stage 8: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 8: PMM ERROR',0
%elif STAGE >= 7
ready db 'ReactOS DE Stage 7: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 7: PMM ERROR',0
%elif STAGE >= 6
ready db 'ReactOS DE Stage 6: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 6: PMM ERROR',0
%elif STAGE >= 5
ready db 'ReactOS DE Stage 5: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 5: PMM ERROR',0
%elif STAGE >= 4
ready db 'ReactOS DE Stage 4: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 4: PMM ERROR',0
%elif STAGE >= 3
ready db 'ReactOS DE Stage 3: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 3: PMM ERROR',0
%else
ready db 'ReactOS DE Stage 2: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 2: PMM ERROR',0
%endif
%if STAGE >= 5
vmm_error db 'VMM SELFTEST ERROR',10,0
%endif
pages_msg db 'Free pages (hex): ',0
digits db '0123456789ABCDEF'
page_a dd 0
page_b dd 0
%include "pmm.asm"
%if STAGE >= 3
%include "idt.asm"
%endif
%if STAGE >= 4
%include "irq.asm"
%include "timer.asm"
%include "pic8259.asm"
%include "pit8254.asm"
%endif
%if STAGE >= 5
%include "paging.asm"
%include "vmm.asm"
%include "pagefault.asm"
%endif
%if STAGE >= 6
%include "heap.asm"
%include "pool.asm"
%include "heaptest.asm"
%if STAGE >= 7
%include "scheduler.asm"
%include "thread.asm"
%include "schedtest.asm"
%endif
%if STAGE >= 8
%include "ata.asm"
%include "blockdevice.asm"
%include "fat.asm"
%include "vfs.asm"
%if STAGE >= 23
%include "fatwrite.asm"
%include "fatwtest.asm"
%endif
%include "fstest.asm"
%endif
%if STAGE >= 9
%include "pe32.asm"
%include "sections.asm"
%include "reloc.asm"
%include "imports.asm"
%include "exports.asm"
%include "petest.asm"
%if STAGE >= 10
%include "pci.asm"
%include "pci_owner277.asm"
%include "pci_resource272.asm"
%include "pci_registry273.asm"
%include "portio.asm"
%include "resources.asm"
%include "cmos.asm"
%include "rtc.asm"
%include "hal.asm"
%endif
%if STAGE >= 11
%include "object.inc"
%include "object.asm"
%include "handle.asm"
%include "directory.asm"
%include "namespace.asm"
%include "obtest.asm"
%endif
%if STAGE >= 12
%include "io.inc"
%include "iomgr.asm"
%include "driver.asm"
%include "device.asm"
%include "irp.asm"
%include "dispatch.asm"
%include "iotest.asm"
%endif
%if STAGE >= 13
%include "ntapi.asm"
%include "ntexports.asm"
%include "nttest.asm"
%endif
%if STAGE >= 14
%include "imports14.asm"
%include "driverloader.asm"
%endif
%if STAGE >= 15
%include "pnp.asm"
%include "devnode.asm"
%include "drivermatch.asm"
%include "power.asm"
%include "pnptest.asm"
%endif
%if STAGE >= 16
%include "usermode.asm"
%include "exeloader.asm"
%if STAGE >= 18
%include "process.asm"
%include "userthread.asm"
%if STAGE >= 19
%include "ssdt.asm"
%if STAGE >= 20
%include "userdll.asm"
%if STAGE >= 21
%include "registry.asm"
%include "cmtest.asm"
%if STAGE >= 22
%include "rtl22.asm"
%include "ntio22.asm"
%include "abi22test.asm"
%endif
%endif
%endif
%endif
%endif
%if STAGE >= 24
%include "ps2.asm"
%include "input.asm"
%include "inputtest.asm"
%endif
%if STAGE >= 25
%include "video_manager255.asm"
%include "video_adapter291.asm"
%include "video_monitor293.asm"
%include "bochs256.asm"
%include "video_surface257.asm"
%include "video_mode258.asm"
%include "video_pixels260.asm"
%include "video_mmio270.asm"
%include "gfx.asm"
%include "cursor.asm"
%include "gfxtest.asm"
%if STAGE >= 26
%include "window.asm"
%include "desktop.asm"
%include "wmtest.asm"
%if STAGE >= 27
%include "dialog.asm"
%include "dlgtest.asm"
%if STAGE >= 28
%include "shell28.asm"
%include "shelltest.asm"
%include "compositor.asm"
%if STAGE >= 30
%include "retro_pm32.asm"
%include "frame30.asm"
%include "uifont30.asm"
%include "cursor30.asm"
%include "cursortest30.asm"
%include "frametest30.asm"
%endif
%ifdef NATIVE28
%include "nativebridge.asm"
%if STAGE >= 30
%include "network30.asm"
%include "console30.asm"
%include "consolewheel153.asm"
%ifdef SHELL54
%include "wdm153.asm"
%endif
%include "shell30.asm"
%include "usb30.asm"
%include "amiga_png30.asm"
%include "workbench30.asm"
%include "retro30.asm"
%include "menubar30.asm"
%include "taskswitch154.asm"
%include "start155.asm"
%ifdef RDP_TRAY280
%include "rdptray279.asm"
%endif
%include "editor158.asm"
%include "controls158.asm"
%ifdef SHELL54
%include "messagebox193.asm"
%include "panel159.asm"
%include "mdi240.asm"
%include "apps168.asm"
%include "explorer169.asm"
%include "fontlist237.asm"
%include "dirty239.asm"
%endif
%include "textui30.asm"
%ifdef SHELL54
%include "desktop219.asm"
%include "frame221.asm"
%endif
%endif
%endif
%endif
%endif
%endif
%endif
%endif ; STAGE >= 16
%endif ; STAGE >= 9
%endif ; STAGE >= 6
%ifdef USERLAND_TEST50
%include "userlandboot50.asm"
; build.py links and appends the C module exactly at this aligned label.
; GCC aligns the C API table to a 32-byte boundary.
align 32, db 0

ul_boot_module50:
%endif
; Default/direct NASM builds retain the original fixed-size guard.
; build.py Stage 30 requests the raw image, checks the exact size and pads it.
%ifndef KERNEL_UNPADDED
times KERNEL_BYTES-($-$$) db 0
%endif
