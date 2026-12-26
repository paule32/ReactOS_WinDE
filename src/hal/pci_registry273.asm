; EDX=physical base, ECX=bytes, EBX=nonzero owner. CF on failure.
; UP kernel: interrupt serialization. Reject RAM and existing physical aliases
; by walking the active non-PAE page tables. Caller validates PCI BAR ownership.
pci273_claim:
 pushfd
 cli
 pushad
 test ebx,ebx
 jz .bad
 test ecx,ecx
 jz .bad
 test edx,4095
 jnz .bad
 test ecx,4095
 jnz .bad
 cmp edx,LIMIT
 jb .bad
 mov ebp,edx
 add ebp,ecx
 jc .bad
 ; Reject all overlapping E820 entries (including reserved ranges),
 ; conservatively allowing only unlisted high MMIO space.
 cmp dword [BI+BI_MAP],MAP
 jne .bad
 mov edi,[BI+BI_COUNT]
 test edi,edi
 jz .bad
 cmp edi,128
 ja .bad
 mov esi,MAP
.e820:
 cmp dword [esi+4],0
 jne .nextmap
 mov eax,[esi]
 cmp eax,ebp
 jae .nextmap
 cmp dword [esi+12],0
 jne .bad
 add eax,[esi+8]
 jc .bad
 cmp eax,edx
 ja .bad
.nextmap:
 add esi,24
 dec edi
 jnz .e820
 ; Check existing physical mappings, including BIOS framebuffer aliases.
 mov esi,[page_directory]
 test esi,esi
 jz .bad
 xor edi,edi
.pde:
 mov eax,[esi+edi*4]
 test eax,1
 jz .nextpde
 test eax,0x80
 jnz .bad
 and eax,0xfffff000
 push esi
 push edi
 mov esi,eax
 xor edi,edi
.pte:
 mov eax,[esi+edi*4]
 test eax,1
 jz .nextpte
 and eax,0xfffff000
 cmp eax,edx
 jb .nextpte
 cmp eax,ebp
 jb .alias
.nextpte:
 inc edi
 cmp edi,1024
 jb .pte
 pop edi
 pop esi
.nextpde:
 inc edi
 cmp edi,1024
 jb .pde
 mov esi,pci273_ranges
 xor edi,edi
 mov eax,64
.scan:
 cmp dword [esi+4],0
 jne .used
 test edi,edi
 jnz .next
 mov edi,esi
 jmp .next
.used:
 cmp [esi],ebp
 jae .next
 push eax
 mov eax,[esi]
 add eax,[esi+4]
 cmp eax,edx
 pop eax
 ja .bad
.next:
 add esi,12
 dec eax
 jnz .scan
 test edi,edi
 jz .bad
 mov [edi],edx
 mov [edi+4],ecx
 mov [edi+8],ebx
 popad
 popfd
 clc
 ret
.alias:
 pop edi
 pop esi
.bad:
 popad
 popfd
 stc
 ret
; EDX=base, EBX=owner. Only call after all mappings removed.
pci273_release:
 pushfd
 cli
 pushad
 test ebx,ebx
 jz .bad
 mov esi,pci273_ranges
 mov ecx,64
.loop:
 cmp dword [esi+4],0
 je .next
 cmp [esi],edx
 jne .next
 cmp [esi+8],ebx
 jne .next
 mov dword [esi],0
 mov dword [esi+4],0
 mov dword [esi+8],0
 popad
 popfd
 clc
 ret
.next:
 add esi,12
 loop .loop
.bad:
 popad
 popfd
 stc
 ret
align 4
pci273_ranges: times 64*3 dd 0
