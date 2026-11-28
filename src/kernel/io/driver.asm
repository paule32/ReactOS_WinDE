; ESI component name, EDX dispatch callback -> owned manager driver pointer.
io_create_driver:
 IO_ENTER
 test edx,edx
 jz .bad
 mov ebp,edx
 mov edi,io_drivers
 mov ecx,IO_MAX
 mov edx,D_SIZE
 call io_slot
 jc .bad
 mov eax,OB_DRIVER
 call ob_create
 jc .bad
 mov ebx,eax
 push esi
 mov esi,io_driver_path
 call ob_lookup_name
 pop esi
 jc .drop
 mov edx,eax
 mov eax,ebx
 call ob_link
 pushfd
 mov eax,edx
 call ob_dereference
 popfd
 jc .drop
 mov [edi+D_OBJ],ebx
 mov [edi+D_DISPATCH],ebp
 mov eax,ebx
 IO_OK
.drop:
 mov eax,ebx
 call ob_dereference
.bad:
 IO_BAD
; EAX driver; reject while devices exist or callback active.
io_delete_driver:
 IO_ENTER
 cmp dword [io_busy],0
 jne .bad
 mov ebx,eax
 mov edi,io_drivers
 mov ecx,IO_MAX
 mov edx,D_SIZE
 call io_find
 jc .bad
 mov esi,io_devices
 mov ecx,IO_MAX
.scan:
 cmp [esi+V_DRIVER],ebx
 je .bad
 add esi,V_SIZE
 loop .scan
 mov eax,ebx
 call ob_unlink
 jc .bad
 mov eax,ebx
 call ob_dereference
 jc .bad
 mov dword [edi+D_OBJ],0
 mov dword [edi+D_DISPATCH],0
 xor eax,eax
 IO_OK
.bad:
 IO_BAD
io_driver_path db 92,'Driver',0
