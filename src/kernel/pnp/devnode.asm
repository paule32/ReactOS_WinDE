; EAX index -> EAX record; CF for invalid index. Table is boot-owned.
pnp_get_node:
 cmp eax,[pnp_count]
 jae .bad
 shl eax,6
 add eax,PN_TABLE
 clc
 ret
.bad:
 xor eax,eax
 stc
 ret
; EAX raw value, EDI destination, ECX digits. Writes uppercase hexadecimal.
pnp_hex:
 push ebx
 push edx
 mov edx,eax
.loop:
 mov ebx,ecx
 dec ebx
 shl ebx,2
 push ecx
 mov ecx,ebx
 mov eax,edx
 shr eax,cl
 and eax,15
 mov al,[digits+eax]
 stosb
 pop ecx
 loop .loop
 pop edx
 pop ebx
 ret
; EAX record -> name PCI\\VEN_XXXX&DEV_XXXX (ASCII, no instance suffix).
pnp_hardwareid:
 pushad
 mov ebp,eax
 lea edi,[eax+PN_NAME]
 mov esi,pnp_ven
 mov ecx,8
 cld
 rep movsb
 movzx eax,word [ebp+PN_IDS]
 mov ecx,4
 call pnp_hex
 mov esi,pnp_dev
 mov ecx,5
 rep movsb
 movzx eax,word [ebp+PN_IDS+2]
 mov ecx,4
 call pnp_hex
 xor eax,eax
 stosb
 popad
 ret
pnp_ven db 'PCI',92,'VEN_'
pnp_dev db '&DEV_'
