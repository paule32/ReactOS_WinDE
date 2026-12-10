; Private PNG renderer. Separate from desktop/compositor initialization;
; do not activate GUI input for this static splash target.
AMIGA_SURFACE equ COMP_BOOT_END
AMIGA_WORK equ AMIGA_SURFACE+0x100000
AMIGA_WORK_BYTES equ 0x30000
AMIGA_SCRATCH_END equ AMIGA_WORK+AMIGA_WORK_BYTES

boot_png_amiga:
 pushfd
 cli
 pushad
 cmp dword [NATIVE_BASE],0x344e4452
 jne .bad
 cmp dword [NATIVE_BASE+4],1
 jne .bad
 cmp dword [NATIVE_BASE+0x84],0x31474e50 ; PNG1
 jne .bad
 cmp dword [NATIVE_BASE+0x88],NATIVE_LOAD_BASE
 jb .bad
 cmp dword [NATIVE_BASE+0x88],NATIVE_CODE_END
 jae .bad
 cmp dword [AMIGA_PNG_BASE],AMIGA_PNG_MAGIC
 jne .bad
 cmp dword [AMIGA_PNG_BASE+4],45
 jb .bad
 cmp dword [AMIGA_PNG_BASE+4],AMIGA_PNG_MAX
 ja .bad
 mov ebx,AMIGA_SURFACE
.alloc:
 call alloc_page
 jc .release_error
 mov edx,eax
 mov eax,ebx
 call map_page
 jc .free_failed
 add ebx,4096
 cmp ebx,AMIGA_SCRATCH_END
 jb .alloc
 NC_ENTER
 push dword AMIGA_WORK_BYTES
 push dword AMIGA_WORK
 push dword 600
 push dword 800
 push dword AMIGA_SURFACE
 push dword [AMIGA_PNG_BASE+4]
 push dword AMIGA_PNG_BASE+8
 call [NATIVE_BASE+0x88]
 NC_EXIT
 test eax,eax
 jnz .release_error
 ; Publish once, only after CRC, DEFLATE, Adler and all rows validated.
 ; gfx_bitblt respects the original VESA pitch and packed source stride.
 push ebx
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov ebp,AMIGA_SURFACE
 call gfx_bitblt
 pop ebx
 mov ebp,1
 jmp .release
.free_failed:
 mov eax,edx
 call free_page
.release_error:
 xor ebp,ebp
.release:
 cmp ebx,AMIGA_SURFACE
 je .released
 sub ebx,4096
 mov eax,ebx
 call unmap_page
 jc .bad
 mov eax,edx
 call free_page
 jc .bad
 jmp .release
.released:
 test ebp,ebp
 jz .bad
 mov esi,amiga_png_ok
 call debug_string
 popad
 popfd
 clc
 ret
.bad:
 mov esi,amiga_png_error
 call debug_string
 popad
 popfd
 stc
 ret
amiga_png_ok db 'AMIGA PNG DISPLAY OK',10,0
amiga_png_error db 'AMIGA PNG ERROR - USING LEGACY SPLASH',10,0
