; EAX virtual node index, EDX requested logical power state.
; No ACPI or PCI PM register writes. D0/D3 only for started fixture.
power_set_state:
 OB_ENTER
 call pnp_virtual_node
 jc .bad
 cmp dword [eax+PN_STATE],PN_STARTED
 jne .bad
 cmp edx,PN_D0
 je .set
 cmp edx,PN_D3
 jne .bad
.set:
 mov [eax+PN_POWER],edx
 xor eax,eax
 OB_OK
.bad: OB_BAD
