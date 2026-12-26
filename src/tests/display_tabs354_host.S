/* Exercise the native renderer with clipped fills and bitmap text. */
.text
.global _start
.macro hit x,y,w,h,action
 mov esi,\x
 mov ebx,\y
 mov ecx,\w
 mov edx,\h
 call display_hit354
 cmp ecx,\action
 jne fail
.endm
.macro pixel x,y,color
 cmp WORD PTR [pixels+2*(440*\y+\x)],\color
 jne fail
.endm
_start:
 lea edi,[panel]
 mov r9d,1
 call display_draw354
 /* The selected tab is raised and joins the page, while the other tabs
  * start lower and retain their own visible bottom edge. */
 pixel 13,43,DP_LIGHT355
 pixel 16,50,DP_PAPER354
 pixel 17,50,DP_ACCENT354
 pixel 25,54,DP_INK354
 pixel 114,45,DP_CARD354
 pixel 114,47,DP_LIGHT355
 pixel 114,67,DP_DARK355
 pixel 16,68,DP_PAPER354
 pixel 30,89,DP_LIGHT355
 pixel 34,95,DP_DARK355
 pixel 40,110,0x4e58
 pixel 65,213,DP_LIGHT355
 pixel 194,97,DP_STRIP354
 pixel 198,117,DP_WELL355
 pixel 315,368,DP_LIGHT355
 pixel 411,385,DP_DARK355
 hit 13,43,440,424,300
 hit 110,67,440,424,300
 hit 113,43,440,424,0
 hit 113,47,440,424,301
 hit 213,47,440,424,302
 hit 410,67,440,424,303
 hit 412,67,440,424,0
 hit 112,68,440,424,0
 hit 194,152,440,424,312
 hit 315,368,440,424,323

 mov r9d,2
 mov DWORD PTR [panel+PN_FOCUS],2
 mov DWORD PTR [panel+PN_AVAILABLE],1
 call display_draw354
 pixel 214,43,DP_LIGHT355
 pixel 217,52,DP_ACCENT354
 pixel 37,98,0x0598
 hit 194,125,440,424,311
 hit 194,181,440,424,0

 mov r9d,3
 mov DWORD PTR [panel+PN_FOCUS],1
 mov DWORD PTR [panel+PN_AVAILABLE],0
 hit 250,168,440,424,0
 mov DWORD PTR [panel+PN_AVAILABLE],1
 call display_draw354
 pixel 117,52,DP_ACCENT354
 pixel 54,121,DP_ACCENT354
 pixel 305,187,DP_DARK355
 hit 250,168,440,424,320
 hit 382,191,440,424,322
 hit 382,206,440,424,321

 mov r9d,4
 mov DWORD PTR [panel+PN_FOCUS],3
 mov BYTE PTR [panel+PN_FIELDS+16+14],'1'
 call display_draw354
 pixel 317,52,DP_ACCENT354
 pixel 123,80,DP_LIGHT355
 pixel 130,88,DP_PAPER354
 pixel 252,257,DP_LIGHT355
 pixel 260,258,DP_DARK355
 pixel 31,251,DP_DARK355
 pixel 34,283,0x4010
 hit 231,255,440,424,330
 hit 248,260,440,424,331
 hit 383,274,440,424,338
 hit 384,270,440,424,0
 hit 36,260,440,424,341
 hit 285,325,440,424,340
 hit 218,370,440,424,323
 hit 315,368,440,424,400+'S'
 hit 315,368,419,424,0
 hit 315,368,440,423,0

 mov r9d,5
 mov DWORD PTR [panel+PN_SELECTED],1
 mov BYTE PTR [panel+PN_FIELDS+32+14],'1'
 call display_draw354
 pixel 32,294,DP_STRIP354
 hit 36,274,440,424,342
 hit 36,294,440,424,343
 hit 36,314,440,424,344
 hit 250,260,440,424,345
 hit 315,370,440,424,345
 mov DWORD PTR [panel+PN_SELECTED],0
 mov DWORD PTR [panel+PN_ADAPTER],1
 hit 194,84,440,424,400+'P'
 hit 250,260,440,424,0
 hit 315,370,440,424,340
 mov DWORD PTR [panel+PN_ADAPTER],0
 mov DWORD PTR [panel+PN_MODE],1
 hit 315,373,440,424,427
 hit 194,373,440,424,413
 hit 13,43,440,424,0
 hit 250,260,440,424,0
 mov DWORD PTR [panel+PN_MODE],0
 mov DWORD PTR [panel+PN_AUTO],1
 hit 194,373,440,424,413
 hit 300,373,440,424,427
 mov r9d,6
 mov DWORD PTR [panel+PN_HELP],1
 mov eax,4
 call panel_reset159
 cmp DWORD PTR [window+WM_H],424
 jne fail
 cmp DWORD PTR [window+WM_Y],142
 jne fail
 mov DWORD PTR [panel+PN_HELP],0
 mov DWORD PTR [window+WM_H],300
 mov eax,4
 call panel_reset159
 cmp DWORD PTR [window+WM_H],300
 jne fail
 cmp WORD PTR [guard_before],0x1234
 jne fail
 cmp WORD PTR [guard_after],0x5678
 jne fail
 xor edi,edi
 jmp exit
fail:
 mov edi,r9d
exit:
 mov eax,60
 syscall

/* Keep the supervisor boundary mocked, but run the production resize. */
.equ WM_Y,4
.equ WM_H,12
panel_kind159:
 clc
 ret
panel_call159:
 lea eax,[panel]
 ret
wm_get:
 lea edi,[window]
 clc
 ret
wm_destroy:
 jmp fail

.data
.balign 4
gfx_width: .long 440
gfx_height: .long 424
gfx_pitch: .long 880
gfx_base: .long pixels
panel: .zero 804
window: .long 64,210,440,300,0,1
comp_work_h352: .long 566
sm_window_kind155: .byte 0,0,0,10
guard_before: .word 0x1234
pixels: .zero 440*424*2
guard_after: .word 0x5678
