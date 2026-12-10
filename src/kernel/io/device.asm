; EAX registered driver, ESI component -> manager-owned device pointer.
io_create_device:
 IO_ENTER
 mov ebp,eax
 mov edi,io_drivers
 mov ecx,IO_MAX
 mov edx,D_SIZE
 call io_find
 jc .bad
 mov edi,io_devices
 mov ecx,IO_MAX
 mov edx,V_SIZE
 call io_slot
 jc .bad
 mov eax,OB_DEVICE
 call ob_create
 jc .bad
 mov ebx,eax
 push esi
 mov esi,io_device_path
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
 mov [edi+V_OBJ],ebx
 mov [edi+V_DRIVER],ebp
 mov eax,ebx
 IO_OK
.drop:
 mov eax,ebx
 call ob_dereference
.bad:
 IO_BAD

io_delete_device:
 IO_ENTER
 cmp dword [io_busy],0
 jne .bad
 mov ebx,eax
 mov edi,io_devices
 mov ecx,IO_MAX
 mov edx,V_SIZE
 call io_find
 jc .bad
 call ob_unlink
 jc .bad
 mov eax,ebx
 call ob_dereference
 jc .bad
 mov dword [edi+V_OBJ],0
 mov dword [edi+V_DRIVER],0
 xor eax,eax
 IO_OK
.bad:
 IO_BAD
io_device_path db 92,'Device',0
