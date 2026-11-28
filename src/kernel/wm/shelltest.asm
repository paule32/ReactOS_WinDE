sh_selftest:
 pushad
 call sh_minimize
 jc .bad
 cmp dword [wm_focus],1
 jne .bad
 mov eax,2
 call sh_visible
 jnc .bad
 mov eax,300
 mov ebx,200
 call wm_hit
 cmp eax,1
 jne .bad
 mov eax,2
 call sh_activate
 jc .bad
 cmp dword [sh_hidden],0
 jne .bad
 mov eax,10
 mov ebx,580
 call sh_click
 jnc .bad
 cmp byte [sh_menu],1
 jne .bad
 mov dword [gfx_cursor_x],40
 mov dword [gfx_cursor_y],470
 call sh_update_hover
 cmp byte [sh_hover],1
 jne .bad
 mov dword [gfx_cursor_y],510
 call sh_update_hover
 cmp byte [sh_hover],2
 jne .bad
 mov dword [gfx_cursor_x],200
 call sh_update_hover
 cmp byte [sh_hover],0
 jne .bad
 mov byte [comp_dirty],0
 mov eax,40
 mov ebx,470
 call sh_click
 jnc .bad
 cmp dword [wm_focus],1
 jne .bad
 cmp byte [sh_menu],0
 jne .bad
 mov eax,2
 call sh_activate
 jc .bad
 mov esi,sh_ok
 call debug_string
 popad
 clc
 ret
.bad: mov esi,sh_error
 call debug_string
 popad
 stc
 ret
sh_ok db 'SHELL SELFTEST OK',10,0
sh_error db 'SHELL SELFTEST ERROR',10,0
sh_ready db 'SHELL DESKTOP OK',10,0
