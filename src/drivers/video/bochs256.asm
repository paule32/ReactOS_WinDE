; Read-only Bochs VBE probe, only for matching PCI adapter.
; EAX = raw BAR0, EDX = DISPI ID, CF on failure.
; No mode changes, no mapping, preserve BIOS framebuffer.
bochs256_probe:
 push ebx
 push ecx
 push esi
 pushfd
 cli
 xor eax,eax
 call video255_get_adapter
 jc .bad
 mov ecx,[video255_count]
 mov esi,eax
.next:
 cmp dword [esi+4],0x11111234
 je .found
 add esi,VIDEO255_SIZE
 loop .next
 jmp .bad
.found:
 mov ebx,[esi+16]
 test ebx,7
 jnz .bad
 and ebx,0xfffffff0
 jz .bad
 mov dx,0x1ce
 in ax,dx
 push eax
 xor ax,ax
 out dx,ax
 inc dx
 in ax,dx
 movzx ecx,ax
 dec dx
 pop eax
 out dx,ax
 cmp ecx,0xb0c0
 jb .bad
 cmp ecx,0xb0c5
 ja .bad
 mov [bochs256_base],ebx
 mov [bochs256_id],ecx
 mov eax,ebx
 mov edx,ecx
 popfd
 pop esi
 pop ecx
 pop ebx
 clc
 ret
.bad:
 popfd
 pop esi
 pop ecx
 pop ebx
 xor eax,eax
 xor edx,edx
 stc
 ret
align 4
bochs256_base dd 0
bochs256_id dd 0
