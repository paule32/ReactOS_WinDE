; Virtual lifecycle invokes the actual Stage 14 SYS fixture while started.
; The fixture registers and removes its own I/O objects within wdm_selftest.
pnp_selftest:
 call pnp_init
 jc .bad
 mov eax,[pci_count]
 add eax,2
 cmp eax,[pnp_count]
 jne .bad
 mov ebx,1
.scan:
 cmp ebx,[pnp_virtual]
 jae .virtual
 mov eax,ebx
 call pnp_get_node
 jc .bad
 mov edi,eax
 mov esi,ebx
 dec esi
 imul esi,PCI_RECORD_SIZE
 add esi,pci_devices
 mov eax,[esi+PCI_BDF]
 cmp eax,[edi+PN_BDF]
 jne .bad
 mov eax,[esi+PCI_IDS]
 cmp eax,[edi+PN_IDS]
 jne .bad
 cmp dword [edi+PN_NAME],0x5c494350
 jne .bad
 mov eax,ebx
 call pnp_start_device
 jnc .bad
 inc ebx
 jmp .scan
.virtual:
 mov eax,[pnp_virtual]
 call pnp_start_device
 jc .bad
 mov eax,[pnp_virtual]
 call pnp_start_device
 jnc .bad
 mov eax,[pnp_virtual]
 mov edx,PN_D3
 call power_set_state
 jc .bad
 mov eax,[pnp_virtual]
 call pnp_run_fixture
 jnc .bad
 mov eax,[pnp_virtual]
 mov edx,PN_D0
 call power_set_state
 jc .bad
 mov eax,[pnp_virtual]
 call pnp_run_fixture
 jc .bad
 mov eax,[pnp_virtual]
 call pnp_remove_device
 jnc .bad
 mov eax,[pnp_virtual]
 call pnp_stop_device
 jc .bad
 mov eax,[pnp_virtual]
 call pnp_run_fixture
 jnc .bad
 mov eax,[pnp_virtual]
 call pnp_start_device
 jc .bad
 mov eax,[pnp_virtual]
 call pnp_stop_device
 jc .bad
 mov eax,[pnp_virtual]
 call pnp_remove_device
 jc .bad
 mov eax,[pnp_virtual]
 call pnp_start_device
 jnc .bad
 mov eax,[pnp_virtual]
 call pnp_get_node
 jc .bad
 cmp dword [eax+PN_STATE],PN_REMOVED
 jne .bad
 cmp dword [eax+PN_POWER],PN_D3
 jne .bad
 mov esi,pnp_ok
 call debug_string
 clc
 ret
.bad:
 mov esi,pnp_error
 call debug_string
 stc
 ret
; Boot-only synchronous fixture; no persistent device binding.
pnp_run_fixture:
 call pnp_virtual_node
 jc .bad
 cmp dword [eax+PN_STATE],PN_STARTED
 jne .bad
 cmp dword [eax+PN_POWER],PN_D0
 jne .bad
 cmp dword [eax+PN_MATCH],PN_DEMO
 jne .bad
 jmp wdm_selftest
.bad:
 stc
 ret
pnp_ok db 'PNP SELFTEST OK',10,0
pnp_error db 'PNP SELFTEST ERROR',10,0
