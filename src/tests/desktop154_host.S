/* Real switch/capture/paint instructions in a guarded host surface.
 * Menu close and publish are instrumented; window live/hidden state and
 * z-order, hit-test, dialog queue, fillrect, line and bevel are real. */
.global _start
.macro key scan, flags
 mov DWORD PTR [event+4],\scan
 mov DWORD PTR [event+12],\flags
 mov edi,OFFSET FLAT:event
 call wm_switch_key154
 jnc fail
.endm
.macro mouse x,y,buttons
 mov DWORD PTR [gfx_cursor_x],\x
 mov DWORD PTR [gfx_cursor_y],\y
 mov DWORD PTR [event+12],\buttons
 mov edi,OFFSET FLAT:event
 call dlg_button_event154
 jnc fail
.endm
_start:
 /* All three windows are live; #2 is minimized, #3 focused. */
 mov DWORD PTR [case_no],1
 key 15,4
 cmp BYTE PTR [wm_switch_active154],1
 jne fail
 cmp DWORD PTR [wm_switch_count154],3
 jne fail
 cmp BYTE PTR [wm_switch_ids154],3
 jne fail
 cmp BYTE PTR [wm_switch_ids154+1],2
 jne fail
 cmp BYTE PTR [wm_switch_ids154+2],1
 jne fail
 cmp DWORD PTR [wm_switch_selected154],1
 jne fail
 cmp DWORD PTR [wm_focus],3
 jne fail
 cmp DWORD PTR [sh_hidden],4
 jne fail
 cmp BYTE PTR [sh_menu],0
 jne fail
 cmp DWORD PTR [wm_system_menu],0
 jne fail
 cmp BYTE PTR [console_menu],0
 jne fail
 cmp DWORD PTR [app_menu_owner],0
 jne fail
 /* A repeated make with no Tab-up does not advance. */
 key 15,4
 cmp DWORD PTR [wm_switch_selected154],1
 jne fail
 key 15,5
 cmp BYTE PTR [wm_switch_active154],1
 jne fail
 cmp DWORD PTR [wm_focus],3
 jne fail
 /* Stage 155 renderer and 32px clipping are covered by test_desktop155. */
 /* Tab release leaves overlay open; Alt release closes before focus. */
 mov DWORD PTR [case_no],3
 key 0x38,1
 cmp BYTE PTR [wm_switch_active154],0
 jne fail
 cmp DWORD PTR [publish_count],1
 jne fail
 cmp DWORD PTR [publish_active],0
 jne fail
 cmp DWORD PTR [publish_focus],3
 jne fail
 cmp DWORD PTR [wm_focus],2
 jne fail
 cmp DWORD PTR [sh_hidden],0
 jne fail
 cmp BYTE PTR [wm_zorder+WM_MAX155-1],2
 jne fail
 /* New MRU list is 2,3,1. Forward, forward, backwards, cancel. */
 mov DWORD PTR [case_no],4
 key 15,4
 cmp DWORD PTR [wm_switch_selected154],1
 jne fail
 key 15,5
 key 15,4
 cmp DWORD PTR [wm_switch_selected154],2
 jne fail
 key 15,5
 key 15,12
 cmp DWORD PTR [wm_switch_selected154],1
 jne fail
 key 15,5
 key 1,0
 cmp BYTE PTR [wm_switch_active154],0
 jne fail
 cmp DWORD PTR [wm_focus],2
 jne fail
 /* Right Alt / plain Tab don't switch. */
 mov DWORD PTR [case_no],5
 mov DWORD PTR [event+4],0x38
 mov DWORD PTR [event+12],3
 mov edi,OFFSET FLAT:event
 call wm_switch_key154
 jc fail
 mov DWORD PTR [event+4],15
 mov DWORD PTR [event+12],0
 call wm_switch_key154
 jc fail
 cmp BYTE PTR [wm_switch_active154],0
 jne fail
 /* All minimized: forward selects MRU, backwards selects last. */
 mov DWORD PTR [wm_focus],0
 mov DWORD PTR [sh_hidden],14
 key 15,12
 cmp DWORD PTR [wm_switch_selected154],2
 jne fail
 key 15,5
 key 0x38,1
 cmp DWORD PTR [wm_focus],1
 jne fail
 cmp DWORD PTR [sh_hidden],12
 jne fail
 mov DWORD PTR [sh_hidden],0
 mov eax,2
 call wm_raise
 /* Dead slots are omitted; a single live window stays selected. */
 mov DWORD PTR [wm_windows+20],0
 mov DWORD PTR [wm_windows+2*WM_SIZE+20],0
 key 15,4
 cmp DWORD PTR [wm_switch_count154],1
 jne fail
 cmp BYTE PTR [wm_switch_ids154],2
 jne fail
 cmp DWORD PTR [wm_switch_selected154],0
 jne fail
 mov DWORD PTR [event+12],1
 mov edi,OFFSET FLAT:event
 call wm_switch_mouse154
 jnc fail
 cmp DWORD PTR [wm_button],1
 jne fail
 mov DWORD PTR [event+12],0
 call wm_switch_mouse154
 jnc fail
 cmp DWORD PTR [wm_button],0
 jne fail
 key 15,5
 key 0x38,1
 cmp DWORD PTR [wm_focus],2
 jne fail
 mov DWORD PTR [wm_windows+WM_SIZE+20],0
 key 15,4
 cmp BYTE PTR [wm_switch_active154],0
 jne fail
 cmp DWORD PTR [wm_switch_count154],0
 jne fail
 key 15,5
 mov DWORD PTR [wm_windows+20],1
 mov DWORD PTR [wm_windows+WM_SIZE+20],1
 mov DWORD PTR [wm_windows+2*WM_SIZE+20],1
 /* Button capture: hold inside, cancel leaving, no activation after return. */
 mov DWORD PTR [case_no],6
 mov BYTE PTR [dlg_button_state154],1
 mouse 267,271,1
 cmp BYTE PTR [dlg_button_state154],1
 jne fail
 cmp DWORD PTR [dlg_clicks],0
 jne fail
 mouse 360,271,1
 cmp BYTE PTR [dlg_button_state154],2
 jne fail
 cmp BYTE PTR [comp_valid+1],0
 jne fail
 cmp BYTE PTR [comp_dirty],1
 jne fail
 mouse 267,271,1
 cmp BYTE PTR [dlg_button_state154],2
 jne fail
 mouse 267,271,0
 cmp BYTE PTR [dlg_button_state154],0
 jne fail
 cmp DWORD PTR [dlg_clicks],0
 jne fail
 /* Successful click dispatches exactly once on release. */
 mov DWORD PTR [case_no],7
 mov BYTE PTR [dlg_button_state154],1
 mouse 267,271,1
 cmp DWORD PTR [dlg_clicks],0
 jne fail
 mouse 267,271,0
 cmp DWORD PTR [dlg_clicks],1
 jne fail
 cmp BYTE PTR [dlg_button_state154],0
 jne fail
 cmp DWORD PTR [wm_button],0
 jne fail
 mov edi,OFFSET FLAT:event
 call dlg_button_event154
 jc fail
 cmp DWORD PTR [dlg_clicks],1
 jne fail
 /* Releasing outside without an intervening move still cancels. */
 mov BYTE PTR [dlg_button_state154],1
 mouse 360,271,0
 cmp DWORD PTR [dlg_clicks],1
 jne fail
 cmp BYTE PTR [dlg_button_state154],0
 jne fail
 /* Pressed/normal are genuinely different raster bevels. */
 mov DWORD PTR [case_no],8
 mov DWORD PTR [gfx_width],90
 mov DWORD PTR [gfx_height],24
 mov edi,OFFSET FLAT:dlg_template+28
 xor eax,eax
 xor ebx,ebx
 call dlg_draw_control
 cmp WORD PTR [pixels],WIN95_LIGHT
 jne fail
 cmp WORD PTR [pixels+1600+2],WIN95_HIGHLIGHT
 jne fail
 mov BYTE PTR [dlg_button_state154],1
 call dlg_draw_control
 cmp WORD PTR [pixels],WIN95_SHADOW
 jne fail
 cmp WORD PTR [pixels+1600+2],0
 jne fail
 /* Checked marker is two pixels thick without changing the square. */
 mov DWORD PTR [case_no],9
 mov DWORD PTR [gfx_width],190
 mov edi,OFFSET FLAT:dlg_template+56
 mov BYTE PTR [dlg_checked],1
 call dlg_draw_control
 cmp WORD PTR [pixels+11*1600+7*2],0
 jne fail
 cmp WORD PTR [pixels+12*1600+7*2],0
 jne fail
 cmp WORD PTR [pixels+10*1600+7*2],WIN95_HIGHLIGHT
 jne fail
 /* Max/restore glyph has a 2px side and a 3px top. */
 mov DWORD PTR [case_no],10
 mov eax,40
 mov ebx,0
 mov ecx,10
 mov esi,10
 mov edx,WIN95_FACE
 call gfx_fillrect
 xor edx,edx
 call wm_caption_outline154
 cmp WORD PTR [pixels+4*1600+40*2],0
 jne fail
 cmp WORD PTR [pixels+4*1600+41*2],0
 jne fail
 cmp WORD PTR [pixels+4*1600+42*2],WIN95_FACE
 jne fail
 cmp WORD PTR [pixels+2*1600+45*2],0
 jne fail
 cmp WORD PTR [pixels+3*1600+45*2],WIN95_FACE
 jne fail
 /* Menu ink extends by one pixel, keeps identical clipping bounds. */
 mov DWORD PTR [case_no],11
 mov DWORD PTR [text_calls],0
 mov DWORD PTR [bad_clip],0
 mov eax,100
 mov ebx,10
 mov ecx,132
 xor edx,edx
 mov esi,OFFSET FLAT:longtitle
 call wm_menu_ink154
 cmp DWORD PTR [text_calls],2
 jne fail
 cmp DWORD PTR [last_text_x],101
 jne fail
 cmp DWORD PTR [last_text_right],132
 jne fail
 cmp WORD PTR [guard],0xa55a
 jne fail
 xor ebx,ebx
 jmp quit
fail: mov ebx,[case_no]
quit: mov eax,1
 int 0x80
/* New renderer/pointer geometry are exercised by the Stage 155 host test. */
wm_switch_draw155: ret
wm_switch_pointer155: ret
/* Host boundary stubs */
wm_paint:
 inc DWORD PTR [publish_count]
 push eax
 movzx eax,BYTE PTR [wm_switch_active154]
 mov [publish_active],eax
 mov eax,[wm_focus]
 mov [publish_focus],eax
 pop eax
 ret
wm_menu_close: mov DWORD PTR [app_menu_owner],0
 ret
wm_click_reset: ret
ui_menu_width153: mov eax,12
 ret

ui_menu_normal:
 inc DWORD PTR [text_calls]
 mov [last_text_x],eax
 mov [last_text_right],ecx
 push ecx
 sub ecx,eax
 cmp ecx,32
 jbe 1f
 inc DWORD PTR [bad_clip]
1: pop ecx
 ret
gfx_textout: ret
.data
.balign 4
case_no: .long 0
wm_switch_active154: .byte 0
wm_switch_tab154: .byte 0
wm_switch_ids154: .zero WM_MAX155
.balign 4
wm_switch_count154: .long 0
wm_switch_selected154: .long 0
wm_switch_x154: .long 0
wm_windows: .long 20,20,220,200,longtitle,1, 250,180,420,300,longtitle,1, 100,60,300,260,longtitle,1
 .zero 9*WM_SIZE
wm_zorder: .byte 1,2,3,4,5,6,7,8,9,10,11,12
.balign 4
wm_focus: .long 3
sh_hidden: .long 4
wm_button: .long 0
console_right: .long 0
wm_drag: .long 0
wm_resize_id: .long 0
sh_menu: .byte 1
console_menu: .byte 1
comp_dirty: .byte 0
comp_ready: .byte 1
gfx_active: .byte 1
native_view: .byte 1
exp_active: .byte 1
.balign 4
app_menu_owner: .long 3
wm_system_menu: .long 3
publish_count: .long 0
publish_active: .long -1
publish_focus: .long 0
gfx_cursor_x: .long 0
gfx_cursor_y: .long 0
event: .long 1,0,0,0
comp_valid: .byte 1,1,1
 .zero 9
dlg_button_state154: .byte 0
dlg_checked: .byte 0
.balign 4
dlg_head: .long 0
dlg_tail: .long 0
dlg_clicks: .long 0
dlg_queue: .zero 64
dlg_template: .long 1,1,16,65,180,16,longtitle,2,2,16,90,90,24,longtitle,3,3,16,120,190,24,longtitle
dlg_unchecked: .asciz "O"
dlg_checked_text: .asciz "X"
wm_icon_c: .asciz "C"
longtitle: .asciz "A very long application window caption"
.balign 4
text_calls: .long 0
bad_clip: .long 0
last_text_x: .long 0
last_text_right: .long 0
gfx_base: .long pixels
gfx_width: .long 800
gfx_height: .long 600
gfx_pitch: .long 1600
pixels: .fill 800*600,2,0x1234
guard: .word 0xa55a
