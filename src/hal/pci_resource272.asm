; Explicit offline-only BAR sizing. Caller must own/quiesce device,
; stop DMA and ensure no active users. Never called by boot probe.
; EAX=BDF, ECX=BAR index (0..5), EBX=exclusive owner. EAX=original BAR, EDX=mask, CF error.
; Type-0, 32-bit memory BAR only. Restore command using 16-bit write
; (PCI status contains write-one-to-clear bits).
pci_size_bar272:
 test eax,0xff0000ff
 jnz .bad
 cmp ecx,5
 ja .bad
 pushfd
 cli
 call pci277_check
 jc .unowned
 push ebx
 push esi
 push edi
 push ebp
 mov ebx,eax
 mov esi,ecx
 call pci_read32
 cmp ax,0xffff
 je .fail
 test ax,ax
 jz .fail
 lea eax,[ebx+0x0e]
 call pci_read8
 test al,0x7f
 jnz .fail
 ; Walk preceding BARs to reject upper half of a 64-bit BAR.
 xor edi,edi
.walk:
 cmp edi,esi
 je .target
 lea eax,[ebx+edi*4+0x10]
 call pci_read32
 and eax,7
 cmp eax,4
 jne .single
 inc edi
 cmp edi,esi
 je .fail
.single:
 inc edi
 jmp .walk
.target:
 lea eax,[ebx+esi*4+0x10]
 call pci_read32
 test eax,7
 jnz .fail
 mov ebp,eax
 lea eax,[ebx+4]
 call pci_read16
 ; Refuse active bus master, caller must explicitly quiesce it.
 test eax,4
 jnz .fail
 mov edi,eax
 mov dx,0xcf8
 in eax,dx
 push eax
 lea eax,[ebx+4]
 or eax,0x80000000
 out dx,eax
 mov dx,0xcfc
 mov eax,edi
 and ax,0xfffc
 out dx,ax
 mov dx,0xcf8
 lea eax,[ebx+esi*4+0x10]
 or eax,0x80000000
 out dx,eax
 mov dx,0xcfc
 mov eax,0xffffffff
 out dx,eax
 in eax,dx
 mov esi,eax
 mov eax,ebp
 out dx,eax
 mov dx,0xcf8
 lea eax,[ebx+4]
 or eax,0x80000000
 out dx,eax
 mov dx,0xcfc
 mov eax,edi
 out dx,ax
 pop eax
 mov dx,0xcf8
 out dx,eax
 mov eax,ebp
 mov edx,esi
 pop ebp
 pop edi
 pop esi
 pop ebx
 popfd
 clc
 ret
.fail:
 pop ebp
 pop edi
 pop esi
 pop ebx
 popfd
 jmp .bad
.unowned:
 popfd
.bad:
 stc
 ret
