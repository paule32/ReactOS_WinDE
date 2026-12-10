; All public routines preserve GPRs except EAX; CF on failure.
; IRQ exclusion covers every operation; caller owns a reference to pointers.
%macro OB_ENTER 0
 pushfd
 cli
 pushad
%endmacro
%macro OB_OK 0
 mov [esp+28],eax
 popad
 popfd
 clc
 ret
%endmacro
%macro OB_BAD 0
 mov dword [esp+28],0
 popad
 popfd
 stc
 ret
%endmacro
; EAX pointer -> EDI registry slot, preserves other registers.
ob_check:
 push ecx
 mov edi,ob_objects
 mov ecx,OB_MAX
 test eax,eax
 jz .bad
.loop:
 cmp [edi],eax
 je .ok
 add edi,4
 loop .loop
.bad:
 pop ecx
 stc
 ret
.ok:
 pop ecx
 clc
 ret
; EAX type -> owned object reference. Anonymous, zeroed body/header.
ob_create:
 OB_ENTER
 cmp eax,OB_DIRECTORY
 jb .bad
 cmp eax,OB_DRIVER
 ja .bad
 mov ebx,eax
 mov edi,ob_objects
 mov ecx,OB_MAX
 xor eax,eax
 cld
 repne scasd
 jne .bad
 sub edi,4
 mov eax,1
 mov ecx,OB_SIZE
 call kcalloc
 jc .bad
 mov [edi],eax
 mov [eax+OB_TYPE],ebx
 mov dword [eax+OB_REF],1
 inc dword [ob_count]
 OB_OK
.bad:
 OB_BAD

ob_reference:
 OB_ENTER
 call ob_check
 jc .bad
 cmp dword [eax+OB_REF],0xffffffff
 je .bad
 inc dword [eax+OB_REF]
 OB_OK
.bad:
 OB_BAD
; Last ref deletes only anonymous objects. Directory entries own a ref.
ob_dereference:
 OB_ENTER
 call ob_check
 jc .bad
 mov ecx,[eax+OB_REF]
 test ecx,ecx
 jz .bad
 cmp ecx,1
 jne .dec
 cmp dword [eax+OB_PARENT],0
 jne .bad
 cmp dword [eax+OB_HANDLES],0
 jne .bad
 cmp eax,[ob_root]
 je .bad
 call kfree
 jc .bad
 mov dword [edi],0
 dec dword [ob_count]
 xor eax,eax
 OB_OK
.dec:
 dec dword [eax+OB_REF]
 xor eax,eax
 OB_OK
.bad:
 OB_BAD
align 4
ob_objects: times OB_MAX dd 0
ob_count: dd 0
ob_root: dd 0
