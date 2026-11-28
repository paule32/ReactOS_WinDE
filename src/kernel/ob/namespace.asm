; ESI absolute ASCII path -> owned reference. No dot/alias normalization.
ob_lookup_name:
 OB_ENTER
 cld
 cmp byte [esi],92
 jne .bad
 inc esi
 mov ebx,[ob_root]
 test ebx,ebx
 jz .bad
 cmp byte [esi],0
 je .found
.component:
 cmp dword [ebx+OB_TYPE],OB_DIRECTORY
 jne .bad
 mov edi,ob_component
 xor ecx,ecx
.copy:
 lodsb
 test al,al
 jz .end
 cmp al,92
 je .end
 cmp ecx,OB_NAME_MAX
 jae .bad
 stosb
 inc ecx
 jmp .copy
.end:
 test ecx,ecx
 jz .bad
 mov byte [edi],0
 movzx edx,al
 push esi
 mov esi,ob_component
 mov eax,ebx
 call ob_lookup_component
 pop esi
 jc .bad
 mov ebx,eax
 test edx,edx
 jz .found
 jmp .component
.found:
 mov eax,ebx
 call ob_reference
 jc .bad
 OB_OK
.bad:
 OB_BAD
; ESI absolute path -> handle; release temporary reference.
ob_open_name:
 OB_ENTER
 call ob_lookup_name
 jc .bad
 mov ebx,eax
 call ob_insert
 pushfd
 push eax
 mov eax,ebx
 call ob_dereference
 pop eax
 popfd
 jc .bad
 OB_OK
.bad:
 OB_BAD
; Create permanent root and four boot directories.
ob_init:
 OB_ENTER
 cmp dword [ob_root],0
 jne .bad
 mov eax,OB_DIRECTORY
 call ob_create
 jc .bad
 mov [ob_root],eax
 mov ebp,ob_boot_names
.next:
 mov esi,[ebp]
 test esi,esi
 jz .ok
 mov eax,OB_DIRECTORY
 call ob_create
 jc .bad
 mov ebx,eax
 mov edx,[ob_root]
 call ob_link
 jc .bad
 mov eax,ebx
 call ob_dereference
 jc .bad
 add ebp,4
 jmp .next
.ok:
 xor eax,eax
 OB_OK
.bad:
 ; Boot treats initialization failure as fatal; no retry.
 OB_BAD
ob_component: times OB_NAME_MAX+1 db 0
ob_boot_names: dd ob_device_name,ob_driver_name,ob_dos_name,ob_kernel_name,0
ob_device_name db 'Device',0
ob_driver_name db 'Driver',0
ob_dos_name db 'DosDevices',0
ob_kernel_name db 'KernelObjects',0
