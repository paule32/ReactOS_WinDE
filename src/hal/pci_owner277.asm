; UP-only exclusive PCI device ownership. EAX=BDF, EBX=owner (nonzero).
; All registers preserved, CF indicates failure. No implicit quiescence.
pci277_claim:
 pushfd
 cli
 pushad
 test eax,0xff0000ff
 jnz .bad
 test ebx,ebx
 jz .bad
 mov ebp,eax
 call pci_read32
 cmp ax,0xffff
 je .bad
 test ax,ax
 jz .bad
 mov esi,pci277_devices
 xor edi,edi
 mov ecx,64
.loop:
 cmp dword [esi+4],0
 jne .used
 test edi,edi
 jnz .next
 mov edi,esi
 jmp .next
.used:
 cmp [esi],ebp
 je .bad
.next:
 add esi,8
 loop .loop
 test edi,edi
 jz .bad
 mov [edi],ebp
 mov [edi+4],ebx
 popad
 popfd
 clc
 ret
.bad:
 popad
 popfd
 stc
 ret

pci277_check:
 pushfd
 cli
 pushad
 call pci277_find
 jc .bad
 popad
 popfd
 clc
 ret
.bad:
 popad
 popfd
 stc
 ret

pci277_release:
 pushfd
 cli
 pushad
 call pci277_find
 jc .bad
 mov dword [esi+4],0
 mov dword [esi],0
 popad
 popfd
 clc
 ret
.bad:
 popad
 popfd
 stc
 ret

; Internal: interrupts disabled, ESI=result, ECX clobbered.
pci277_find:
 test eax,0xff0000ff
 jnz .bad
 test ebx,ebx
 jz .bad
 mov esi,pci277_devices
 mov ecx,64
.loop:
 cmp [esi+4],ebx
 jne .next
 cmp [esi],eax
 je .ok
.next:
 add esi,8
 loop .loop
.bad:
 stc
 ret
.ok:
 clc
 ret
align 4
pci277_devices: times 128 dd 0
