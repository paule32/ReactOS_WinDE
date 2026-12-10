/* Exercise the actual translated menu and Workbench routines. */
.text
.global _start
_start:
 cld
 mov DWORD PTR [case_no],1
 /* PIT delay boundary, including counter wrap. */
 mov eax,0xffffff80
 mov edx,0xac
 call wb_delay_elapsed
 jb fail
 mov eax,0xffffff80
 mov edx,0xab
 call wb_delay_elapsed
 jae fail
 /* Simulated PIT: actual wait loop must stop after exactly 300 ticks. */
 call wb_wait_splash
 cmp DWORD PTR [fake_irqs],300
 jne fail
 mov DWORD PTR [case_no],2
 /* Workbench drawing into a separate RAM surface, then one real blit.
  * PMM mapping is simulated; all page counts and restoration are checked. */
 call boot_workbench
 jc fail
 cmp DWORD PTR [fake_allocs],256
 jne fail
 cmp DWORD PTR [fake_maps],256
 jne fail
 cmp DWORD PTR [fake_unmaps],256
 jne fail
 cmp DWORD PTR [fake_frees],256
 jne fail
 cmp DWORD PTR [gfx_base],OFFSET FLAT:pixels
 jne fail
 cmp WORD PTR [pixels],WB_WHITE
 jne fail
 cmp WORD PTR [pixels+599*1600+799*2],WB_BLUE
 jne fail
 cmp WORD PTR [pixels+61*1600+63*2],WB_WHITE
 jne fail
 cmp WORD PTR [pixels+174*1600+70*2],WB_ORANGE
 jne fail
 cmp BYTE PTR [wb_active],1
 jne fail
 cmp BYTE PTR [wb_cursor_visible],1
 jne fail
 cmp WORD PTR [guard],0xa55a
 jne fail
 cmp WORD PTR [wb_guard],0xa55a
 jne fail
 cmp DWORD PTR [text_calls],18
 jne fail
 mov DWORD PTR [case_no],3
 /* Draw local menu bar, leaving client and title pixels unchanged. */
 mov DWORD PTR [gfx_width],380
 call wm_menu_bar
 cmp WORD PTR [pixels+23*1600+4*2],WIN95_FACE
 jne fail
 cmp WORD PTR [pixels+42*1600+375*2],WIN95_SHADOW
 jne fail
 cmp WORD PTR [pixels+43*1600+4*2],WB_BLUE
 jne fail
 mov DWORD PTR [gfx_width],800
 /* Open console Edit by mouse, render popup, hover and execute Paste. */
 mov DWORD PTR [wm_focus],3
 mov DWORD PTR [gfx_cursor_x],160
 mov DWORD PTR [gfx_cursor_y],140
 mov eax,3
 mov edi,OFFSET FLAT:window
 call wm_menu_bar_press
 jnc fail
 cmp DWORD PTR [app_menu_owner],3
 jne fail
 cmp DWORD PTR [app_menu_tab],1
 jne fail
 cmp DWORD PTR [app_menu_count],2
 jne fail
 cmp DWORD PTR [app_menu_y],153
 jne fail
 cmp DWORD PTR [app_menu_x],142
 jne fail
 call wm_menu_overlay
 cmp WORD PTR [pixels+158*1600+156*2],WIN95_ACTIVE_TITLE
 jne fail
 mov DWORD PTR [gfx_cursor_x],210
 mov DWORD PTR [gfx_cursor_y],140
 call wm_menu_hover
 cmp DWORD PTR [app_menu_tab],2
 jne fail
 mov DWORD PTR [gfx_cursor_x],160
 call wm_menu_hover
 cmp DWORD PTR [app_menu_tab],1
 jne fail
 mov DWORD PTR [gfx_cursor_x],160
 mov DWORD PTR [gfx_cursor_y],179
 call wm_menu_hover
 cmp DWORD PTR [app_menu_row],1
 jne fail
 call wm_menu_click
 jnc fail
 cmp DWORD PTR [paste_calls],1
 jne fail
 cmp DWORD PTR [app_menu_owner],0
 jne fail
 mov DWORD PTR [case_no],4
 /* F10 -> View via right arrows, then Page Down via Down/Enter. */
 mov edi,OFFSET FLAT:event
 mov DWORD PTR [event+4],0x44
 call wm_menu_key
 jnc fail
 mov DWORD PTR [event+4],0x4d
 call wm_menu_key
 call wm_menu_key
 cmp DWORD PTR [app_menu_tab],2
 jne fail
 mov DWORD PTR [event+4],0x50
 call wm_menu_key
 mov DWORD PTR [event+4],0x1c
 call wm_menu_key
 cmp DWORD PTR [scroll_value],-20
 jne fail
 cmp DWORD PTR [app_menu_owner],0
 jne fail
 mov DWORD PTR [case_no],5
 /* Disabled actions never dispatch. Escape and focus changes dismiss. */
 mov DWORD PTR [wm_focus],1
 mov eax,1
 mov ecx,1
 call wm_menu_open
 call wm_menu_execute
 cmp DWORD PTR [app_menu_owner],1
 jne fail
 cmp DWORD PTR [copy_calls],0
 jne fail
 mov DWORD PTR [event+4],1
 call wm_menu_key
 jnc fail
 cmp DWORD PTR [app_menu_owner],0
 jne fail
 mov eax,1
 mov ecx,0
 call wm_menu_open
 mov DWORD PTR [wm_focus],2
 call wm_menu_hover
 cmp DWORD PTR [app_menu_owner],0
 jne fail
 mov DWORD PTR [case_no],6
 /* Explorer View/Refresh, then Font File/Install. */
 mov DWORD PTR [wm_focus],1
 mov BYTE PTR [native_view],1
 mov BYTE PTR [exp_active],1
 mov eax,1
 mov ecx,2
 call wm_menu_open
 cmp DWORD PTR [app_menu_count],4
 jne fail
 mov DWORD PTR [app_menu_row],3
 call wm_menu_execute
 cmp DWORD PTR [last_native],'r'
 jne fail
 mov BYTE PTR [exp_active],0
 mov eax,1
 xor ecx,ecx
 call wm_menu_open
 mov DWORD PTR [app_menu_row],1
 call wm_menu_execute
 cmp DWORD PTR [last_native],'i'
 jne fail
 mov DWORD PTR [case_no],7
 /* Clipping: near right edge popup stays within window and screen;
  * near taskbar it is rejected instead of drawing over the taskbar. */
 mov DWORD PTR [window+WM_X],580
 mov DWORD PTR [window+WM_W],380
 mov eax,1
 mov ecx,2
 call wm_menu_open
 cmp DWORD PTR [app_menu_owner],1
 jne fail
 cmp DWORD PTR [app_menu_x],632
 jne fail
 mov DWORD PTR [window+WM_Y],530
 call wm_menu_hover
 cmp DWORD PTR [app_menu_owner],0
 jne fail
 mov DWORD PTR [case_no],8
 /* Settings command dispatch, not a cosmetic-only menu. */
 mov DWORD PTR [window+WM_X],100
 mov DWORD PTR [window+WM_Y],110
 mov DWORD PTR [wm_focus],2
 mov eax,2
 mov ecx,1
 call wm_menu_open
 call wm_menu_execute
 cmp DWORD PTR [dialog_command],3
 jne fail
 cmp BYTE PTR [comp_valid+1],0
 jne fail
 xor ebx,ebx
 jmp exit
fail: mov ebx,[case_no]
exit: mov eax,1
 int 0x80

/* Host-only PIT/PMM, window and action services. */
timer_now: mov eax,[fake_ticks]
 ret

fake_timer_irq:
 inc DWORD PTR [fake_ticks]
 inc DWORD PTR [fake_irqs]
 ret

alloc_page:
 inc DWORD PTR [fake_allocs]
 mov eax,0x200000
 clc
 ret

map_page:
 inc DWORD PTR [fake_maps]
 clc
 ret

unmap_page:
 inc DWORD PTR [fake_unmaps]
 mov edx,0x200000
 clc
 ret

free_page:
 inc DWORD PTR [fake_frees]
 clc
 ret

sh_visible:
 cmp eax,1
 jb .not_visible
 cmp eax,3
 ja .not_visible
 mov edi,OFFSET FLAT:window
 clc
 ret
.not_visible: stc
 ret
native_action: mov [last_native],eax
 ret
console_copy: inc DWORD PTR [copy_calls]
 ret
console_paste: inc DWORD PTR [paste_calls]
 ret
console_scroll: mov [scroll_value],eax
 ret
dlg_post: mov [dialog_command],eax
 ret

dlg_dispatch:
wm_destroy:
console_open:
wm_click_reset:
wm_bevel:
debug_string:
 ret

ui_menu_bold:
ui_menu_normal:
gfx_textout:
 /* Every text origin must fit the screen. Instrumented, not font rendering. */
 cmp eax,800
 jae fail
 cmp ebx,600
 jae fail
 inc DWORD PTR [text_calls]
 ret
.data
case_no: .long 0
window: .long 100,110,380,300
wm_focus: .long 3
wm_system_menu: .long 0
sh_menu: .byte 0
console_menu: .byte 0
comp_dirty: .byte 0
comp_ready: .byte 1
gfx_active: .byte 1
native_view: .byte 0
exp_active: .byte 0
comp_valid: .byte 1,1,1
.balign 4
gfx_cursor_x: .long 0
gfx_cursor_y: .long 0
gfx_width: .long 800
gfx_height: .long 600
gfx_pitch: .long 1600
gfx_base: .long pixels
console_rows: .long 20
event: .long 1,0,0,0
text_calls: .long 0
copy_calls: .long 0
paste_calls: .long 0
scroll_value: .long 0
last_native: .long 0
dialog_command: .long 0
pixels: .space 960000
guard: .word 0xa55a
fake_ticks: .long 0xffffff80
fake_irqs: .long 0
fake_allocs: .long 0
fake_maps: .long 0
fake_unmaps: .long 0
fake_frees: .long 0
.balign 4096
wb_pixels: .space 1048576
wb_guard: .word 0xa55a
