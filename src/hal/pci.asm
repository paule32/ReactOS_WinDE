%include "pci.inc"
; EAX = configuration address (bus:23..16, device:15..11,
; function:10..8, register:7..0). EAX result, CF on invalid input.
; Serialize CF8/CFC pair against maskable interrupts on one CPU.
pci_read32:
 test eax,0xff000003
 jnz .bad
 pushfd
 cli
 push edx
 push ebx
 mov ebx,eax
 mov dx,0xcf8
 in eax,dx
 push eax
 mov eax,ebx
 or eax,0x80000000
 out dx,eax
 mov dx,0xcfc
 in eax,dx
 mov ebx,eax
 pop eax
 mov dx,0xcf8
 out dx,eax
 mov eax,ebx
 pop ebx
 pop edx
 popfd
 clc
 ret
.bad: stc
 ret

pci_read16:
 test eax,1
 jnz pci_read32.bad
 push ecx
 mov ecx,eax
 and ecx,2
 shl ecx,3
 and eax,0xfffffffc
 call pci_read32
 jc .done
 shr eax,cl
 and eax,0xffff
 clc
.done:
 pop ecx
 ret

pci_read8:
 push ecx
 mov ecx,eax
 and ecx,3
 shl ecx,3
 and eax,0xfffffffc
 call pci_read32
 jc .done
 shr eax,cl
 and eax,0xff
 clc
.done:
 pop ecx
 ret
; Probe mechanism 1 address register, restore original value.
pci_probe:
 pushfd
 cli
 push edx
 push ebx
 mov dx,0xcf8
 in eax,dx
 mov ebx,eax
 mov eax,0x80000000
 out dx,eax
 in eax,dx
 xchg eax,ebx
 out dx,eax
 cmp ebx,0x80000000
 sete al
 movzx eax,al
 pop ebx
 pop edx
 popfd
 ret
; Inventory: BDF address, vendor/device, class/revision, header, IRQ.
; Scan all buses; do not touch BARs or configuration data.
pci_scan:
 pushad
 mov dword [pci_count],0
 mov dword [pci_overflow],0
 call pci_probe
 test eax,eax
 jz .done
 xor ebx,ebx
.next:
 mov eax,ebx
 call pci_read32
 cmp ax,0xffff
 je .absent
 cmp ax,0
 je .absent
 mov ecx,[pci_count]
 cmp ecx,PCI_MAX
 jae .overflow
 imul edi,ecx,PCI_RECORD_SIZE
 add edi,pci_devices
 mov [edi],ebx
 mov [edi+4],eax
 lea eax,[ebx+8]
 call pci_read32
 mov [edi+8],eax
 lea eax,[ebx+12]
 call pci_read32
 mov [edi+12],eax
 lea eax,[ebx+0x3c]
 call pci_read32
 mov [edi+16],eax
 inc dword [pci_count]
 jmp .check_function
.overflow:
 inc dword [pci_overflow]
.check_function:
 ; Only probe functions 1..7 if function zero is multifunction.
 test ebx,0x700
 jnz .advance
 lea eax,[ebx+0x0e]
 call pci_read8
 test al,0x80
 jnz .advance
 jmp .next_device
.absent:
 test ebx,0x700
 jnz .advance
.next_device:
 or ebx,0x700
.advance:
 add ebx,0x100
 cmp ebx,0x1000000
 jb .next
.done:
 popad
 ret
; EAX = vendor/device DWORD as read from offset zero.
; EAX = BDF address on success, CF if absent from inventory.
pci_find_device:
 push ecx
 push edi
 mov ecx,[pci_count]
 mov edi,pci_devices
.loop:
 test ecx,ecx
 jz .missing
 cmp eax,[edi+4]
 je .found
 add edi,PCI_RECORD_SIZE
 dec ecx
 jmp .loop
.found:
 mov eax,[edi]
 clc
 jmp .end
.missing:
 stc
.end:
 pop edi
 pop ecx
 ret
align 4
pci_count dd 0
pci_overflow dd 0
pci_devices: times PCI_MAX*PCI_RECORD_SIZE db 0
