; EAX = BDF (register bits zero), ECX = BAR index.
; EAX raw BAR value. No sizing writes, no address assignment.
; Type 0 has six BARs, type 1 has two. Reject other header types.
pci_get_bar:
 test eax,0xff0000ff
 jnz .bad
 push ebx
 mov ebx,eax
 add eax,0x0e
 call pci_read8
 jc .fail
 and eax,0x7f
 cmp eax,0
 je .six
 cmp eax,1
 jne .fail
 cmp ecx,2
 jae .fail
 jmp .read
.six:
 cmp ecx,6
 jae .fail
.read:
 lea eax,[ebx+ecx*4+0x10]
 call pci_read32
 pop ebx
 ret
.fail:
 pop ebx
.bad:
 stc
 ret

; Bootstrap HalGetBusData(BusDataType, BusNumber, SlotNumber, Buffer, Length).
; PCIConfiguration=4, conventional PCI configuration bytes 0..255.
; Returns byte count, zero for absent/unsupported. No ABI completeness claim.
HalGetBusData:
 push ebp
 mov ebp,esp
 push ebx
 push esi
 push edi
 cmp dword [ebp+8],4
 jne .bad
 mov eax,[ebp+12]
 cmp eax,255
 ja .bad
 shl eax,16
 mov edx,[ebp+16]
 cmp edx,255
 ja .bad
 mov ebx,edx
 and ebx,31
 shl ebx,11
 and edx,0xe0
 shl edx,3
 or ebx,edx
 or ebx,eax
 mov edi,[ebp+20]
 test edi,edi
 jz .bad
 mov esi,[ebp+24]
 test esi,esi
 jz .bad
 cmp esi,256
 jbe .len
 mov esi,256
.len:
 call pci_probe
 test eax,eax
 jz .bad
 mov eax,ebx
 call pci_read32
 cmp ax,0xffff
 je .bad
 test ax,ax
 jz .bad
 xor ecx,ecx
.next:
 lea eax,[ebx+ecx]
 call pci_read8
 jc .bad
 mov [edi+ecx],al
 inc ecx
 cmp ecx,esi
 jb .next
 mov eax,ecx
 jmp .done
.bad:
 xor eax,eax
.done:
 pop edi
 pop esi
 pop ebx
 pop ebp
 ret 20
