; Display Settings: native tab strip and independent client pages.
; The supervisor authenticates the DISPLAY.EXE presentation marker.
DP_PAGE_X354 equ 12
DP_TABS_Y354 equ 43
DP_TAB_W354 equ 100
DP_PAGE_Y354 equ 68
DP_PAGE_W354 equ 400
DP_MIN_W354 equ 420
DP_HEIGHT356 equ 424
DP_MIN_H354 equ DP_HEIGHT356
DP_PAGE_H356 equ 292
DP_FOOTER_Y356 equ 368
DP_STRIP354 equ 0x192f
DP_PAPER354 equ 0xd6ba
DP_INK354 equ 0x10a4
DP_MUTED354 equ 0x39e8
DP_ACCENT354 equ 0x04f2
DP_BORDER354 equ 0x738e
DP_CARD354 equ 0xbd96
DP_LIGHT355 equ 0xffff
DP_DARK355 equ 0x39c7
DP_WELL355 equ 0xf7de
DP_SLIDER_X355 equ 231
DP_SLIDER_STEP355 equ 17
DP_SLIDER_W355 equ 153
DP_SLIDER_Y355 equ 255
DP_SLIDER_H355 equ 20

%macro dp_rect354 5
 mov eax,%1
 mov ebx,%2
 mov ecx,%3
 mov esi,%4
 mov dx,%5
 call gfx_fillrect
%endmacro

; EDI is the panel snapshot. Coordinates are relative to the window surface.
display_draw354:
 pushad
 cmp dword [gfx_width],DP_MIN_W354
 jb .small
 cmp dword [gfx_height],DP_MIN_H354
 jb .small
 ; Recessed page well under individual tab shoulders. The active tab
 ; covers the frame's upper rim only under its own interior.
 dp_rect354 DP_PAGE_X354,DP_TABS_Y354,DP_PAGE_W354,25,DP_CARD354
 dp_rect354 DP_PAGE_X354,DP_PAGE_Y354,DP_PAGE_W354,DP_PAGE_H356,DP_PAPER354
 xor edx,edx
 call display_edge355
 xor ebp,ebp
.tabs:
 imul eax,ebp,DP_TAB_W354
 lea eax,[eax+DP_PAGE_X354+1]
 mov ebx,DP_TABS_Y354+4
 mov ecx,DP_TAB_W354-2
 mov esi,21
 mov dx,DP_CARD354
 cmp ebp,[edi+PN_FOCUS]
 jne .tab_box
 sub ebx,4
 add esi,5
 mov dx,DP_PAPER354
.tab_box:
 call gfx_fillrect
 xor edx,edx
 call display_edge355
 cmp ebp,[edi+PN_FOCUS]
 jne .tab_text
 ; Flatten the lower seam where the chosen page meets the active tab.
 add eax,1
 mov ebx,DP_PAGE_Y354-1
 sub ecx,2
 mov esi,2
 mov dx,DP_PAPER354
 call gfx_fillrect
 sub eax,1
 add ecx,2
 add eax,4
 mov ebx,DP_TABS_Y354+6
 mov ecx,3
 mov esi,13
 mov dx,DP_ACCENT354
 call gfx_fillrect
 sub eax,4
 mov ecx,DP_TAB_W354-2
.tab_text:
 add ecx,eax
 sub ecx,4
 add eax,12
 mov ebx,DP_TABS_Y354+7
 mov esi,[display_tab_names354+ebp*4]
 mov dx,DP_INK354
 call ui_menu_normal
 inc ebp
 cmp ebp,4
 jb .tabs

 cmp dword [edi+PN_FOCUS],3
 je .settings
 ; Monitor housing, shadow bevel, inset screen and pedestal.
 dp_rect354 28,89,146,117,DP_CARD354
 xor edx,edx
 call display_edge355
 dp_rect354 34,95,134,106,DP_STRIP354
 mov edx,1
 call display_edge355
 dp_rect354 37,98,128,100,DP_INK354
 dp_rect354 79,206,44,7,DP_CARD354
 xor edx,edx
 call display_edge355
 dp_rect354 65,213,72,8,DP_CARD354
 xor edx,edx
 call display_edge355
 dp_rect354 155,201,5,3,DP_ACCENT354
 call display_group355
 mov eax,[edi+PN_FOCUS]
 add eax,1
 cmp eax,3
 ja .done
 cmp eax,1
 je .background
 cmp eax,2
 je .saver
 ; An original scheme sample made from window and text swatches.
 mov ebp,[edi+PN_AVAILABLE]
 cmp ebp,3
 jae .done
 dp_rect354 37,98,128,100,[display_scheme354+ebp*2]
 dp_rect354 50,117,101,62,DP_PAPER354
 dp_rect354 50,117,101,14,DP_STRIP354
 dp_rect354 60,141,55,3,DP_INK354
 dp_rect354 60,150,78,3,DP_BORDER354
 dp_rect354 98,162,39,9,[display_scheme354+ebp*2]
 mov esi,display_scheme_label354
 jmp .right_label
.background:
 mov ebp,[edi+PN_AVAILABLE]
 cmp ebp,3
 jae .done
 dp_rect354 37,98,128,100,[display_background354+ebp*2]
 test ebp,ebp
 jz .pattern_done
 cmp ebp,1
 je .weave
 mov ebp,39
.tiles:
 dp_rect354 ebp,124,14,14,0xbf78
 dp_rect354 ebp,154,14,14,0xbf78
 add ebp,24
 cmp ebp,159
 jb .tiles
 jmp .pattern_done
.weave:
 mov ebp,104
.stripe:
 dp_rect354 37,ebp,128,2,0xa6d7
 add ebp,10
 cmp ebp,195
 jb .stripe
.pattern_done:
 mov esi,display_pattern_label354
 jmp .right_label
.saver:
 cmp dword [edi+PN_AVAILABLE],0
 je .timer
 xor ebp,ebp
 mov al,[edi+PN_FIELDS+48]
 cmp al,'1'
 sete al
 movzx ebp,al
 shl ebp,1
 or ebp,[edi+PN_ADAPTER]
 imul ebp,12
 lea ebp,[ebp+53]
 cmp dword [edi+PN_AVAILABLE],1
 jne .pulse
 dp_rect354 ebp,120,18,18,DP_ACCENT354
 add ebp,23
 dp_rect354 ebp,146,12,12,0xff38
 sub ebp,19
 dp_rect354 ebp,172,8,8,0xaccf
 jmp .timer
.pulse:
 dp_rect354 54,125,94,46,DP_STRIP354
 dp_rect354 ebp,133,16,30,0xfcc7
 add ebp,8
 dp_rect354 ebp,139,14,18,DP_ACCENT354
.timer:
 dp_rect354 305,187,94,34,DP_WELL355
 mov edx,1
 call display_edge355
 mov eax,312
 mov ebx,196
 mov ecx,378
 lea esi,[edi+PN_FIELDS]
 mov dx,DP_INK354
 call ui_menu_normal
 mov eax,197
 mov ebx,196
 mov ecx,304
 mov esi,display_wait354
 mov dx,DP_INK354
 call ui_menu_normal
 mov esi,display_saver_label354
.right_label:
 ; Interrupt the group-box rim across the measured label only.
 call ui_menu_width153
 lea ecx,[eax+8]
 push esi
 dp_rect354 192,86,ecx,4,DP_PAPER354
 pop esi
 mov eax,196
 mov ebx,80
 mov ecx,400
 mov dx,DP_MUTED354
 call ui_menu_normal
 jmp .controls

.settings:
 cmp dword [edi+PN_ADAPTER],0
 jne .advanced
 call display_main356
 jmp .controls
.advanced:
 dp_rect354 22,83,158,134,DP_BORDER354
 mov edx,1
 call display_edge355
 dp_rect354 24,85,154,130,DP_WELL355
 ; Smaller desktop sample leaves room for the draft details beneath it.
 dp_rect354 46,90,110,66,DP_CARD354
 xor edx,edx
 call display_edge355
 dp_rect354 51,95,100,54,DP_STRIP354
 mov edx,1
 call display_edge355
 dp_rect354 55,99,92,46,0x346f
 dp_rect354 56,137,90,7,DP_CARD354
 dp_rect354 82,106,42,26,DP_WELL355
 dp_rect354 82,106,42,6,DP_STRIP354
 dp_rect354 88,117,25,2,DP_BORDER354
 dp_rect354 88,122,17,2,DP_BORDER354
 dp_rect354 88,156,26,4,DP_DARK355
 dp_rect354 74,160,54,5,DP_CARD354
 xor edx,edx
 call display_edge355
 xor ebp,ebp
.mode_fields:
 mov eax,[display_draft_x355+ebp*4]
 mov ebx,[display_draft_y355+ebp*4]
 mov ecx,[display_draft_right355+ebp*4]
 mov esi,ebp
 shl esi,4
 lea esi,[edi+PN_FIELDS+esi]
 mov dx,DP_INK354
 call ui_menu_normal
 inc ebp
 cmp ebp,5
 jb .mode_fields
 mov eax,24
 mov ebx,221
 mov ecx,224
 lea esi,[edi+PN_LINES+48]
 mov dx,DP_MUTED354
 call ui_menu_normal
 mov eax,232
 mov ecx,401
 lea esi,[edi+PN_LINES+5*48]
 call ui_menu_normal
.controls:
 call display_control_table354
 mov ebp,esi
.row:
 cmp dword [ebp+16],0
 je .overlay356
 cmp dword [ebp+16],341
 je .next_row
 cmp dword [ebp+16],320
 jne .draw_row
 cmp dword [edi+PN_AVAILABLE],0
 je .next_row
.draw_row:
 mov eax,[ebp]
 mov ebx,[ebp+4]
 mov ecx,[ebp+8]
 mov esi,[ebp+12]
 mov edx,[ebp+16]
 sub edx,310
 cmp edx,2
 jbe .choice
 mov dx,DP_PAPER354
 call gfx_fillrect
 xor edx,edx
 call display_edge355
 cmp dword [ebp+16],321
 je .spinner
 cmp dword [ebp+16],322
 je .spinner
 mov esi,[ebp+20]
 cmp dword [ebp+16],320
 jne .center
 cmp dword [edi+PN_SELECTED],0
 je .center
 mov esi,display_stop354
.center:
 ; Use the same native font metric as the renderer for centered captions.
 push eax
 call ui_menu_width153
 mov edx,[ebp+8]
 sub edx,eax
 jns .center_offset
 xor edx,edx
.center_offset:
 shr edx,1
 pop eax
 add ecx,eax
 sub ecx,3
 add eax,edx
 add ebx,3
 mov dx,DP_INK354
 call ui_menu_normal
 jmp .next_row
.spinner:
 call display_spin_arrow355
 jmp .next_row
.choice:
 cmp edx,[edi+PN_AVAILABLE]
 jne .neutral_choice
 mov dx,DP_STRIP354
 call gfx_fillrect
 mov dx,DP_LIGHT355
 jmp .choice_label
.neutral_choice:
 mov dx,DP_WELL355
 call gfx_fillrect
 mov dx,DP_INK354
.choice_label:
 add ecx,eax
 sub ecx,6
 add eax,8
 add ebx,2
 mov esi,[ebp+20]
 call ui_menu_normal
.next_row:
 add ebp,24
 jmp .row
.overlay356:
 cmp dword [edi+PN_FOCUS],3
 jne .done
 cmp dword [edi+PN_SELECTED],1
 jne .done
 cmp dword [edi+PN_ADAPTER],0
 jne .done
 cmp dword [edi+PN_MODE],0
 jne .done
 cmp dword [edi+PN_AUTO],0
 jne .done
 call display_depth_list356
 jmp .done
.small:
 mov eax,12
 mov ebx,50
 mov ecx,[gfx_width]
 sub ecx,8
 mov esi,display_small354
 mov dx,DP_INK354
 call ui_menu_normal
.done:
 popad
 ret

; Standard relief edges for action controls and panel frames.
; EAX x, EBX y, ECX width, ESI height, EDX 0 raised or 1 recessed.
display_edge355:
 pushad
 mov ebp,DP_LIGHT355
 mov edi,DP_DARK355
 test edx,edx
 jz .edge
 xchg ebp,edi
.edge:
 mov dx,bp
 push esi
 mov esi,1
 call gfx_fillrect
 pop esi
 push ecx
 mov ecx,1
 call gfx_fillrect
 pop ecx
 mov dx,di
 push eax
 push ecx
 lea eax,[eax+ecx-1]
 mov ecx,1
 call gfx_fillrect
 pop ecx
 pop eax
 lea ebx,[ebx+esi-1]
 mov esi,1
 call gfx_fillrect
 popad
 ret

display_spin_arrow355:
 pushad
 add eax,9
 add ebx,6
 mov ecx,1
 mov esi,1
 mov dx,DP_INK354
 cmp dword [ebp+16],322
 je .up
 sub eax,2
 add ecx,4
 call gfx_fillrect
 inc eax
 inc ebx
 sub ecx,2
 call gfx_fillrect
 inc eax
 inc ebx
 sub ecx,2
 call gfx_fillrect
 jmp .done
.up:
 call gfx_fillrect
 dec eax
 inc ebx
 add ecx,2
 call gfx_fillrect
 dec eax
 inc ebx
 add ecx,2
 call gfx_fillrect
.done:
 popad
 ret

display_group355:
 pushad
 mov eax,190
 mov ebx,87
 mov ecx,214
 mov esi,79
 cmp dword [edi+PN_FOCUS],1
 jne .group
 mov esi,143
.group:
 mov dx,DP_PAPER354
 call gfx_fillrect
 mov edx,1
 call display_edge355
 dp_rect354 193,96,208,60,DP_WELL355
 mov edx,1
 call display_edge355
 popad
 ret

display_main356:
 pushad
 ; Original ReactOS DE preview in a broad desktop CRT housing.
 dp_rect354 123,80,182,132,DP_CARD354
 xor edx,edx
 call display_edge355
 dp_rect354 127,84,174,124,DP_PAPER354
 xor edx,edx
 call display_edge355
 dp_rect354 135,91,158,102,DP_STRIP354
 mov edx,1
 call display_edge355
 dp_rect354 139,95,150,94,0x346f
 dp_rect354 139,181,150,8,DP_CARD354
 dp_rect354 142,183,28,5,DP_LIGHT355
 dp_rect354 169,115,91,52,DP_WELL355
 xor edx,edx
 call display_edge355
 dp_rect354 171,117,87,9,DP_STRIP354
 dp_rect354 177,133,35,3,DP_BORDER354
 dp_rect354 177,141,52,3,DP_BORDER354
 dp_rect354 177,151,23,7,DP_ACCENT354
 dp_rect354 280,199,6,3,DP_ACCENT354
 dp_rect354 191,212,46,8,DP_DARK355
 dp_rect354 175,220,78,6,DP_CARD354
 xor edx,edx
 call display_edge355

 dp_rect354 23,241,177,65,DP_PAPER354
 mov edx,1
 call display_edge355
 dp_rect354 217,241,182,65,DP_PAPER354
 mov edx,1
 call display_edge355
 dp_rect354 28,240,74,3,DP_PAPER354
 dp_rect354 222,240,77,3,DP_PAPER354
 mov eax,30
 mov ebx,233
 mov ecx,198
 mov esi,display_palette356
 mov dx,DP_INK354
 call ui_menu_normal
 mov eax,224
 mov ecx,396
 mov esi,display_resolution354
 call ui_menu_normal

 ; Native combo field and palette band.
 dp_rect354 31,251,161,22,DP_WELL355
 mov edx,1
 call display_edge355
 mov eax,37
 mov ebx,254
 mov ecx,172
 mov esi,[edi+PN_AVAILABLE]
 cmp esi,2
 jbe .depth_index
 xor esi,esi
.depth_index:
 mov esi,[display_depth_labels356+esi*4]
 mov dx,DP_INK354
 call ui_menu_normal
 dp_rect354 173,253,17,18,DP_CARD354
 xor edx,edx
 call display_edge355
 dp_rect354 178,259,7,1,DP_INK354
 dp_rect354 179,260,5,1,DP_INK354
 dp_rect354 180,261,3,1,DP_INK354
 dp_rect354 181,262,1,1,DP_INK354
 dp_rect354 31,280,161,17,DP_LIGHT355
 mov edx,1
 call display_edge355
 xor ebp,ebp
.spectrum:
 imul eax,ebp,13
 add eax,34
 mov ebx,283
 mov ecx,13
 mov esi,11
 mov dx,[display_colors356+ebp*2]
 call gfx_fillrect
 inc ebp
 cmp ebp,12
 jb .spectrum
 call display_slider_draw355

 ; Active mode and draft monitor are separate from the resolution control.
 dp_rect354 23,315,252,31,DP_WELL355
 mov edx,1
 call display_edge355
 mov eax,29
 mov ebx,322
 mov ecx,270
 lea esi,[edi+PN_LINES+48]
 mov dx,DP_MUTED354
 call ui_menu_normal
 popad
 ret

display_slider_draw355:
 pushad
 dp_rect354 DP_SLIDER_X355+5,264,142,5,DP_CARD354
 mov edx,1
 call display_edge355
 mov ebp,DP_SLIDER_X355+8
.ticks:
 dp_rect354 ebp,273,1,3,DP_BORDER354
 add ebp,DP_SLIDER_STEP355
 cmp ebp,DP_SLIDER_X355+DP_SLIDER_W355
 jb .ticks
 movzx ebp,byte [edi+PN_FIELDS+16+14]
 sub ebp,'0'
 cmp ebp,8
 ja .value
 imul ebp,DP_SLIDER_STEP355
 add ebp,DP_SLIDER_X355+4
 dp_rect354 ebp,257,9,15,DP_PAPER354
 xor edx,edx
 call display_edge355
.value:
 lea esi,[edi+PN_FIELDS+16]
 call ui_menu_width153
 mov edx,616
 sub edx,eax
 shr edx,1
 mov eax,edx
 mov ebx,282
 mov ecx,396
 mov dx,DP_INK354
 call ui_menu_normal
 popad
 ret

display_depth_list356:
 pushad
 dp_rect354 31,273,161,62,DP_WELL355
 mov edx,1
 call display_edge355
 xor ebp,ebp
.row:
 imul ebx,ebp,20
 add ebx,274
 mov dx,DP_INK354
 movzx eax,byte [edi+PN_FIELDS+32+14]
 sub eax,'0'
 cmp ebp,eax
 jne .label
 mov eax,32
 mov ecx,159
 mov esi,20
 mov dx,DP_STRIP354
 call gfx_fillrect
 mov dx,DP_LIGHT355
.label:
 mov eax,37
 mov ecx,188
 add ebx,3
 mov esi,[display_depth_labels356+ebp*4]
 call ui_menu_normal
 inc ebp
 cmp ebp,3
 jb .row
 popad
 ret

; ESI=x, EBX=y relative to window. EDI=panel, EBP=handle, ECX/EDX
; actual window size. Return the native action in ECX, or zero.
display_hit354:
 cmp ecx,DP_MIN_W354
 jb .miss
 cmp edx,DP_MIN_H354
 jb .miss
 cmp dword [edi+PN_AUTO],0
 jne .controls
 cmp dword [edi+PN_MODE],0
 jne .controls
 cmp dword [edi+PN_FOCUS],3
 jne .tabs
 cmp dword [edi+PN_SELECTED],0
 je .tabs
 ; An open popup owns the click. Outside clicks only dismiss it.
 mov ecx,345
 cmp esi,32
 jb .popup_done
 cmp esi,191
 jae .popup_done
 mov eax,ebx
 sub eax,274
 cmp eax,60
 jae .popup_done
 mov ecx,20
 xor edx,edx
 div ecx
 lea ecx,[eax+342]
.popup_done:
 ret
.tabs:
 cmp ebx,DP_TABS_Y354
 jb .controls
 cmp ebx,DP_PAGE_Y354
 jae .controls
 mov eax,esi
 sub eax,DP_PAGE_X354
 cmp eax,DP_PAGE_W354
 jae .miss
 xor edx,edx
 mov ecx,DP_TAB_W354
 div ecx
 cmp edx,1
 jb .miss
 cmp edx,DP_TAB_W354-1
 jae .miss
 cmp ebx,DP_TABS_Y354+4
 jae .tab
 cmp eax,[edi+PN_FOCUS]
 jne .miss
.tab:
 lea ecx,[eax+300]
 ret
.controls:
 cmp dword [edi+PN_FOCUS],3
 jne .rows
 cmp dword [edi+PN_AUTO],0
 jne .rows
 cmp dword [edi+PN_MODE],0
 jne .rows
 cmp dword [edi+PN_ADAPTER],0
 jne .rows
 mov eax,esi
 sub eax,DP_SLIDER_X355
 cmp eax,DP_SLIDER_W355
 jae .rows
 mov edx,ebx
 sub edx,DP_SLIDER_Y355
 cmp edx,DP_SLIDER_H355
 jae .rows
 xor edx,edx
 mov ecx,DP_SLIDER_STEP355
 div ecx
 lea ecx,[eax+330]
 ret
.rows:
 push esi
 call display_control_table354
 mov edx,esi
 pop esi
.next:
 mov ecx,[edx+16]
 test ecx,ecx
 jz .miss
 cmp ecx,320
 jne .check
 cmp dword [edi+PN_AVAILABLE],0
 je .advance
.check:
 mov eax,esi
 sub eax,[edx]
 cmp eax,[edx+8]
 jae .advance
 mov eax,ebx
 sub eax,[edx+4]
 cmp eax,[edx+12]
 jb .hit
.advance:
 add edx,24
 jmp .next
.hit:
 ret
.miss:
 xor ecx,ecx
 ret

display_control_table354:
 mov esi,display_trial354
 cmp dword [edi+PN_AUTO],0
 jne .done
 mov esi,display_save354
 cmp dword [edi+PN_MODE],0
 jne .done
 mov eax,[edi+PN_FOCUS]
 cmp eax,3
 jb .valid
 mov esi,display_mode_controls354
 cmp dword [edi+PN_ADAPTER],0
 je .done
 mov esi,display_advanced356
 jmp .done
.valid:
 mov esi,[display_controls354+eax*4]
.done:
 ret

align 4
display_tab_names354 dd display_bg_tab354,display_saver_tab354,display_style_tab354,display_modes_tab354
display_controls354 dd display_bg_controls354,display_saver_controls354,display_style_controls354,display_mode_controls354
display_background354 dw 0x4e58,0x7d74,0x2d0e
display_scheme354 dw 0x73d3,0x0598,0xe371
align 4
display_draft_x355 dd 30,30,118,30,97
display_draft_y355 dd 167,183,183,199,199
display_draft_right355 dd 174,117,174,96,174

display_bg_controls354:
 dd 194,97,206,19,310,display_solid354
 dd 194,116,206,19,311,display_weave354
 dd 194,135,206,20,312,display_tiles354
 dd 315,DP_FOOTER_Y356,97,24,323,display_close355
 dd 0,0,0,0,0,0
display_style_controls354:
 dd 194,97,206,19,310,display_slate354
 dd 194,116,206,19,311,display_ocean354
 dd 194,135,206,20,312,display_warm354
 dd 315,DP_FOOTER_Y356,97,24,323,display_close355
 dd 0,0,0,0,0,0
display_saver_controls354:
 dd 194,97,206,19,310,display_off354
 dd 194,116,206,19,311,display_orbit354
 dd 194,135,206,20,312,display_pulse354
 dd 194,161,206,21,320,display_play354
 dd 379,189,19,15,322,0
 dd 379,204,19,15,321,0
 dd 315,DP_FOOTER_Y356,97,24,323,display_close355
 dd 0,0,0,0,0,0
display_mode_controls354:
 dd 280,317,119,27,340,display_advanced_label356
 dd 12,DP_FOOTER_Y356,103,23,400+'V',display_test_mode354
 dd 214,DP_FOOTER_Y356,94,23,323,display_close355
 dd 315,DP_FOOTER_Y356,97,23,400+'S',display_apply356
 dd 31,251,161,22,341,0
 dd 0,0,0,0,0,0
display_advanced356:
 dd 194,84,100,23,400+'P',display_prev354
 dd 300,84,100,23,400+'N',display_next354
 dd 194,113,100,23,400+'T',display_primary354
 dd 300,113,100,23,400+'M',display_driver354
 dd 194,142,100,23,400+'A',display_xminus354
 dd 300,142,100,23,400+'D',display_xplus354
 dd 194,171,100,23,400+'I',display_yminus354
 dd 300,171,100,23,400+'K',display_yplus354
 dd 194,200,100,23,400+'F',display_defaults354
 dd 300,200,100,23,400+'R',display_reload354
 dd 315,DP_FOOTER_Y356,97,23,340,display_back356
 dd 0,0,0,0,0,0
display_trial354:
 dd 194,DP_FOOTER_Y356,100,24,413,display_keep354
 dd 300,DP_FOOTER_Y356,100,24,427,display_revert354
 dd 0,0,0,0,0,0
display_save354:
 dd 194,DP_FOOTER_Y356,100,24,413,display_save_mode354
 dd 300,DP_FOOTER_Y356,100,24,427,display_cancel354
 dd 0,0,0,0,0,0

display_bg_tab354 db 'Background',0
display_saver_tab354 db 'Screen Saver',0
display_style_tab354 db 'Appearance',0
display_modes_tab354 db 'Settings',0
display_pattern_label354 db 'Background pattern',0
display_scheme_label354 db 'Color scheme',0
display_saver_label354 db 'Animation',0
display_wait354 db 'Idle delay draft',0
display_close355 db 'Close',0
display_solid354 db 'Coastal solid',0
display_weave354 db 'Light weave',0
display_tiles354 db 'Mosaic tiles',0
display_slate354 db 'Slate',0
display_ocean354 db 'Ocean',0
display_warm354 db 'Copper',0
display_off354 db 'Off',0
display_orbit354 db 'Orbit',0
display_pulse354 db 'Pulse',0
display_play354 db 'Start preview',0
display_stop354 db 'Stop preview',0
display_resolution354 db 'Resolution',0
display_palette356 db 'Color depth',0
display_advanced_label356 db 'Advanced...',0
display_apply356 db 'Apply',0
display_back356 db 'Back',0
display_bpp16_356 db 'High Color (16 bit)',0
display_bpp24_356 db 'True Color (24 bit)',0
display_bpp32_356 db 'True Color (32 bit)',0
align 4
display_depth_labels356 dd display_bpp16_356, display_bpp24_356, display_bpp32_356
display_colors356 dw 0x4010,0x001f,0x03ff,0x07ff,0x07e0,0x87e0,0xffe0,0xfd20,0xf800,0xf81f,0x981f,0x405f
display_prev354 db 'Prev. monitor',0
display_next354 db 'Next monitor',0
display_primary354 db 'Make primary',0
display_driver354 db 'Driver mode',0
display_xminus354 db 'X -100',0
display_xplus354 db 'X +100',0
display_yminus354 db 'Y -100',0
display_yplus354 db 'Y +100',0
display_test_mode354 db 'Test mode',0
display_defaults354 db 'Defaults',0
display_reload354 db 'Reload',0
display_save_mode354 db 'Save',0
display_keep354 db 'Keep mode',0
display_revert354 db 'Revert',0
display_cancel354 db 'Cancel',0
display_small354 db 'Enlarge this window to use Display Settings.',0
%unmacro dp_rect354 5
