/* Executes the NASM click/z-order routines translated to the GNU assembler. */
sh_visible:
 bt DWORD PTR [live_mask],eax
 jc 1f
 stc
 ret
1: clc
 ret
.global _start
_start:
 mov eax,1
 call wm_double_click
 jc fail1
 mov DWORD PTR [timer_ticks],50
 mov DWORD PTR [gfx_cursor_x],104
 call wm_double_click
 jnc fail1
 call wm_double_click
 jc fail1
 mov DWORD PTR [timer_ticks],101
 call wm_double_click
 jc fail1
 mov eax,2
 call wm_double_click
 jc fail2
 mov DWORD PTR [gfx_cursor_y],105
 call wm_click_motion
 cmp DWORD PTR [wm_click_target],0
 jne fail2
 mov eax,4
 mov DWORD PTR [timer_ticks],0xfffffff0
 call wm_double_click
 jc fail3
 mov DWORD PTR [timer_ticks],20
 call wm_double_click
 jnc fail3
 mov eax,1
 call wm_raise
 cmp DWORD PTR [wm_focus],1
 jne fail4
 cmp BYTE PTR [wm_zorder+WM_MAX155-1],1
 jne fail4
 mov eax,3
 call wm_raise
 cmp BYTE PTR [wm_zorder+WM_MAX155-1],3
 jne fail4
 cmp BYTE PTR [wm_zorder+WM_MAX155-2],1
 jne fail4
 mov DWORD PTR [live_mask],6
 call wm_pick_focus
 cmp DWORD PTR [wm_focus],1
 jne fail4
 call wm_cycle
 cmp DWORD PTR [wm_focus],2
 jne fail4
 mov DWORD PTR [live_mask],0
 call wm_pick_focus
 cmp DWORD PTR [wm_focus],0
 jne fail4
 xor ebx,ebx
 jmp exit
fail1: mov ebx,1
 jmp exit
fail2: mov ebx,2
 jmp exit
fail3: mov ebx,3
 jmp exit
fail4: mov ebx,4
exit: mov eax,1
 int 0x80
.data
.balign 4
wm_focus: .long 2
wm_zorder: .byte 1,2,3,4,5,6,7,8,9,10,11,12
.balign 4
wm_click_target: .long 0
wm_click_tick: .long 0
wm_click_x: .long 0
wm_click_y: .long 0
gfx_cursor_x: .long 100
gfx_cursor_y: .long 100
timer_ticks: .long 0
live_mask: .long 14
