; Class-based candidates only: never bind or reconfigure physical PCI devices.
; EAX PCI class/revision DWORD -> EAX candidate kind.
pnp_match_driver:
 shr eax,24
 cmp eax,1
 je .storage
 cmp eax,2
 je .network
 cmp eax,3
 je .display
 cmp eax,6
 je .bridge
 xor eax,eax
 ret
.storage: mov eax,PN_STORAGE
 ret
.network: mov eax,PN_NETWORK
 ret
.display: mov eax,PN_DISPLAY
 ret
.bridge: mov eax,PN_BRIDGE
 ret
