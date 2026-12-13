/* Stage 155 host boundaries are stubs; the renderer, window records,
 * allocation, hit testing, menu dispatch and task switch are real code. */
.global _start
.macro check addr,value
 cmp DWORD PTR [\addr],\value
 jne fail
.endm
.macro key scan,flags
 mov DWORD PTR [event+4],\scan
 mov DWORD PTR [event+12],\flags
 mov edi,OFFSET FLAT:event
 call wm_switch_key154
 jnc fail
.endm
.macro hover x,y
 mov DWORD PTR [gfx_cursor_x],\x
 mov DWORD PTR [gfx_cursor_y],\y
 call sh_hover155
.endm
.macro create action
 mov eax,\action
 call sm_action155
.endm
.macro textkey c,id
 mov eax,\c
 mov ebp,\id
 call sm_text_key155
.endm
.macro calckey c,id
 mov eax,\c
 mov ebp,\id
 call sm_calc_key155
.endm
_start:
 mov WORD PTR [guard],0xa55a
 cld
 mov DWORD PTR [case_no],1
 /* Same 2 boot fixtures and reserved console as the kernel. */
 mov eax,40
 mov ebx,40
 mov ecx,380
 mov edx,260
 mov esi,OFFSET FLAT:title1
 call wm_create
 jc fail
 cmp eax,1
 jne fail
 mov eax,250
 mov ebx,180
 mov ecx,420
 mov edx,300
 mov esi,OFFSET FLAT:title2
 call wm_create
 jc fail
 cmp eax,2
 jne fail
 mov DWORD PTR [wm_windows+2*WM_SIZE],96
 mov DWORD PTR [wm_windows+2*WM_SIZE+4],110
 mov DWORD PTR [wm_windows+2*WM_SIZE+8],608
 mov DWORD PTR [wm_windows+2*WM_SIZE+12],376
 mov DWORD PTR [wm_windows+2*WM_SIZE+16],OFFSET FLAT:console_title
 mov DWORD PTR [wm_windows+2*WM_SIZE+20],1
 mov eax,3
 call wm_raise
 /* Menu navigation across three levels: Programs > Accessories > Calculator. */
 mov DWORD PTR [case_no],2
 mov eax,10
 mov ebx,580
 call sh_click155
 jnc fail
 cmp BYTE PTR [sh_menu],1
 jne fail
 hover 90,325
 check sm_sub155,1
 cmp BYTE PTR [sh_hover],1
 jne fail
 hover 250,325
 check sm_third155,6
 check sm_sub_sel155,1
 mov eax,SM155_THIRD_X+30
 mov ebx,[sm_third_y155]
 add ebx,3*SM155_SUB_ROW+10
 call sh_click155
 jnc fail
 cmp BYTE PTR [sh_menu],0
 jne fail
 check wm_focus,4
 cmp BYTE PTR [sm_window_kind155+3],2
 jne fail
 /* Fill all slots and demonstrate independent scratchpad/calculator state. */
 mov DWORD PTR [case_no],3
 create 10
 create 10
 create 11
 create 5
 create 6
 create 7
 create 8
 create 9
 check wm_focus,12
 call sm_tasks155
 check sm_task_count155,12
 create 7
 check wm_focus,12
 call sm_tasks155
 check sm_task_count155,12
 textkey 65,5
 textkey 66,5
 textkey 67,6
 check sm_text_len155+4*4,2
 check sm_text_len155+5*4,1
 cmp WORD PTR [sm_text_buffers155+4*512],0x4241
 jne fail
 cmp BYTE PTR [sm_text_buffers155+5*512],67
 jne fail
 calckey 57,4
 calckey 43,4
 calckey 51,4
 calckey 61,4
 check sm_calc_states155+3*16,12
 check sm_calc_states155+6*16,0
 calckey 49,7
 calckey 47,7
 calckey 48,7
 calckey 61,7
 check sm_calc_states155+6*16+12,2
 /* Destroy and reuse a hole, reset previous text and geometry state. */
 mov DWORD PTR [case_no],4
 mov eax,5
 call wm_destroy
 jc fail
 call sm_tasks155
 check sm_task_count155,11
 create 10
 check wm_focus,5
 check sm_text_len155+4*4,0
 mov eax,5
 call wm_toggle_max
 check wm_windows+4*WM_SIZE+8,800
 check wm_windows+4*WM_SIZE+12,566
 mov eax,5
 call wm_toggle_max
 check wm_windows+4*WM_SIZE+8,360
 check wm_windows+4*WM_SIZE+12,260
 call sh_minimize
 check wm_focus,12
 mov eax,5
 call sh_activate
 check wm_focus,5
 /* Actual switch snapshot, multi-row draw, then Alt release commits. */
 mov DWORD PTR [case_no],5
 key 15,4
 check wm_switch_count154,12
 check wm_switch_selected154,1
 check wm_focus,5
 key 15,5
 key 15,4
 check wm_switch_selected154,2
 key 15,5
 cmp BYTE PTR [wm_switch_active154],1
 jne fail
 call comp_target
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov dx,WIN95_DESKTOP
 call gfx_fillrect
 call desktop_icons155
 call sh_paint155
 call wm_switch_draw154
 check sm_switch_h155,228
 check wm_switch_x154,240
 /* Selected index 2: row 0, icon x=422; double navy frame at x=418. */
 mov eax,418
 mov ebx,[sm_switch_y155]
 add ebx,30
 call gfx_getpixel
 jc fail
 cmp eax,WIN95_ACTIVE_TITLE
 jne fail
 /* Titlebar, 3rd row icon region and footer exist; check guard. */
 mov eax,244
 mov ebx,[sm_switch_y155]
 add ebx,4
 call gfx_getpixel
 jc fail
 cmp eax,WIN95_ACTIVE_TITLE
 jne fail
 cmp WORD PTR [guard],0xa55a
 jne fail
 /* First raw frame is the rendered switcher. */
 call dump_pixels
 key 0x38,1
 check publish_active,0
 check publish_focus,5
 check wm_focus,11
 /* Menu mouse/keyboard: reopen and cross gaps; Left collapses one level. */
 mov DWORD PTR [case_no],6
 mov eax,10
 mov ebx,580
 call sh_click155
 hover 90,325
 hover 225,325
 check sm_sub155,1
 hover 250,325
 check sm_third155,6
 mov DWORD PTR [event+4],0x4d
 mov DWORD PTR [event+12],2
 mov edi,OFFSET FLAT:event
 call sh_key155
 jnc fail
 check sm_key_level155,3
 mov DWORD PTR [event+4],0x4b
 mov edi,OFFSET FLAT:event
 call sh_key155
 check sm_key_level155,2
 check sm_third155,0
 hover 90,325
 hover 250,325
 check sm_third155,6
 /* Actual menu art and palette. */
 call comp_target
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov dx,WIN95_DESKTOP
 call gfx_fillrect
 call desktop_icons155
 call sh_paint155
 mov eax,8
 mov ebx,SM155_Y+3
 call gfx_getpixel
 cmp eax,WIN95_ACTIVE_TITLE
 jne fail
 mov eax,SM155_BRAND_X
 mov ebx,SM155_BRAND_Y
 call gfx_getpixel
 cmp eax,0xffe0
 jne fail
 mov eax,SM155_X+34
 mov ebx,SM155_Y+5
 call gfx_getpixel
 cmp eax,WIN95_ACTIVE_TITLE
 jne fail
 cmp WORD PTR [guard],0xa55a
 jne fail
 call dump_pixels
 /* RTC: BCD 23:59 and binary 12-hour PM -> 13:07. */
 mov DWORD PTR [case_no],7
 mov DWORD PTR [timer_ticks],100
 mov BYTE PTR [rtc_data+1],0x59
 mov BYTE PTR [rtc_data+2],0x23
 mov BYTE PTR [rtc_data+6],2
 call sh_clock_tick155
 cmp DWORD PTR [sm_clock155],0x353a3332
 jne fail
 cmp BYTE PTR [sm_clock155+4],57
 jne fail
 mov DWORD PTR [timer_ticks],200
 mov BYTE PTR [rtc_data+1],7
 mov BYTE PTR [rtc_data+2],0x81
 mov BYTE PTR [rtc_data+6],4
 call sh_clock_tick155
 cmp DWORD PTR [sm_clock155],0x303a3331
 jne fail
 cmp BYTE PTR [sm_clock155+4],55
 jne fail
 /* Small packed surfaces stay cached when another generic window is drawn. */
 mov DWORD PTR [case_no],8
 call sm_close155
 mov eax,4
 call sh_activate
 call comp_window
 check comp_extra_owner155,4
 check comp_render_count,1
 mov eax,4
 call comp_window
 check comp_render_count,1
 mov eax,5
 call comp_window
 check comp_extra_owner155,5
 check comp_render_count,2
 mov eax,4
 call comp_window
 check comp_extra_owner155,4
 check comp_render_count,2
 xor edi,edi
 jmp quit
fail: mov edi,[case_no]
quit: mov eax,60
 syscall
/* Output two real 800x600 RGB565 frames for optional inspection. */
dump_pixels:
 push rax
 push rcx
 push rdx
 push rdi
 push rsi
 mov eax,1
 mov edi,1
 mov esi,OFFSET FLAT:COMP_DESK
 mov edx,960000
 syscall
 pop rsi
 pop rdi
 pop rdx
 pop rcx
 pop rax
 ret

wm_paint:
 movzx eax,BYTE PTR [wm_switch_active154]
 mov [publish_active],eax
 mov eax,[wm_focus]
 mov [publish_focus],eax
 ret
comp_publish: ret
wm_menu_close: mov DWORD PTR [app_menu_owner],0
 ret
console_close_state: ret
console_open: ret
native_action: ret
rtc_read: clc
 ret
/* Only generic client is exercised by comp_window here. */
wm_draw_one:
 push rax
 push rbp
 mov ebp,eax
 call wm_get
 call wm_extra_draw155
 pop rbp
 pop rax
 ret
.data
.balign 4
case_no: .long 0
wm_zorder: .byte 1,2,3,4,5,6,7,8,9,10,11,12
.balign 4
wm_click_target: .long 0
wm_click_tick: .long 0
wm_click_x: .long 0
wm_click_y: .long 0
wm_maximized: .long 0
wm_restore_rects: .zero 12*16
sh_hidden: .long 0
sh_menu: .byte 0
sh_hover: .byte 0
comp_dirty: .byte 0
comp_only_cursor: .byte 0
comp_move_y0: .long 0
comp_move_y1: .long 0
comp_ready: .byte 1
gfx_active: .byte 1
native_view: .byte 0
exp_active: .byte 0
console_menu: .byte 0
.balign 4
app_menu_owner: .long 0
wm_system_menu: .long 0
wm_button: .long 0
console_right: .long 0
wm_drag: .long 0
wm_resize_id: .long 0
timer_ticks: .long 0
rtc_data: .zero 7
.balign 4
gfx_cursor_x: .long 0
gfx_cursor_y: .long 0
event: .long 1,0,0,0
publish_active: .long -1
publish_focus: .long 0
comp_focus: .zero 12*4
comp_valid: .zero 12
comp_extra_owner155: .long 0
comp_extra_slots157: .zero 16
comp_extra_large157: .long 0
comp_render_count: .long 0
comp_clicks: .long 0
comp_checked: .byte 0
dlg_clicks: .long 0
dlg_checked: .byte 0
comp_saved_target: .zero 16
gfx_base: .long COMP_DESK
gfx_pitch: .long 1600
gfx_width: .long 800
gfx_height: .long 600
sh_vertical: .asciz "ReactOS DE 2026"
title1: .asciz "WINDOW 1"
title2: .asciz "WINDOW 2"
console_title: .asciz "DOS Prompt"
.bss
.balign 4
COMP_DESK: .zero 960000
/* guard is initialized in data via separate write below; keep it contiguous. */
guard: .zero 2
COMP_WIN1: .zero 1048576
COMP_BIG_WIN2: .zero 1048576
COMP_WIN3: .zero 1048576
COMP_EXTRA155: .zero 1048576
COMP_MENU_TEXT: .zero 4096
COMP_UI_ATLAS: .zero 73246
COMP_ARIAL221: .zero 73246

COMP_ICON16_157: .zero 9216
COMP_ICON32_157: .zero 36864
COMP_ICONS_READY157: .zero 1
COMP_BRAND157: .zero 5760
COMP_BRAND_READY157: .zero 1

COMP_MOVE_BG: .zero 1048576
