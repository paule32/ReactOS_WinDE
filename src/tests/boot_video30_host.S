/* Test the actual boot clear, GFX init, RAM scanout and full publication.
 * Uses the existing compositor/cursor host harness data and routines.
 * The real LFB is simulated RAM with a padded pitch and guard words. */
.text
_start:
 mov DWORD PTR [case_no],101
 lea edi,[real_fb]
 mov ecx,1632*600/2
 mov ax,0xa55a
 cld
 rep stosw
 call boot_clear_graphics
 call assert_black
 /* The Amiga loader leaves a white splash, including both corner pixels. */
 mov DWORD PTR [case_no],106
 mov DWORD PTR [boot_info+BI_TARGET],BOOT_TARGET_AMIGA
 mov DWORD PTR [boot_info+BI_AMIGA_SPLASH],AMIGA_SPLASH_MAGIC
 mov WORD PTR [real_fb],0xffff
 mov WORD PTR [real_fb+599*1632+799*2],0xffff
 call gfx_init
 jc fail
 cmp WORD PTR [real_fb],0xffff
 jne fail
 /* A later switch to the desktop sees a black framebuffer. */
 mov DWORD PTR [case_no],107
 mov DWORD PTR [boot_info+BI_TARGET],2
 call boot_clear_graphics
 call gfx_init
 jc fail
 mov DWORD PTR [case_no],101
 call assert_black
 cmp BYTE PTR [gfx_active],1
 jne fail
 cmp DWORD PTR [gfx_cursor_x],400
 jne fail
 cmp DWORD PTR [gfx_cursor_y],300
 jne fail
 /* In production comp_init saves this physical geometry and maps scratch. */
 mov eax,[gfx_base]
 mov [comp_hw_base],eax
 mov eax,[gfx_pitch]
 mov [comp_hw_pitch],eax
 call comp_boot_begin
 cmp DWORD PTR [comp_hw_base],OFFSET FLAT:COMP353_BOOT
 jne fail
 cmp DWORD PTR [comp_hw_pitch],1600
 jne fail
 mov DWORD PTR [case_no],102
 lea edi,[COMP_DESK]
 mov ecx,800*600
 mov ax,0x1234
 rep stosw
 call comp_present
 cmp DWORD PTR [comp_changed],600
 jne fail
 cmp WORD PTR [COMP353_BOOT],0x1234
 jne fail
 cmp WORD PTR [COMP353_BOOT+300*1600+400*2],0
 jne fail
 call assert_black
 mov BYTE PTR [gfx_cursor_shape],1
 call comp_present_cursor
 cmp WORD PTR [COMP353_BOOT+300*1600+400*2],CUR_COLOR
 jne fail
 call assert_black
 /* Change complete desktop and move cursor, then publish to scratch again. */
 mov DWORD PTR [case_no],103
 lea edi,[COMP_DESK]
 mov ecx,800*600
 mov ax,0x0410
 rep stosw
 mov BYTE PTR [gfx_cursor_shape],0
 mov DWORD PTR [gfx_cursor_x],10
 mov DWORD PTR [gfx_cursor_y],10
 call comp_present
 cmp WORD PTR [COMP353_BOOT],0x0410
 jne fail
 cmp WORD PTR [COMP_SHADOW],0x0410
 jne fail
 cmp BYTE PTR [comp_first],1
 jne fail
 call assert_black
 /* The shadow is already identical to the final RAM frame. A first-frame
  * force is mandatory, otherwise the physical framebuffer stays black. */
 mov DWORD PTR [case_no],104
 mov BYTE PTR [comp_dirty],1
 mov BYTE PTR [comp_cursor_dirty],1
 call comp_boot_finish
 jc fail
 cmp DWORD PTR [unmapped_count],235
 jne fail
 cmp DWORD PTR [freed_count],235
 jne fail
 cmp DWORD PTR [comp_changed],600
 jne fail
 cmp DWORD PTR [comp_hw_base],OFFSET FLAT:real_fb
 jne fail
 cmp DWORD PTR [gfx_base],OFFSET FLAT:real_fb
 jne fail
 cmp DWORD PTR [gfx_pitch],1632
 jne fail
 cmp BYTE PTR [comp_dirty],0
 jne fail
 cmp BYTE PTR [comp_cursor_dirty],0
 jne fail
 lea esi,[COMP_SHADOW]
 lea edi,[real_fb]
 mov ebx,600
.verify:
 mov ecx,400
 repe cmpsd
 jne fail
 mov ecx,16
 mov ax,0xa55a
 repe scasw
 jne fail
 dec ebx
 jnz .verify
 cmp WORD PTR [real_guard_before],0xa55a
 jne fail
 cmp WORD PTR [real_guard_after],0xa55a
 jne fail
 cmp WORD PTR [real_fb+10*1632+10*2],0
 jne fail
 cmp WORD PTR [real_fb+11*1632+11*2],CUR_COLOR
 jne fail
 /* Normal runtime damage tracking resumes on the real framebuffer. */
 mov DWORD PTR [case_no],105
 call comp_present
 cmp DWORD PTR [comp_changed],0
 jne fail
 mov DWORD PTR [gfx_cursor_x],20
 call comp_present_cursor
 cmp WORD PTR [real_fb+10*1632+10*2],0x0410
 jne fail
 cmp WORD PTR [real_fb+10*1632+20*2],0
 jne fail
 xor ebx,ebx
 jmp exit

assert_black:
 pushad
 lea edi,[real_fb]
 mov ebx,600
.row:
 xor eax,eax
 mov ecx,800
 repe scasw
 jne fail
 mov ax,0xa55a
 mov ecx,16
 repe scasw
 jne fail
 dec ebx
 jnz .row
 popad
 ret

/* Mock only PMM primitives. Every release must be in the designated range. */
unmap_page:
 mov edx,[unmapped_count]
 cmp edx,235
 jae .bad
 shl edx,12
 add edx,OFFSET FLAT:COMP353_BOOT
 cmp eax,edx
 jne .bad
 sub edx,OFFSET FLAT:COMP353_BOOT
 add edx,0x200000
 inc DWORD PTR [unmapped_count]
 clc
 ret
.bad: stc
 ret

free_page:
 push ecx
 mov ecx,[freed_count]
 cmp ecx,235
 jae .free_bad
 shl ecx,12
 add ecx,0x200000
 cmp eax,ecx
 jne .free_bad
 inc DWORD PTR [freed_count]
 pop ecx
 clc
 ret
.free_bad: pop ecx
 stc
 ret
debug_string: ret
.data
.balign 4
boot_info: .zero BI_VIDEO
.long 1,real_fb,1632,800,600
.zero BI_AMIGA_SPLASH-(BI_HEIGHT+4)
.long 0
video258_mode: .zero 32
comp_visible_bytes352: .long 960000
comp_boot_end352: .long COMP353_BOOT+962560
comp_boot_real_base: .long 0
comp_boot_real_pitch: .long 0
unmapped_count: .long 0
freed_count: .long 0
comp_boot_hidden_msg: .byte 0
comp_boot_ok_msg: .byte 0
comp_boot_error_msg: .byte 0
gfx_vesa_ok: .byte 0
gfx_error: .byte 0
real_guard_before: .word 0xa55a
real_fb: .zero 1632*600
real_guard_after: .word 0xa55a
.bss
.balign 4096
COMP353_BOOT: .zero 1048576

COMP_BOOT_END:
