ob_selftest:
 pushad
 call ob_init
 jc .bad
 mov esi,ob_test_dir
 call ob_lookup_name
 jc .bad
 mov ebp,eax
 mov eax,OB_EVENT
 call ob_create
 jc .bad
 mov ebx,eax
 mov edx,ebp
 mov esi,ob_test_name
 call ob_link
 jc .bad
 ; duplicate name rejected (different object)
 mov eax,OB_EVENT
 call ob_create
 jc .bad
 mov edi,eax
 call ob_link
 jnc .bad
 mov eax,edi
 call ob_dereference
 jc .bad
 ; nonempty parent cannot be unlinked
 mov eax,ebp
 call ob_unlink
 jnc .bad
 mov esi,ob_test_path
 call ob_open_name
 jc .bad
 mov esi,eax
 mov edx,OB_DEVICE
 call ob_reference_handle
 jnc .bad
 mov eax,esi
 mov edx,OB_EVENT
 call ob_reference_handle
 jc .bad
 cmp eax,ebx
 jne .bad
 call ob_dereference
 jc .bad
 mov eax,esi
 call ob_close
 jc .bad
 mov eax,esi
 call ob_close
 jnc .bad
 mov eax,ebx
 call ob_insert
 jc .bad
 cmp eax,esi
 je .bad
 mov edi,eax
 mov eax,esi
 xor edx,edx
 call ob_reference_handle
 jnc .bad
 mov eax,ebx
 call ob_unlink
 jc .bad
 mov esi,ob_test_path
 call ob_lookup_name
 jnc .bad
 mov eax,ebx
 call ob_dereference
 jc .bad
 mov eax,edi
 call ob_close
 jc .bad
 mov eax,ebp
 call ob_dereference
 jc .bad
 cmp dword [ob_count],5
 jne .bad
 call heap_validate
 jc .bad
 mov esi,ob_ok_msg
 call debug_string
 popad
 clc
 ret
.bad:
 mov esi,ob_bad_msg
 call debug_string
 popad
 stc
 ret
ob_test_dir db 92,'KernelObjects',0
ob_test_name db 'Stage11Test',0
ob_test_path db 92,'KernelObjects',92,'Stage11Test',0
ob_ok_msg db 'OB SELFTEST OK',10,0
ob_bad_msg db 'OB SELFTEST ERROR',10,0
