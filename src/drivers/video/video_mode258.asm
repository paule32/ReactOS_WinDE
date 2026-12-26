; Version 1 kernel-local surface binding. RGB565 only.
; The existing compositor requires 800x600. Reject other modes until migrated.
; Preserve all registers; CF indicates failure. No hardware writes.
video258_bind_boot:
 pushad
 cmp dword [BI+BI_VIDEO],1
 jne .bad
 mov ecx,[BI+BI_WIDTH]
 cmp ecx,800
 jne .bad
 mov edx,[BI+BI_HEIGHT]
 cmp edx,600
 jne .bad
 mov ebx,[BI+BI_PITCH]
 lea eax,[ecx*2]
 cmp ebx,eax
 jb .bad
 mov esi,[BI+BI_FB]
 test esi,esi
 jz .bad
 mov eax,ebx
 mul edx
 test edx,edx
 jnz .bad
 mov edi,eax
 add eax,esi
 jc .bad
 mov [video258_mode+4],esi
 mov [video258_mode+8],ebx
 mov [video258_mode+12],ecx
 mov eax,[BI+BI_HEIGHT]
 mov [video258_mode+16],eax
 mov [video258_mode+20],edi
 mov dword [video258_mode+24],16
 mov dword [video258_mode+28],1 ; RGB565
 mov [gfx_base],esi
 mov [gfx_pitch],ebx
 mov [gfx_width],ecx
 mov [gfx_height],eax
 mov dword [video258_mode],32
 popad
 clc
 ret
.bad:
 popad
 stc
 ret
; EAX descriptor, CF if not initialized.
video258_get_mode:
 mov eax,video258_mode
 cmp dword [eax],32
 jne .bad
 clc
 ret
.bad:
 xor eax,eax
 stc
 ret
align 4
video258_mode: times 8 dd 0
