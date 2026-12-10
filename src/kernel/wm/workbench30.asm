; Amiga 500 Workbench 1.3-inspired preview (not an Amiga emulator).
; Uses the uploaded Workbench reference layout and a dedicated Amiga-style
; mouse pointer driven by the existing USB/PS2 mouse input path.
WB_SURFACE equ COMP_BOOT_END
WB_END equ WB_SURFACE+0x100000
WB_BLUE equ 0x0516
WB_BLUE_DARK equ 0x0412
WB_BLUE_LIGHT equ 0x15bf
WB_ORANGE equ 0xfc40
WB_WHITE equ 0xffff
WB_BLACK equ 0x0000
WB_GRAY equ 0xbdf7
WB_SHADOW equ 0x7bef
WB_SPLASH_TICKS equ 300
WB_CUR_W equ 15
WB_CUR_H equ 16
WB_CUR_FILL equ WB_ORANGE

; Wrap-safe 100 Hz PIT elapsed-time check. EAX=start, EDX=current.
wb_delay_elapsed:
 sub edx,eax
 cmp edx,WB_SPLASH_TICKS
 ret

; Called after displaying the PNG (or legacy fallback). PIT/IRQ0 is already
; initialized by irq_selftest. Keep IRQs on while waiting, restore original IF.
wb_wait_splash:
 pushfd
 pushad
 call timer_now
 mov ebp,eax
 sti
.wait:
 hlt
 call timer_now
 mov edx,eax
 mov eax,ebp
 call wb_delay_elapsed
 jb .wait
 popad
 popfd
 ret

boot_workbench:
 pushfd
 pushad
 cli
 mov ebx,WB_SURFACE
.alloc:
 call alloc_page
 jc .release_bad
 mov edx,eax
 mov eax,ebx
 call map_page
 jc .free_failed
 add ebx,4096
 cmp ebx,WB_END
 jb .alloc
 push dword [gfx_base]
 push dword [gfx_pitch]
 mov dword [gfx_base],WB_SURFACE
 mov dword [gfx_pitch],1600
 call wb_draw
 pop dword [gfx_pitch]
 pop dword [gfx_base]
 push ebx
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov ebp,WB_SURFACE
 call gfx_bitblt
 pop ebx
 mov ebp,1
 jmp .release
.free_failed:
 mov eax,edx
 call free_page
.release_bad:
 xor ebp,ebp
.release:
 cmp ebx,WB_SURFACE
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
 mov byte [wb_active],1
 mov byte [wb_cursor_visible],0
 cmp dword [gfx_cursor_x],0
 jne .cursor_y
 mov dword [gfx_cursor_x],535
.cursor_y:
 cmp dword [gfx_cursor_y],0
 jne .cursor_show
 mov dword [gfx_cursor_y],304
.cursor_show:
 call wb_cursor_present
 mov esi,wb_ok
 call debug_string
 popad
 popfd
 clc
 ret
.bad:
 mov esi,wb_error
 call debug_string
 popad
 popfd
 stc
 ret

; Table driven, fully composed Workbench. All coordinates fit 800x600.
; rect record: x,y,w,h,color (five dwords); label record: x,y,color,text.
wb_draw:
 pushad
 mov edi,wb_rects
.rect:
 cmp edi,wb_rects_end
 jae .labels
 mov eax,[edi]
 mov ebx,[edi+4]
 mov ecx,[edi+8]
 mov esi,[edi+12]
 mov edx,[edi+16]
 call gfx_fillrect
 add edi,20
 jmp .rect
.labels:
 mov edi,wb_labels
.label:
 cmp edi,wb_labels_end
 jae .done
 mov eax,[edi]
 mov ebx,[edi+4]
 mov edx,[edi+8]
 mov esi,[edi+12]
 call gfx_textout
 add edi,16
 jmp .label
.done: popad
 ret

; Restore the previously saved cursor background, if any.
wb_cursor_hide:
 pushad
 cmp byte [wb_active],1
 jne .done
 cmp byte [wb_cursor_visible],1
 jne .done
 mov eax,[wb_cursor_draw_x]
 mov ebx,[wb_cursor_draw_y]
 mov ecx,WB_CUR_W
 mov esi,WB_CUR_H
 mov ebp,wb_cursor_saved
 call gfx_bitblt
 mov byte [wb_cursor_visible],0
.done:
 popad
 ret

; Draw an Amiga-style orange pointer using the global mouse hotspot.
wb_cursor_show:
 pushad
 cmp byte [wb_active],1
 jne .done
 cmp byte [wb_cursor_visible],0
 jne .done
 mov eax,[gfx_cursor_x]
 mov ebx,[gfx_cursor_y]
 mov ecx,[gfx_width]
 sub ecx,WB_CUR_W
 cmp eax,ecx
 jbe .xok
 mov eax,ecx
.xok:
 mov ecx,[gfx_height]
 sub ecx,WB_CUR_H
 cmp ebx,ecx
 jbe .yok
 mov ebx,ecx
.yok:
 mov [wb_cursor_draw_x],eax
 mov [wb_cursor_draw_y],ebx
 call gfx_address
 jc .done
 mov esi,wb_cursor_saved
 mov ecx,WB_CUR_H
.save_row:
 push edi
 push ecx
 mov ecx,WB_CUR_W
.save_px:
 mov ax,[edi]
 mov [esi],ax
 add esi,2
 add edi,2
 loop .save_px
 pop ecx
 pop edi
 add edi,[gfx_pitch]
 loop .save_row
 mov eax,[wb_cursor_draw_x]
 mov ebx,[wb_cursor_draw_y]
 xor esi,esi
.draw_row:
 push eax
 movzx edi,word [wb_cursor_outline+esi*2]
 movzx ebp,word [wb_cursor_fill+esi*2]
 mov ecx,WB_CUR_W
.draw_px:
 test edi,16384
 jz .skip_px
 xor edx,edx
 test ebp,16384
 jz .plot_px
 mov dx,WB_CUR_FILL
.plot_px:
 call gfx_setpixel
.skip_px:
 shl edi,1
 shl ebp,1
 inc eax
 loop .draw_px
 pop eax
 inc ebx
 inc esi
 cmp esi,WB_CUR_H
 jb .draw_row
 mov byte [wb_cursor_visible],1
.done:
 popad
 ret

wb_cursor_present:
 pushad
 cmp byte [wb_active],1
 jne .done
 call wb_cursor_hide
 call wb_cursor_show
.done:
 popad
 ret

wb_rects:
 dd 0,0,800,600,WB_BLUE
 ; top bar
 dd 0,0,800,20,WB_WHITE
 dd 0,20,800,2,WB_BLACK
 dd 754,3,14,13,WB_BLACK
 dd 757,6,8,7,WB_WHITE
 dd 771,3,14,13,WB_BLACK
 dd 774,6,8,7,WB_WHITE
 dd 788,3,14,13,WB_BLACK
 dd 791,6,8,7,WB_WHITE
 ; right desktop disk icons
 dd 665,54,58,42,WB_BLACK
 dd 668,57,52,36,WB_WHITE
 dd 674,60,28,11,WB_BLACK
 dd 677,62,22,7,WB_BLUE_DARK
 dd 676,77,36,10,WB_ORANGE
 dd 662,126,62,42,WB_BLACK
 dd 665,129,56,36,WB_WHITE
 dd 671,132,32,11,WB_BLACK
 dd 674,134,26,7,WB_BLUE_DARK
 dd 673,149,39,11,WB_ORANGE
 ; upper workbench window
 dd 60,58,470,208,WB_BLACK
 dd 62,60,466,204,WB_WHITE
 dd 64,62,462,18,WB_WHITE
 dd 64,80,462,2,WB_BLACK
 dd 64,82,462,180,WB_BLUE
 dd 66,84,8,158,WB_ORANGE
 dd 505,82,21,160,WB_WHITE
 dd 510,109,11,89,WB_GRAY
 dd 505,82,21,18,WB_BLACK
 dd 505,224,21,18,WB_BLACK
 dd 66,243,439,17,WB_WHITE
 dd 101,246,219,11,WB_GRAY
 dd 505,243,21,17,WB_BLACK
 ; gadgets upper window
 dd 67,64,12,12,WB_BLACK
 dd 70,67,6,6,WB_ORANGE
 dd 489,64,12,12,WB_BLACK
 dd 492,67,6,6,WB_WHITE
 dd 505,64,12,12,WB_BLACK
 dd 508,67,6,6,WB_WHITE
 ; lower prefs window
 dd 167,289,396,160,WB_BLACK
 dd 169,291,392,156,WB_WHITE
 dd 171,293,388,18,WB_WHITE
 dd 171,311,388,2,WB_BLACK
 dd 171,313,388,132,WB_BLUE
 dd 538,313,21,110,WB_WHITE
 dd 543,338,11,64,WB_GRAY
 dd 171,428,367,17,WB_WHITE
 dd 214,431,178,11,WB_GRAY
 dd 538,428,21,17,WB_BLACK
 ; gadgets lower window
 dd 174,295,12,12,WB_BLACK
 dd 177,298,6,6,WB_WHITE
 dd 523,295,12,12,WB_BLACK
 dd 526,298,6,6,WB_WHITE
 dd 539,295,12,12,WB_BLACK
 dd 542,298,6,6,WB_WHITE
 ; upper drawer icons
 dd 102,128,58,36,WB_BLACK
 dd 105,131,52,30,WB_WHITE
 dd 105,120,24,12,WB_BLACK
 dd 108,123,18,6,WB_ORANGE
 dd 105,136,52,7,WB_ORANGE
 dd 194,128,58,36,WB_BLACK
 dd 197,131,52,30,WB_WHITE
 dd 197,120,24,12,WB_BLACK
 dd 200,123,18,6,WB_ORANGE
 dd 197,136,52,7,WB_ORANGE
 dd 286,128,58,36,WB_BLACK
 dd 289,131,52,30,WB_WHITE
 dd 289,120,24,12,WB_BLACK
 dd 292,123,18,6,WB_ORANGE
 dd 289,136,52,7,WB_ORANGE
 dd 378,128,58,36,WB_BLACK
 dd 381,131,52,30,WB_WHITE
 dd 381,120,24,12,WB_BLACK
 dd 384,123,18,6,WB_ORANGE
 dd 381,136,52,7,WB_ORANGE
 dd 134,194,58,36,WB_BLACK
 dd 137,197,52,30,WB_WHITE
 dd 137,186,24,12,WB_BLACK
 dd 140,189,18,6,WB_ORANGE
 dd 137,202,52,7,WB_ORANGE
 dd 244,194,58,36,WB_BLACK
 dd 247,197,52,30,WB_WHITE
 dd 247,186,24,12,WB_BLACK
 dd 250,189,18,6,WB_ORANGE
 dd 247,202,52,7,WB_ORANGE
 ; trashcan
 dd 427,186,38,48,WB_BLACK
 dd 430,189,32,42,WB_WHITE
 dd 424,181,44,8,WB_BLACK
 dd 427,183,38,4,WB_ORANGE
 dd 439,175,13,6,WB_BLACK
 dd 436,194,2,29,WB_BLACK
 dd 445,194,2,29,WB_BLACK
 dd 454,194,2,29,WB_BLACK
 ; lower prefs icons
 dd 208,342,58,36,WB_BLACK
 dd 211,345,52,30,WB_WHITE
 dd 211,334,24,12,WB_BLACK
 dd 214,337,18,6,WB_ORANGE
 dd 211,350,52,7,WB_ORANGE
 dd 300,342,58,36,WB_BLACK
 dd 303,345,52,30,WB_WHITE
 dd 303,334,24,12,WB_BLACK
 dd 306,337,18,6,WB_ORANGE
 dd 303,350,52,7,WB_ORANGE
 dd 392,342,58,36,WB_BLACK
 dd 395,345,52,30,WB_WHITE
 dd 395,334,24,12,WB_BLACK
 dd 398,337,18,6,WB_ORANGE
 dd 395,350,52,7,WB_ORANGE
 ; printer icon
 dd 247,392,58,30,WB_BLACK
 dd 250,395,52,24,WB_WHITE
 dd 260,387,28,10,WB_BLACK
 dd 263,399,22,8,WB_ORANGE
 dd 257,411,34,5,WB_GRAY
 ; serial icon
 dd 340,392,58,30,WB_BLACK
 dd 343,395,52,24,WB_WHITE
 dd 350,404,38,9,WB_ORANGE
 dd 356,390,24,7,WB_BLACK
 dd 359,392,18,3,WB_WHITE

wb_rects_end:
wb_labels:
 dd 8,6,WB_BLACK,wb_release
 dd 280,66,WB_BLACK,wb_window1
 dd 677,102,WB_WHITE,wb_ram
 dd 658,174,WB_WHITE,wb_workbench_disk1
 dd 666,184,WB_WHITE,wb_workbench_disk2
 dd 108,171,WB_WHITE,wb_utilities
 dd 203,171,WB_WHITE,wb_system
 dd 287,171,WB_WHITE,wb_expansion
 dd 395,171,WB_WHITE,wb_empty
 dd 145,237,WB_WHITE,wb_shell
 dd 258,237,WB_WHITE,wb_prefs
 dd 426,241,WB_WHITE,wb_trashcan
 dd 334,297,WB_BLACK,wb_window2
 dd 204,385,WB_WHITE,wb_pointer
 dd 280,385,WB_WHITE,wb_preferences
 dd 395,385,WB_WHITE,wb_copyprefs
 dd 255,425,WB_WHITE,wb_printer
 dd 352,425,WB_WHITE,wb_serial

wb_labels_end:
wb_release db 'Workbench release,    847680 free memory',0
wb_window1 db 'Workbench 1.3',0
wb_ram db 'RAM DISK',0
wb_workbench_disk1 db 'Workbench',0
wb_workbench_disk2 db '1.3',0
wb_utilities db 'Utilities',0
wb_system db 'System',0
wb_expansion db 'Expansion',0
wb_empty db 'Empty',0
wb_shell db 'Shell',0
wb_prefs db 'Prefs',0
wb_trashcan db 'Trashcan',0
wb_window2 db 'Prefs',0
wb_pointer db 'Pointer',0
wb_preferences db 'Preferences',0
wb_copyprefs db 'CopyPrefs',0
wb_printer db 'Printer',0
wb_serial db 'Serial',0
wb_ok db 'AMIGA WORKBENCH DISPLAY OK',10,0
wb_error db 'AMIGA WORKBENCH BUFFER ERROR',10,0
wb_active db 0
wb_cursor_visible db 0
align 4
wb_cursor_draw_x dd 0
wb_cursor_draw_y dd 0
wb_cursor_outline dw 0x4000,0x6000,0x5000,0x4800,0x4400,0x4200,0x4100,0x4080,0x4040,0x4fe0,0x5ff0,0x7040,0x4080,0x0100,0x0200,0x0400
wb_cursor_fill dw    0x0000,0x2000,0x1000,0x0800,0x0400,0x0200,0x0100,0x0080,0x0040,0x07c0,0x0fe0,0x2040,0x0080,0x0100,0x0200,0x0000
wb_cursor_saved times WB_CUR_W*WB_CUR_H dw 0
