/* GNU as Linux x86 harness for the actual frame30 geometry instructions.
 * Window manager/shell/drawing integration remains a guest selftest. */
.global _start
.text
.macro check loc, value
 cmp DWORD PTR [\loc],\value
 jne fail
.endm
.macro point x,y
 mov DWORD PTR [gfx_cursor_x],\x
 mov DWORD PTR [gfx_cursor_y],\y
 mov eax,2
 lea edi,[rect]
 call wm_frame_press
 jnc fail
.endm
.macro reset
 mov DWORD PTR [rect],250
 mov DWORD PTR [rect+4],180
 mov DWORD PTR [rect+8],420
 mov DWORD PTR [rect+12],300
 mov DWORD PTR [wm_resize_edges],0
 mov DWORD PTR [wm_resize_id],0
.endm
_start:
 lea esi,[cases]
 mov DWORD PTR [case_no],1

loop_cases:
 reset
 mov eax,[esi]
 mov [gfx_cursor_x],eax
 mov eax,[esi+4]
 mov [gfx_cursor_y],eax
 mov eax,2
 lea edi,[rect]
 call wm_frame_press
 jnc fail
 mov eax,[esi+8]
 cmp [wm_resize_edges],eax
 jne fail
 check wm_resize_id,2
 add DWORD PTR [gfx_cursor_x],12
 add DWORD PTR [gfx_cursor_y],10
 call wm_resize_update
 mov eax,[esi+12]
 cmp [rect],eax
 jne fail
 mov eax,[esi+16]
 cmp [rect+4],eax
 jne fail
 mov eax,[esi+20]
 cmp [rect+8],eax
 jne fail
 mov eax,[esi+24]
 cmp [rect+12],eax
 jne fail
 add esi,28
 inc DWORD PTR [case_no]
 cmp esi,OFFSET FLAT:cases_end
 jb loop_cases
 reset
 /* Clamp a bottom-right drag at min size without moving top-left. */
 point 668,478
 mov DWORD PTR [gfx_cursor_x],251
 mov DWORD PTR [gfx_cursor_y],181
 call wm_resize_update
 check rect,250
 check rect+4,180
 check rect+8,380
 check rect+12,280
 /* Reversing from clamped size must use original pointer delta. */
 mov DWORD PTR [gfx_cursor_x],700
 mov DWORD PTR [gfx_cursor_y],500
 call wm_resize_update
 check rect+8,452
 check rect+12,322
 inc DWORD PTR [case_no]
 reset
 point 251,181
 mov DWORD PTR [gfx_cursor_x],0
 mov DWORD PTR [gfx_cursor_y],0
 call wm_resize_update
 check rect,0
 check rect+4,0
 check rect+8,670
 check rect+12,480
 inc DWORD PTR [case_no]
 reset
 point 668,478
 mov DWORD PTR [gfx_cursor_x],799
 mov DWORD PTR [gfx_cursor_y],599
 call wm_resize_update
 check rect+8,550
 check rect+12,386
 inc DWORD PTR [case_no]
 reset
 /* Caption buttons use exact local hit boxes; max and restore. */
 /* New 16px buttons: the expanded bottom row and both 2px gaps. */
 lea edi,[rect]
 mov ebx,19
 mov ecx,364
 call wm_caption_hit
 cmp edx,1
 jne fail
 mov ecx,379
 call wm_caption_hit
 cmp edx,1
 jne fail
 mov ecx,380
 call wm_caption_hit
 test edx,edx
 jnz fail
 mov ecx,382
 call wm_caption_hit
 cmp edx,2
 jne fail
 mov ecx,398
 call wm_caption_hit
 test edx,edx
 jnz fail
 mov ecx,415
 call wm_caption_hit
 cmp edx,3
 jne fail
 mov ebx,20
 call wm_caption_hit
 test edx,edx
 jnz fail
 point 642,190
 check wm_maximized,4
 check rect,0
 check rect+4,0
 check rect+8,800
 check rect+12,566
 check wm_resize_edges,0
 point 756,10
 check minimized,1
 check wm_maximized,4
 point 772,10
 check wm_maximized,0
 check rect,250
 check rect+4,180
 check rect+8,420
 check rect+12,300
 point 658,190
 check destroyed,1
 /* Maximized window has no resize capture. */
 inc DWORD PTR [case_no]
 reset
 point 642,190
 mov DWORD PTR [gfx_cursor_x],1
 mov DWORD PTR [gfx_cursor_y],1
 mov eax,2
 lea edi,[rect]
 call wm_frame_press
 jc fail
 check wm_resize_edges,0
 /* Offscreen left/top drag still retains 21px grip and dimensions. */
 inc DWORD PTR [case_no]
 reset
 mov DWORD PTR [wm_maximized],0
 mov DWORD PTR [rect],779
 mov DWORD PTR [rect+4],545
 point 780,546
 mov DWORD PTR [gfx_cursor_x],799
 mov DWORD PTR [gfx_cursor_y],599
 call wm_resize_update
 check rect,779
 check rect+4,545
 check rect+8,420
 check rect+12,300
 mov DWORD PTR [case_no],90
 mov DWORD PTR [comp_width259],832
 mov DWORD PTR [comp_work_h352],590
 mov DWORD PTR [comp_max_x352],811
 mov DWORD PTR [comp_max_y352],569
 mov DWORD PTR [rect],250
 mov DWORD PTR [rect+4],180
 mov DWORD PTR [rect+8],420
 mov DWORD PTR [rect+12],300
 mov eax,2
 call wm_toggle_max
 check rect,0
 check rect+4,0
 check rect+8,832
 check rect+12,590
 mov eax,2
 call wm_toggle_max
 check rect,250
 check rect+4,180
 check rect+8,420
 check rect+12,300
 xor ebx,ebx
 jmp exit

fail:
 mov ebx,[case_no]

exit:
 mov eax,1
 int 0x80

wm_get:
 cmp eax,2
 jne bad_get
 lea edi,[rect]
 clc
 ret

bad_get:
 stc
 ret

sh_visible:
 jmp wm_get

sh_minimize:
 inc DWORD PTR [minimized]
 ret

ed_close158:
wm_destroy:
 inc DWORD PTR [destroyed]
 ret

ed_is158:
 stc
 ret
.data
.align 4
comp_width259: .long 800
comp_work_h352: .long 566
comp_max_x352: .long 779
comp_max_y352: .long 545
rect: .long 250,180,420,300
case_no: .long 0
minimized: .long 0
destroyed: .long 0
gfx_cursor_x: .long 0
gfx_cursor_y: .long 0
wm_maximized: .long 0
wm_restore_rects: .zero 32
wm_resize_edges: .long 0
wm_resize_id: .long 0
wm_resize_mx: .long 0
wm_resize_my: .long 0
wm_resize_orig: .zero 16
wm_drag: .long 0
comp_valid: .byte 1,1
comp_dirty: .byte 0
.align 4
cases:
.long 251,330,1,262,180,408,300
.long 668,330,2,250,180,432,300
.long 460,181,4,250,190,420,290
.long 460,478,8,250,180,420,310
.long 251,181,5,262,190,408,290
.long 668,181,6,250,190,432,290
.long 251,478,9,262,180,408,310
.long 668,478,10,250,180,432,310
cases_end:
