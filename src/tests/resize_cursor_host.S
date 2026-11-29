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
 mov BYTE PTR [gfx_cursor_shape],0
 call comp_present_cursor
 pixel 397,295,0x1234
 pixel 400,300,0
 pixel 407,318,0
 cmp DWORD PTR [comp_changed],38
 ja fail
 /* Exact enlarged dimensions and hot spots; old tall rows must clear. */
 inc DWORD PTR [case_no]
 mov BYTE PTR [gfx_cursor_shape],1
 call comp_present_cursor
 cmp DWORD PTR [gfx_cursor_draw_x],392
 jne fail
 cmp DWORD PTR [gfx_cursor_draw_y],291
 jne fail
 cmp DWORD PTR [gfx_cursor_draw_h],19
 jne fail
 pixel 391,300,0x1234
 pixel 392,300,0
 pixel 393,300,CUR_COLOR
 pixel 408,300,CUR_COLOR
 pixel 409,300,0
 pixel 410,300,0x1234
 mov BYTE PTR [gfx_cursor_shape],2
 call comp_present_cursor
 cmp DWORD PTR [gfx_cursor_draw_x],393
 jne fail
 cmp DWORD PTR [gfx_cursor_draw_y],290
 jne fail
 cmp DWORD PTR [gfx_cursor_draw_h],21
 jne fail
 pixel 392,300,0x1234
 pixel 409,300,0x1234
 pixel 400,289,0x1234
 pixel 400,290,0
 pixel 400,291,CUR_COLOR
 pixel 400,309,CUR_COLOR
 pixel 400,310,0
 pixel 400,311,0x1234
 mov BYTE PTR [gfx_cursor_shape],1
 call comp_present_cursor
 pixel 400,290,0x1234
 pixel 400,310,0x1234
 pixel 400,300,CUR_COLOR
 /* Both extended shapes clip safely at each screen corner. */
 inc DWORD PTR [case_no]
 mov DWORD PTR [gfx_cursor_x],0
 mov DWORD PTR [gfx_cursor_y],0
 call comp_present_cursor
 pixel 0,0,CUR_COLOR
 pixel 9,0,0
 mov DWORD PTR [gfx_cursor_x],799
 call comp_present_cursor
 pixel 0,0,0x1234
 pixel 799,0,CUR_COLOR
 pixel 791,0,0
 mov DWORD PTR [gfx_cursor_y],599
 call comp_present_cursor
 pixel 799,0,0x1234
 pixel 799,599,CUR_COLOR
 mov DWORD PTR [gfx_cursor_x],0
 call comp_present_cursor
 pixel 799,599,0x1234
 pixel 0,599,CUR_COLOR
 mov BYTE PTR [gfx_cursor_shape],2
 call comp_present_cursor
 pixel 9,599,0x1234
 pixel 0,599,CUR_COLOR
 pixel 0,589,0
 mov DWORD PTR [gfx_cursor_x],799
 call comp_present_cursor
 pixel 0,589,0x1234
 pixel 799,599,CUR_COLOR
 mov DWORD PTR [gfx_cursor_y],0
 call comp_present_cursor
 pixel 799,599,0x1234
 pixel 799,0,CUR_COLOR
 pixel 799,10,0
 mov DWORD PTR [gfx_cursor_x],0
 call comp_present_cursor
 pixel 799,10,0x1234
 pixel 0,10,0
 pixel 0,0,CUR_COLOR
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
 xor ebx,ebx
 jmp exit
fail:
 mov ebx,[case_no]
exit:
 mov eax,1
 int 0x80
.data
.balign 4
wm_windows: .long 80,80,300,400,0,1, 250,180,420,300,0,1
wm_focus: .long 2
wm_maximized: .long 0
wm_resize_id: .long 0
wm_resize_edges: .long 0
wm_drag: .long 0
sh_hidden: .long 0
sh_menu: .byte 0
gfx_active: .byte 1
comp_ready: .byte 1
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
COMP_DESK: .zero 960000
COMP_SHADOW: .zero 960000
