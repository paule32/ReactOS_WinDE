; Stage 255: read-only PCI display discovery. Existing BIOS LFB remains owner.
%include "pci.inc"
VIDEO255_MAX equ PCI_MAX
VIDEO255_SIZE equ 40
VIDEO255_UNKNOWN equ 0
VIDEO255_BOCHS equ 1
VIDEO255_VMWARE equ 2
VIDEO255_VIRTIO equ 3
VIDEO255_CIRRUS equ 4
VIDEO255_QXL equ 5
; EAX = PCI IDs, EAX = candidate driver ID (not an active driver).
video255_match:
 cmp eax,0x11111234
 je .bochs
 cmp eax,0x040515ad
 je .vmware
 cmp eax,0x10501af4
 je .virtio
 cmp eax,0x00b81013
 je .cirrus
 cmp eax,0x01001b36
 je .qxl
 xor eax,eax
 ret
.bochs: mov eax,VIDEO255_BOCHS
 ret
.vmware: mov eax,VIDEO255_VMWARE
 ret
.virtio: mov eax,VIDEO255_VIRTIO
 ret
.cirrus: mov eax,VIDEO255_CIRRUS
 ret
.qxl: mov eax,VIDEO255_QXL
 ret
; Record: BDF, IDs, class/revision, candidate, six raw BARs.
; No sizing writes, no MMIO mapping, no device activation.
video255_scan:
 pushad
 mov dword [video255_count],0
 mov esi,pci_devices
 mov ebp,[pci_count]
 cmp ebp,PCI_MAX
 jbe .next
 mov ebp,PCI_MAX
.next:
 test ebp,ebp
 jz .done
 cmp byte [esi+PCI_CLASS_REV+3],3
 jne .advance
 imul edi,[video255_count],VIDEO255_SIZE
 add edi,video255_devices
 mov eax,[esi+PCI_BDF]
 mov [edi],eax
 mov eax,[esi+PCI_IDS]
 mov [edi+4],eax
 call video255_match
 mov [edi+12],eax
 mov eax,[esi+PCI_CLASS_REV]
 mov [edi+8],eax
 xor ecx,ecx
.bar:
 mov eax,[esi+PCI_BDF]
 call pci_get_bar
 jnc .store
 mov eax,0xffffffff
.store:
 mov [edi+16+ecx*4],eax
 inc ecx
 cmp ecx,6
 jb .bar
 inc dword [video255_count]
.advance:
 add esi,PCI_RECORD_SIZE
 dec ebp
 jmp .next
.done:
 mov esi,video255_scan_msg
 call debug_string
 popad
 ret
; EAX = adapter index; EAX = record pointer, CF on invalid index.
video255_get_adapter:
 cmp eax,[video255_count]
 jae .bad
 imul eax,VIDEO255_SIZE
 add eax,video255_devices
 clc
 ret
.bad: xor eax,eax
 stc
 ret
align 4
video255_count dd 0
video255_devices: times VIDEO255_MAX*VIDEO255_SIZE db 0
video255_scan_msg db 'VIDEO255 PCI DISPLAY SCAN COMPLETE',10,0
