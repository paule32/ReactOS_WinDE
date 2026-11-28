dlg_selftest:
 pushad
 mov eax,267
 mov ebx,271
 call dlg_hit
 cmp eax,2
 jne .bad
 call dlg_post
 jc .bad
 mov eax,3
 call dlg_post
 jc .bad
 call dlg_dispatch
 cmp dword [dlg_clicks],1
 jne .bad
 cmp byte [dlg_checked],1
 jne .bad
 call dlg_pop
 jnc .bad
 mov eax,1
 call dlg_post
 jnc .bad
 mov ecx,7
.fill: mov eax,2
 call dlg_post
 jc .bad
 loop .fill
 call dlg_post
 jnc .bad
 call dlg_dispatch
 cmp dword [dlg_clicks],8
 jne .bad
 mov dword [dlg_clicks],0
 mov byte [dlg_checked],0
 mov esi,dlg_ok
 call debug_string
 popad
 clc
 ret
.bad: mov esi,dlg_error
 call debug_string
 popad
 stc
 ret
dlg_ok db 'DIALOG SELFTEST OK',10,0
dlg_error db 'DIALOG SELFTEST ERROR',10,0
