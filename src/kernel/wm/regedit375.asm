; Detect a double-click on the same Registry value row.
RG_OPEN375 equ 9

; Value row EBX, owner EBP, local X ECX. Compare both coordinates with
; the same tolerance and timing used by desktop double-clicks.
reg_double375:
 pushad
 cmp ebp,[reg_click_owner375]
 jne .first
 cmp ebx,[reg_click_row375]
 jne .first
 mov eax,[timer_ticks]
 sub eax,[reg_click_tick375]
 cmp eax,50
 ja .first
 mov eax,[gfx_cursor_x]
 sub eax,[reg_click_x375]
 add eax,4
 cmp eax,8
 ja .first
 mov eax,[gfx_cursor_y]
 sub eax,[reg_click_y375]
 add eax,4
 cmp eax,8
 ja .first
 mov dword [reg_click_owner375],0
 popad
 stc
 ret
.first:
 mov [reg_click_owner375],ebp
 mov [reg_click_row375],ebx
 mov eax,[timer_ticks]
 mov [reg_click_tick375],eax
 mov eax,[gfx_cursor_x]
 mov [reg_click_x375],eax
 mov eax,[gfx_cursor_y]
 mov [reg_click_y375],eax
 popad
 clc
 ret

reg_click_owner375 dd 0
reg_click_row375 dd 0
reg_click_tick375 dd 0
reg_click_x375 dd 0
reg_click_y375 dd 0
