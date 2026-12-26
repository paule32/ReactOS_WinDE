; Stage 257: map only the already active BIOS surface, never change mode.
; Kernel-only descriptor, valid until the boot display mode changes.
VIDEO257_ALIAS equ 0x41000000
VIDEO257_MAX_BYTES equ 0x400000
video257_init:
 pushad
 pushfd
 cli
 cld
 cmp dword [video257_surface],0
 jne .done
 cmp dword [BI+BI_VIDEO],1
 jne .done
 mov ebx,[bochs256_base]
 test ebx,ebx
 jz .done
 cmp ebx,[BI+BI_FB]
 jne .done
 cmp dword [BI+BI_WIDTH],800
 jne .done
 cmp dword [BI+BI_HEIGHT],600
 jne .done
 mov eax,[BI+BI_PITCH]
 cmp eax,1600
 jb .done
 mov ecx,600
 mul ecx
 test edx,edx
 jnz .done
 cmp eax,VIDEO257_MAX_BYTES
 ja .done
 mov ebp,eax
 add eax,4095
 and eax,0xfffff000
 mov ecx,eax
 add eax,ebx
 jc .done
 mov edx,ebx
 mov eax,VIDEO257_ALIAS
 xor esi,esi
.map:
 call map_page
 jc .rollback
 add esi,4096
 add eax,4096
 add edx,4096
 cmp esi,ecx
 jb .map
 mov [video257_surface+4],ebx
 mov dword [video257_surface+8],VIDEO257_ALIAS
 mov [video257_surface+12],ebp
 mov eax,[BI+BI_PITCH]
 mov [video257_surface+16],eax
 mov dword [video257_surface+20],800
 mov dword [video257_surface+24],600
 mov dword [video257_surface+28],16
 mov dword [video257_surface],32
 mov esi,video257_ok
 call debug_string
 jmp .done
.rollback:
 test esi,esi
 jz .failed
 sub esi,4096
 lea eax,[esi+VIDEO257_ALIAS]
 call unmap_page
 jmp .rollback
.failed:
 mov esi,video257_fail
 call debug_string
.done:
 popfd
 popad
 ret
; EAX = descriptor pointer, CF if unavailable. No ownership transfer.
video257_get_surface:
 mov eax,video257_surface
 cmp dword [eax],32
 jne .bad
 clc
 ret
.bad:
 xor eax,eax
 stc
 ret
align 4
video257_surface: times 8 dd 0
video257_ok db 'VIDEO257 BOOT SURFACE ALIAS READY',10,0
video257_fail db 'VIDEO257 ALIAS FAILED - BIOS FALLBACK',10,0
