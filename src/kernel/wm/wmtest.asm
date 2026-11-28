wm_selftest:
 pushad
 mov eax,40
 mov ebx,40
 mov ecx,380
 mov edx,260
 mov esi,wm_title1
 call wm_create
 jc .bad
 cmp eax,1
 jne .bad
 mov eax,250
 mov ebx,180
 mov ecx,420
 mov edx,300
 mov esi,wm_title2
 call wm_create
 jc .bad
 cmp eax,2
 jne .bad
 mov eax,300
 mov ebx,200
 call wm_hit
 cmp eax,2
 jne .bad
 mov eax,2
 mov ebx,790
 xor ecx,ecx
 call wm_move
 jnc .bad
%if STAGE >= 28
 mov eax,2
 mov ebx,779
 mov ecx,545
 call wm_move
 jc .bad
 mov eax,2
 mov ebx,780
 mov ecx,545
 call wm_move
 jnc .bad
 mov eax,2
 mov ebx,779
 mov ecx,546
 call wm_move
 jnc .bad
%endif
 mov eax,2
 mov ebx,260
 mov ecx,190
 call wm_move
 jc .bad
 mov eax,2
 mov ebx,250
 mov ecx,180
 call wm_move
 jc .bad
 mov eax,10
 mov ebx,10
 call wm_hit
 test eax,eax
 jnz .bad
 ; Verify destroy and focus fallback, then restore fixture slot for desktop.
 mov eax,2
 call wm_destroy
 jc .bad
 cmp dword [wm_focus],1
 jne .bad
 mov eax,2
 call wm_get
 jnc .bad
 mov dword [wm_windows+WM_SIZE+WM_LIVE],1
 mov dword [wm_focus],2
 mov esi,wm_ok
 call debug_string
 popad
 clc
 ret
.bad: mov esi,wm_error
 call debug_string
 popad
 stc
 ret
wm_title1 db 'WINDOW 1',0
wm_title2 db 'WINDOW 2',0
wm_ok db 'WM SELFTEST OK',10,0
wm_error db 'WM SELFTEST ERROR',10,0
wm_ready db 'WM DESKTOP OK',10,0
