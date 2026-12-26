; Single kernel-only MMIO slot. Caller must verify PCI BAR ownership and
; exclude all physical aliases (including BIOS framebuffer) before calling.
; EDX physical page, ECX byte length (page aligned). EAX alias on success.
VIDEO270_MMIO equ 0x5b000000
VIDEO270_CAP equ 0x01000000
video270_map:
 pushfd
 cli
 cld
 pushad
 cmp dword [video270_bytes],0
 jne .bad
 test edx,4095
 jnz .bad
 cmp edx,LIMIT
 jb .bad
 test ecx,4095
 jnz .bad
 test ecx,ecx
 jz .bad
 cmp ecx,VIDEO270_CAP
 ja .bad
 mov eax,edx
 add eax,ecx
 jc .bad
 mov ebp,ecx
 mov eax,VIDEO270_MMIO
 xor esi,esi
.loop:
 mov ecx,0x18
 call map_page_flags270
 jc .rollback
 add esi,4096
 add eax,4096
 add edx,4096
 cmp esi,ebp
 jb .loop
 mov [video270_bytes],ebp
 popad
 popfd
 mov eax,VIDEO270_MMIO
 clc
 ret
.rollback:
 test esi,esi
 jz .bad
 sub esi,4096
 lea eax,[esi+VIDEO270_MMIO]
 call unmap_page
 jmp .rollback
.bad:
 popad
 popfd
 xor eax,eax
 stc
 ret
; Caller must stop hardware and all users before unmapping. Never free BAR pages.
video270_unmap:
 pushfd
 cli
 pushad
 mov esi,[video270_bytes]
.loop:
 test esi,esi
 jz .done
 sub esi,4096
 lea eax,[esi+VIDEO270_MMIO]
 call unmap_page
 jmp .loop
.done:
 mov dword [video270_bytes],0
 popad
 popfd
 ret
align 4
video270_bytes dd 0

; EDX=validated BAR physical base, ECX=page aligned length, EBX=owner.
; Caller must establish BAR containment and device quiescence first.
video273_claim_map:
 pushfd
 cli
 cmp dword [video273_owner],0
 jne .bad
 cmp dword [video270_bytes],0
 jne .bad
 cmp ecx,VIDEO270_CAP
 ja .bad
 call pci273_claim
 jc .bad
 call video270_map
 jc .rollback
 mov [video273_owner],ebx
 mov [video273_phys],edx
 popfd
 clc
 ret
.rollback:
 call pci273_release
.bad:
 popfd
 xor eax,eax
 stc
 ret
; EBX=owner. Caller must stop hardware and all FIFO users first.
video273_unmap_release:
 pushfd
 cli
 push edx
 test ebx,ebx
 jz .bad
 cmp ebx,[video273_owner]
 jne .bad
 call video270_unmap
 mov edx,[video273_phys]
 call pci273_release
 jc .bad
 mov dword [video273_owner],0
 mov dword [video273_phys],0
 pop edx
 popfd
 clc
 ret
.bad:
 pop edx
 popfd
 stc
 ret
align 4
video273_owner dd 0
video273_phys dd 0
