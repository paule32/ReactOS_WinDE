/* Exercise actual window hit-test, shape selection and shadow publication. */
.global _start
.text
.macro hover x,y,shape
 inc DWORD PTR [case_no]
 mov DWORD PTR [gfx_cursor_x],\x
 mov DWORD PTR [gfx_cursor_y],\y
 call wm_cursor_update
 cmp BYTE PTR [gfx_cursor_shape],\shape
 jne fail
.endm
.macro pixel x,y,color
 cmp WORD PTR [hardware+\y*1600+\x*2],\color
 jne fail
.endm
_start:
 /* Slot 2 topmost; slot 1 partly obscured. */
 hover 251,330,1
 hover 668,330,1
 hover 460,181,2
 hover 460,478,2
 hover 251,181,3
 hover 668,181,4
 hover 251,478,4
 hover 668,478,3
 hover 260,181,3
 hover 251,190,3
 hover 265,181,2
 hover 251,195,1
 hover 400,300,0
 hover 10,10,0
 hover 665,184,0 /* Close button overlaps five-pixel top/right grip. */
 hover 636,184,0
 hover 620,184,0
 hover 80,200,1 /* Unobscured back window. */
 hover 379,250,0 /* Back window edge covered by top window. */
 hover 379,150,1
 mov DWORD PTR [wm_maximized],4
 hover 251,330,0
 mov DWORD PTR [wm_maximized],0
 mov DWORD PTR [sh_hidden],4
 hover 668,330,0
 mov DWORD PTR [sh_hidden],0
 mov DWORD PTR [wm_drag],2
 hover 251,330,0
 mov DWORD PTR [wm_drag],0
 mov BYTE PTR [console_select_capture],1
 hover 251,330,0
 mov BYTE PTR [console_select_capture],0
 mov BYTE PTR [console_menu],1
 hover 251,330,0
 mov BYTE PTR [console_menu],0
 mov DWORD PTR [wm_resize_id],2
 mov DWORD PTR [wm_resize_edges],9
 hover 799,599,4
 mov DWORD PTR [wm_resize_id],0
 hover 799,599,0
 /* Taskbar and menu cover underlying window edges. */
 mov DWORD PTR [wm_windows+4],545
 hover 80,580,0
 mov DWORD PTR [wm_windows+4],454
 hover 80,455,3
 mov BYTE PTR [sh_menu],1
 hover 80,455,0
 mov BYTE PTR [sh_menu],0
 mov DWORD PTR [wm_windows+4],80
 /* Stationary pointer changes shape and dirty flag when state changes. */
 hover 251,330,1
 mov BYTE PTR [comp_cursor_dirty],0
 call wm_cursor_update
 cmp BYTE PTR [comp_cursor_dirty],0
 jne fail
 mov DWORD PTR [wm_maximized],4
 call wm_cursor_update
 cmp BYTE PTR [gfx_cursor_shape],0
 jne fail
 cmp BYTE PTR [comp_cursor_dirty],1
 jne fail
 mov DWORD PTR [wm_maximized],0
 /* Use the actual comp_publish instruction path, not a model. */
 inc DWORD PTR [case_no]
 lea edi,[COMP_DESK]
 mov ecx,800*600
 mov ax,0x1234
 cld
 rep stosw
 mov DWORD PTR [gfx_cursor_x],400
 mov DWORD PTR [gfx_cursor_y],300
 mov BYTE PTR [gfx_cursor_shape],0
 call comp_present
 cmp DWORD PTR [comp_written_bytes152],960000
 jne fail
 pixel 400,300,0
 pixel 401,301,CUR_COLOR
 pixel 407,318,0
 mov BYTE PTR [gfx_cursor_shape],1
 call comp_present_cursor
 pixel 400,300,CUR_COLOR
 pixel 407,318,0x1234
 pixel 397,295,0
 cmp DWORD PTR [comp_changed],38
 ja fail
 cmp DWORD PTR [comp_written_bytes152],38*1600
 jae fail
 mov BYTE PTR [gfx_cursor_shape],0
 call comp_present_cursor
 pixel 397,295,0x1234
 pixel 400,300,0
 pixel 407,318,0
 cmp DWORD PTR [comp_changed],38
 ja fail
 /* New width/height and old/new publication at a stationary hotspot. */
 inc DWORD PTR [case_no]
 mov BYTE PTR [gfx_cursor_shape],1
 call comp_present_cursor
 cmp DWORD PTR [gfx_cursor_draw_x],391
 jne fail
 cmp DWORD PTR [gfx_cursor_draw_y],291
 jne fail
 cmp DWORD PTR [gfx_cursor_draw_h],19
 jne fail
 pixel 391,300,0
 pixel 392,300,CUR_COLOR
 pixel 408,300,CUR_COLOR
 pixel 409,300,0
 pixel 390,300,0x1234
 pixel 410,300,0x1234
 mov BYTE PTR [gfx_cursor_shape],2
 call comp_present_cursor
 cmp DWORD PTR [gfx_cursor_draw_x],393
 jne fail
 cmp DWORD PTR [gfx_cursor_draw_y],290
 jne fail
 cmp DWORD PTR [gfx_cursor_draw_h],22
 jne fail
 pixel 400,290,0
 pixel 400,291,CUR_COLOR
 pixel 400,310,CUR_COLOR
 pixel 400,311,0
 pixel 400,289,0x1234
 pixel 400,312,0x1234
 pixel 391,300,0x1234
 pixel 409,300,0x1234
 mov BYTE PTR [gfx_cursor_shape],1
 call comp_present_cursor
 pixel 400,290,0x1234
 pixel 400,311,0x1234
 pixel 400,310,0x1234
 pixel 391,300,0
 pixel 409,300,0
 /* Both extended cursors at opposite screen edges. */
 inc DWORD PTR [case_no]
 mov DWORD PTR [gfx_cursor_x],0
 mov DWORD PTR [gfx_cursor_y],0
 call comp_present_cursor
 pixel 0,0,CUR_COLOR
 pixel 9,0,0
 pixel 10,0,0x1234
 mov DWORD PTR [gfx_cursor_x],799
 mov DWORD PTR [gfx_cursor_y],599
 call comp_present_cursor
 pixel 0,0,0x1234
 pixel 799,599,CUR_COLOR
 pixel 790,599,0
 pixel 789,599,0x1234
 mov BYTE PTR [gfx_cursor_shape],2
 call comp_present_cursor
 pixel 790,599,0x1234
 pixel 799,599,CUR_COLOR
 pixel 799,589,0
 mov DWORD PTR [gfx_cursor_x],0
 mov DWORD PTR [gfx_cursor_y],0
 call comp_present_cursor
 pixel 799,589,0x1234
 pixel 0,0,CUR_COLOR
 pixel 0,11,0
 pixel 0,12,0x1234
 /* Signed hotspot origins, all four screen corners. */
 inc DWORD PTR [case_no]
 mov BYTE PTR [gfx_cursor_shape],3
 mov DWORD PTR [gfx_cursor_x],0
 mov DWORD PTR [gfx_cursor_y],0
 call comp_present_cursor
 pixel 0,0,CUR_COLOR
 pixel 400,300,0x1234
 cmp DWORD PTR [gfx_cursor_draw_x],-7
 jne fail
 cmp DWORD PTR [gfx_cursor_draw_y],-9
 jne fail
 mov DWORD PTR [gfx_cursor_x],799
 call comp_present_cursor
 pixel 0,0,0x1234
 pixel 799,0,CUR_COLOR
 mov DWORD PTR [gfx_cursor_y],599
 call comp_present_cursor
 pixel 799,0,0x1234
 pixel 799,599,CUR_COLOR
 mov DWORD PTR [gfx_cursor_x],0
 call comp_present_cursor
 pixel 799,599,0x1234
 pixel 0,599,CUR_COLOR
 mov BYTE PTR [gfx_cursor_shape],0
 call comp_present_cursor
 pixel 0,599,0
 cmp WORD PTR [scratch_guard_before],0xa55a
 jne fail
 cmp WORD PTR [scratch_guard_after],0xa55a
 jne fail
 cmp WORD PTR [hw_guard_before],0xa55a
 jne fail
 cmp WORD PTR [hw_guard_after],0xa55a
 jne fail
 /* Hardware/shadow identical, and desktop is untouched. */
 lea esi,[COMP_SHADOW]
 lea edi,[hardware]
 mov ecx,800*600/2
 repe cmpsd
 jne fail
 lea edi,[COMP_DESK]
 mov ecx,800*600
 mov ax,0x1234
 repe scasw
 jne fail
 /* Actual move compositor: snapshot once, reuse immutable console pixels,
  * restore an overlapping stationary window and clip at the taskbar. */
 inc DWORD PTR [case_no]
 call comp_target
 lea edi,[COMP_WIN3]
 mov ecx,300*260
 mov ax,0xf800
 rep stosw
 mov WORD PTR [COMP_DESK+110*1600+110*2],0x07e0
 mov DWORD PTR [wm_windows+48],100
 mov DWORD PTR [wm_windows+52],100
 mov DWORD PTR [wm_windows+56],300
 mov DWORD PTR [wm_windows+60],260
 mov DWORD PTR [wm_windows+68],1
 mov DWORD PTR [wm_focus],3
 mov DWORD PTR [wm_drag],3
 mov DWORD PTR [comp_focus+8],3
 mov BYTE PTR [comp_valid+2],1
 call comp_move_snapshot
 cmp DWORD PTR [comp_move_snapshots],1
 jne fail
 mov eax,3
 call comp_window
 call comp_present
 pixel 110,110,0xf800
 mov DWORD PTR [wm_windows+48],200
 mov DWORD PTR [wm_windows+52],150
 call comp_move_paint
 pixel 110,110,0x07e0
 pixel 210,160,0xf800
 pixel 499,409,0xf800
 pixel 500,409,0x1234
 pixel 200,410,0x1234
 cmp DWORD PTR [comp_move_y0],100
 jne fail
 cmp DWORD PTR [comp_move_y1],410
 jne fail
 cmp DWORD PTR [comp_move_restored_pixels152],36000
 jne fail
 cmp DWORD PTR [comp_changed],310
 ja fail
 mov DWORD PTR [wm_windows+48],779
 mov DWORD PTR [wm_windows+52],545
 call comp_move_paint
 pixel 210,160,0x1234
 pixel 799,565,0xf800
 pixel 799,566,0x1234
 cmp DWORD PTR [comp_move_frames],2
 jne fail
 cmp DWORD PTR [comp_move_snapshots],1
 jne fail
 cmp DWORD PTR [comp_render_count],0
 jne fail
 cmp DWORD PTR [full_paints],0
 jne fail
 /* Invalidation switches to the full renderer. */
 mov BYTE PTR [comp_valid+2],0
 call comp_move_paint
 cmp DWORD PTR [full_paints],1
 jne fail
 /* Real input threshold: seven pixels ignored, eight accepted, release
  * applies final sub-threshold delta only once the capture has moved. */
 inc DWORD PTR [case_no]
 mov DWORD PTR [wm_windows+48],100
 mov DWORD PTR [wm_windows+52],100
 mov DWORD PTR [wm_dx],10
 mov DWORD PTR [wm_dy],10
 mov DWORD PTR [gfx_cursor_x],117
 mov DWORD PTR [gfx_cursor_y],110
 mov DWORD PTR [wm_button],1
 mov BYTE PTR [comp_dirty],0
 call wm_move_pointer152
 cmp DWORD PTR [wm_windows+48],100
 jne fail
 cmp BYTE PTR [comp_dirty],0
 jne fail
 mov DWORD PTR [gfx_cursor_x],118
 call wm_move_pointer152
 cmp DWORD PTR [wm_windows+48],108
 jne fail
 cmp BYTE PTR [comp_dirty],2
 jne fail
 mov DWORD PTR [gfx_cursor_x],121
 mov DWORD PTR [wm_button],0
 call wm_move_pointer152
 cmp DWORD PTR [wm_windows+48],111
 jne fail
 /* Client rectangle copies only its width, with full window source
  * stride and clipping at the right/bottom work-area boundaries. */
 inc DWORD PTR [case_no]
 mov DWORD PTR [wm_drag],0
 mov DWORD PTR [wm_windows+48],100
 mov DWORD PTR [wm_windows+52],100
 mov BYTE PTR [comp_valid+2],1
 mov BYTE PTR [console_dirty_rows152],1
 mov BYTE PTR [console_dirty_rows152+1],0
 mov WORD PTR [COMP_WIN3+45*600+7*2],0x123a
 mov WORD PTR [COMP_WIN3+55*600+7*2],0x123b
 mov WORD PTR [COMP_WIN3+43*600+282*2],0x123c
 mov WORD PTR [COMP_DESK+155*1600+107*2],0x4567
 call console_paint152
 cmp DWORD PTR [console_fast_frames152],1
 jne fail
 cmp DWORD PTR [full_paints],1
 jne fail
 pixel 107,145,0x123a
 pixel 107,155,0x4567
 pixel 382,143,0x123c
 mov DWORD PTR [wm_windows+48],779
 mov DWORD PTR [wm_windows+52],545
 mov eax,3
 call wm_get
 mov WORD PTR [COMP_WIN3+2*600+7*2],0x4568
 mov WORD PTR [COMP_WIN3+3*600+7*2],0x4569
 mov eax,7
 mov ebx,2
 mov ecx,20
 mov esi,2
 call console_copy_rect152
 cmp WORD PTR [COMP_DESK+547*1600+786*2],0x4568
 jne fail
 cmp WORD PTR [COMP_DESK+548*1600+786*2],0x4569
 jne fail
 /* Offscreen alternate packed geometry: verify span stride and right/
  * bottom clipping without pretending the boot hardware has switched. */
 mov DWORD PTR [case_no],91
 mov DWORD PTR [comp_width259],832
 mov DWORD PTR [comp_height259],624
 mov DWORD PTR [comp_pitch259],1664
 mov DWORD PTR [comp_dwords259],416
 mov DWORD PTR [comp_work_h352],590
 mov DWORD PTR [comp_max_x352],811
 mov DWORD PTR [comp_max_y352],569
 call comp_target
 mov WORD PTR [COMP_MOVE_BG+589*1664+830*2],0x1234
 mov WORD PTR [COMP_MOVE_BG+589*1664+831*2],0x5678
 mov WORD PTR [COMP_DESK+589*1664+829*2],0xabcd
 mov WORD PTR [COMP_DESK+590*1664],0xbeef
 mov eax,830
 mov ecx,832
 mov ebx,589
 call comp_move_span152
 cmp WORD PTR [COMP_DESK+589*1664+829*2],0xabcd
 jne fail
 cmp WORD PTR [COMP_DESK+589*1664+830*2],0x1234
 jne fail
 cmp WORD PTR [COMP_DESK+589*1664+831*2],0x5678
 jne fail
 cmp WORD PTR [COMP_DESK+590*1664],0xbeef
 jne fail
 mov WORD PTR [COMP_WIN1],0x4567
 mov WORD PTR [COMP_WIN1+2],0x9876
 mov eax,831
 mov ebx,589
 mov ecx,2
 mov esi,2
 lea ebp,[COMP_WIN1]
 call comp_window_blit
 cmp WORD PTR [COMP_DESK+589*1664+831*2],0x4567
 jne fail
 cmp WORD PTR [COMP_DESK+590*1664],0xbeef
 jne fail
 mov eax,2
 mov ebx,811
 mov ecx,569
 call wm_move
 jc fail
 inc ebx
 call wm_move
 jnc fail
 dec ebx
 inc ecx
 call wm_move
 jnc fail
 /* Paint the relocated taskbar background at the runtime work height. */
 mov DWORD PTR [case_no],92
 mov WORD PTR [COMP_DESK+588*1664],0xbeef
 call sh_paint155
 cmp WORD PTR [COMP_DESK+588*1664],0xbeef
 jne fail
 cmp WORD PTR [COMP_DESK+590*1664+831*2],0xffff
 jne fail
 cmp WORD PTR [COMP_DESK+623*1664+831*2],0xc618
 jne fail
 cmp WORD PTR [COMP_BAR+33*1664+831*2],0xc618
 jne fail
 cmp DWORD PTR [gfx_width],832
 jne fail
 cmp DWORD PTR [gfx_pitch],1664
 jne fail
 xor ebx,ebx
 jmp exit

fail:
 mov ebx,[case_no]

exit:
 mov eax,1
 int 0x80
/* Full redraw is a fallback; test instruments it rather than calling
 * the unrelated shell and controls. The actual cached blit is above. */
wm_paint: inc DWORD PTR [full_paints]
 ret
video292_record: ret /* omit performance telemetry in raster harness */
wm_draw_one: ret
console_draw_cached: ret
/* Taskbar controls retain the Stage 30 layout. Test only its background. */
sh_start_button157: ret
sh_tasks_paint239: ret
sh_clock_paint239: ret
sh_menu_paint157: ret
.data
.balign 4
full_paints: .long 0
comp_focus: .zero WM_MAX155*4
comp_extra_owner155: .long 0
comp_extra_slots157: .zero 16
comp_extra_large157: .long 0
app_menu_owner: .long 0
comp_valid: .zero WM_MAX155
.balign 4
comp_saved_target: .zero 16
comp_render_count: .long 0
comp_clicks: .long 0
comp_checked: .byte 0
dlg_clicks: .long 0
dlg_checked: .byte 0
timer_ticks: .long 0
video292_start: .long 0
comp_width259: .long 800
comp_height259: .long 600
comp_pitch259: .long 1600
comp_dwords259: .long 400
comp_work_h352: .long 566
comp_max_x352: .long 779
comp_max_y352: .long 545
gfx_width: .long 800
gfx_height: .long 600
wm_windows: .long 80,80,300,400,0,1, 250,180,420,300,0,1, 0,0,0,0,0,0
 .zero 9*WM_SIZE
wm_zorder: .byte 1,2,3,4,5,6,7,8,9,10,11,12
.balign 4
wm_system_menu: .long 0
desktop_icon_capture: .byte 0
console_scroll_capture: .byte 0
console_select_capture: .byte 0
console_menu: .byte 0
.balign 4
wm_focus: .long 2
wm_maximized: .long 0
wm_resize_id: .long 0
wm_resize_edges: .long 0
wm_drag: .long 0
sh_hidden: .long 0
sh_menu: .byte 0
gfx_active: .byte 1
comp_ready: .byte 1
wm_switch_active154: .byte 0
comp_cursor_dirty: .byte 0
.balign 4
case_no: .long 0
gfx_cursor_x: .long 0
gfx_cursor_y: .long 0
gfx_cursor_draw_x: .long 0
gfx_cursor_draw_y: .long 0
gfx_cursor_visible: .byte 0
comp_first: .byte 0
comp_only_cursor: .byte 0
.balign 4
comp_changed: .long 0
comp_written_bytes152: .long 0
wm_dx: .long 0
wm_dy: .long 0
wm_button: .long 0
comp_dirty: .byte 0
console_client_pending152: .byte 0
console_rows: .long 2
console_cols: .long 10
console_dirty_rows152: .zero 64
comp_hw_base: .long hardware
comp_hw_pitch: .long 1600
gfx_base: .long 0
gfx_pitch: .long 0
scratch_guard_before: .word 0xa55a
COMP_CURSOR_ROW: .zero 1600
scratch_guard_after: .word 0xa55a
hw_guard_before: .word 0xa55a
hardware: .zero 960000
hw_guard_after: .word 0xa55a
.bss
.balign 4
COMP_DESK: .zero 1048576
COMP_SHADOW: .zero 960000

COMP_MOVE_BG: .zero 1048576
COMP_WIN1: .zero 1048576
COMP_BIG_WIN2: .zero 1048576
COMP_WIN3: .zero 1048576

COMP_EXTRA155: .zero 1048576
COMP_BAR: .zero 131072
