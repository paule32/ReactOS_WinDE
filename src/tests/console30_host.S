/* Exercise the actual Stage 30 NASM console input/render dispatch translated
 * to GNU Intel syntax, with real freestanding C callbacks. No privileged I/O. */
.global _start
.equ WM_X,0
.equ WM_Y,4
.equ WM_W,8
.equ WM_H,12
.equ WM_TITLE,16
.equ WM_LIVE,20
.equ WM_SIZE,24
.equ SH_BAR,566
.equ WIN95_LIGHT,0xdefb
.equ WIN95_FACE,0xc618
.equ COMP_CON_STATE,con_test_state
.equ COMP_CON_VIEW,con_test_view
.equ COMP_CON_CELLS,con_test_cells
.equ COMP_CLIPBOARD,con_test_clip
.equ NATIVE_BASE,con_test_api
.equ NATIVE_STACK,con_test_stack_end
.macro NC_ENTER
 pushad
 mov ebp,esp
 mov esp,OFFSET FLAT:NATIVE_STACK
 cld
.endm
.macro NC_EXIT
 mov esp,ebp
 mov [esp+28],eax
 popad
.endm
.text
_start:
 mov DWORD PTR [case_no],1
 push OFFSET FLAT:con_test_state
 call con_init
 add esp,4
 mov esi,OFFSET FLAT:cmd
.type:
 movzx eax,BYTE PTR [esi]
 inc esi
 test eax,eax
 jz .typed
 push 0
 push 0
 push eax
 push OFFSET FLAT:con_test_state
 call con_key
 add esp,16
 jmp .type
.typed:
 call console_reset_blink
 call console_draw
 cmp DWORD PTR [caret_count],1
 jne fail
 cmp DWORD PTR [caret_y],102 /* row 5: y=52+5*10 */
 jne fail
 mov DWORD PTR [case_no],2
 mov edi,OFFSET FLAT:window3
 mov DWORD PTR [gfx_cursor_x],103
 mov DWORD PTR [gfx_cursor_y],195 /* row 4, local y=85 */
 call console_mouse_press
 cmp BYTE PTR [console_select_capture],1
 jne fail
 mov DWORD PTR [gfx_cursor_x],115
 call console_mouse_motion
 jnc fail
 mov BYTE PTR [console_select_capture],0
 call console_draw
 cmp DWORD PTR [selection_width],12
 jne fail
 mov DWORD PTR [case_no],3
 mov edi,OFFSET FLAT:event
 mov DWORD PTR [event+12],2
 call console_right_event
 jnc fail
 cmp BYTE PTR [console_menu],1
 jne fail
 call console_context_draw
 mov eax,[console_menu_x]
 add eax,8
 mov ebx,[console_menu_y]
 add ebx,8
 call console_context_click
 jnc fail
 cmp BYTE PTR [console_menu],0
 jne fail
 cmp DWORD PTR [con_test_clip],2
 jne fail
 cmp WORD PTR [con_test_clip+4],0x6968
 jne fail
 mov DWORD PTR [case_no],4
 mov DWORD PTR [event],1
 mov DWORD PTR [event+8],22
 mov DWORD PTR [event+12],0
 call console_key
 jnc fail
 call console_draw
 cmp WORD PTR [con_test_view+5*128+4],0x6968
 jne fail
 mov DWORD PTR [event+8],0
 mov DWORD PTR [event+4],0x48
 mov DWORD PTR [event+12],2
 call console_key
 jnc fail
 call console_draw
 cmp DWORD PTR [con_test_view+5*128+4],0x6f686365 /* echo */
 jne fail
 mov DWORD PTR [event+4],0x50
 call console_key
 call console_draw
 cmp WORD PTR [con_test_view+5*128+4],0x6968
 jne fail
 mov DWORD PTR [case_no],5
 mov DWORD PTR [timer_ticks],50
 call console_tick
 cmp BYTE PTR [console_blink_on],0
 jne fail
 mov DWORD PTR [caret_count],0
 call console_draw
 cmp DWORD PTR [caret_count],0
 jne fail
 mov DWORD PTR [timer_ticks],100
 call console_tick
 cmp BYTE PTR [console_blink_on],1
 jne fail
 call console_draw
 cmp DWORD PTR [caret_count],1
 jne fail
 mov DWORD PTR [case_no],6
 mov DWORD PTR [wm_drag],3
 mov BYTE PTR [comp_dirty],0
 mov DWORD PTR [timer_ticks],150
 call console_tick
 cmp BYTE PTR [console_drag_pending],1
 jne fail
 cmp BYTE PTR [comp_dirty],0
 jne fail
 mov DWORD PTR [wm_drag],0
 call console_drag_finish
 cmp BYTE PTR [console_drag_pending],0
 jne fail
 cmp BYTE PTR [comp_dirty],1
 jne fail
 mov DWORD PTR [case_no],7
 /* A cached draw with unchanged text/attributes must mark no text rows. */
 call console_draw
 call console_draw_cached
 mov ecx,[console_rows]
 lea esi,[console_dirty_rows152]
.check_clean:
 cmp BYTE PTR [esi],0
 jne fail
 inc esi
 loop .check_clean
 /* A blinking caret changes only its own row and schedules client paint. */
 mov BYTE PTR [comp_dirty],0
 mov DWORD PTR [timer_ticks],200
 call console_tick
 cmp BYTE PTR [comp_dirty],3
 jne fail
 call console_draw_cached
 mov eax,[console_meta+12]
 cmp eax,[console_rows]
 jae fail
 cmp BYTE PTR [console_dirty_rows152+eax],1
 jne fail
 /* Character and attribute really are cached as little-endian VGA words. */
 cmp WORD PTR [con_test_cells+5*256+4*2],0x0768
 jne fail
 xor ebx,ebx
 jmp exit
fail: mov ebx,[case_no]
exit: mov eax,1
 int 0x80
/* Real render instructions call these instrumented primitives; preserve
 * the same register ABI as gfx_fillrect/gfx_textout in the kernel. */
gfx_fillrect:
 cmp ecx,5
 jne .selection
 cmp esi,3
 jne .selection
 cmp dx,0xc618
 jne .selection
 inc DWORD PTR [caret_count]
 mov [caret_y],ebx
.selection:
 cmp dx,0x0010
 jne .done
 cmp esi,10
 jne .done
 mov [selection_width],ecx
.done: ret
wm_bevel:
ui_menu_normal:
gfx_textout:
debug_string:
wm_click_reset:
 ret

wm_get:
 cmp eax,3
 jne .bad
 mov edi,OFFSET FLAT:window3
 clc
 ret
.bad: stc
 ret
sh_visible: jmp wm_get
wm_hit: mov eax,3
 ret

wm_raise:
 mov [wm_focus],eax
 ret
sh_activate: jmp wm_raise

wm_geometry_dirty:
 mov BYTE PTR [comp_dirty],1
 ret
wm_destroy: ret
rtc_read: stc
 ret
con_test_tick: xor eax,eax
 ret
con_test_cancel: ret
/* cdecl bridge supplies the extra FAT32 argument. */
con_test_key:
 push 0
 push DWORD PTR [esp+16]
 push DWORD PTR [esp+16]
 push DWORD PTR [esp+16]
 call con_key
 add esp,16
 ret
.data
.balign 4
con_test_api:
 .space 0x4c
 .long con_init,con_test_key,con_scroll,con_view
 .space 0x0c
 .long 0x364e4f43,con_test_tick,con_select,con_selection,con_copy,con_paste,con_test_cancel
window3: .long 96,110,608,376,0,1
wm_windows: .space 72
wm_focus: .long 3
wm_next: .long 3
wm_maximized: .long 0
wm_button: .long 0
wm_drag: .long 0
comp_valid: .byte 1,1,1
comp_focus: .long 3,3,3
app_menu_owner: .long 0
wm_system_menu: .long 0
gfx_width: .long 608
gfx_height: .long 376
gfx_cursor_x: .long 0
gfx_cursor_y: .long 0
timer_ticks: .long 0
rtc_data: .space 8
case_no: .long 0
caret_count: .long 0
caret_y: .long 0
selection_width: .long 0
event: .long 2,0,0,0
comp_ready: .byte 1
comp_dirty: .byte 0
sh_menu: .byte 0
cmd: .asciz "echo hi\r"
.bss
.balign 16
con_test_state: .space 65536
con_test_view: .space 8192
con_test_cells: .space 16384
con_test_clip: .space 16384
con_test_stack: .space 32768

con_test_stack_end:
