%include "pnp.inc"
; One-time boot enumeration. Physical devices remain read-only candidates.
pnp_init:
 pushad
 cld
 mov edi,PN_TABLE
 xor eax,eax
 mov ecx,PN_MAX*PN_SIZE/4
 rep stosd
 mov dword [PN_TABLE+PN_STATE],PN_ROOT
 mov dword [PN_TABLE+PN_PARENT],-1
 mov dword [PN_TABLE+PN_NAME],'ROOT'
 mov dword [pnp_count],1
 mov esi,pci_devices
 mov ecx,[pci_count]
 cmp ecx,PCI_MAX
 ja .bad
 test ecx,ecx
 jz .virtual
.next:
 mov eax,[pnp_count]
 shl eax,6
 add eax,PN_TABLE
 mov ebp,eax
 mov edx,[esi+PCI_BDF]
 mov [eax+PN_BDF],edx
 mov edx,[esi+PCI_IDS]
 mov [eax+PN_IDS],edx
 mov edx,[esi+PCI_CLASS_REV]
 mov [eax+PN_CLASS],edx
 mov dword [eax+PN_STATE],PN_PRESENT
 mov dword [eax+PN_POWER],-1 ; unknown, not hardware D3
 call pnp_hardwareid
 mov eax,[ebp+PN_CLASS]
 call pnp_match_driver
 mov [ebp+PN_MATCH],eax
 inc dword [pnp_count]
 add esi,PCI_RECORD_SIZE
 loop .next
.virtual:
 mov eax,[pnp_count]
 mov [pnp_virtual],eax
 shl eax,6
 add eax,PN_TABLE
 mov dword [eax+PN_BDF],-1
 mov dword [eax+PN_STATE],PN_PRESENT
 mov dword [eax+PN_POWER],PN_D3
 mov dword [eax+PN_MATCH],PN_DEMO
 mov edi,eax
 add edi,PN_NAME
 mov esi,pnp_demo_id
 mov ecx,pnp_demo_id_end-pnp_demo_id
 rep movsb
 inc dword [pnp_count]
 popad
 clc
 ret
.bad:
 popad
 stc
 ret
; Only virtual fixture supports state changes. Public routines preserve other GPRs.
pnp_virtual_node:
 cmp eax,[pnp_virtual]
 jne .bad
 jmp pnp_get_node
.bad: stc
 ret

pnp_start_device:
 OB_ENTER
 call pnp_virtual_node
 jc .bad
 cmp dword [eax+PN_STATE],PN_PRESENT
 je .start
 cmp dword [eax+PN_STATE],PN_STOPPED
 jne .bad
.start:
 mov dword [eax+PN_STATE],PN_STARTED
 mov dword [eax+PN_POWER],PN_D0
 xor eax,eax
 OB_OK
.bad: OB_BAD

pnp_stop_device:
 OB_ENTER
 call pnp_virtual_node
 jc .bad
 cmp dword [eax+PN_STATE],PN_STARTED
 jne .bad
 mov dword [eax+PN_STATE],PN_STOPPED
 mov dword [eax+PN_POWER],PN_D3
 xor eax,eax
 OB_OK
.bad: OB_BAD

pnp_remove_device:
 OB_ENTER
 call pnp_virtual_node
 jc .bad
 cmp dword [eax+PN_STATE],PN_STOPPED
 jne .bad
 mov dword [eax+PN_STATE],PN_REMOVED
 xor eax,eax
 OB_OK
.bad: OB_BAD
align 4
pnp_count dd 0
pnp_virtual dd -1
pnp_demo_id db 'ROOT',92,'REDEDEMO',0

pnp_demo_id_end:
pnp_count_msg db 'PnP nodes (hex): ',0
