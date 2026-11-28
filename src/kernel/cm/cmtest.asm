cm_selftest:
 pushad
 call cm_init
 jc .bad
 mov eax,2
 mov esi,cm_system
 call cm_open_key
 jc .bad
 cmp eax,4
 jne .bad
 mov eax,7
 mov esi,cm_services
 call cm_open_key
 jc .bad
 cmp eax,8
 jne .bad
 mov esi,cm_testkey
 call cm_create_key
 jc .bad
 mov ebp,eax
 mov eax,8
 mov esi,cm_testkey_lower
 call cm_open_key
 jc .bad
 cmp eax,ebp
 jne .bad
 mov eax,8
 call cm_delete_key
 jnc .bad
 mov eax,8
 xor ecx,ecx
 call cm_enum_key
 jc .bad
 cmp eax,ebp
 jne .bad
 mov eax,ebp
 mov esi,cm_testvalue
 mov edx,CM_DWORD
 mov ecx,4
 mov edi,cm_testdata
 call cm_set_value
 jc .bad
 mov eax,ebp
 mov edi,cm_testout
 mov ecx,11
 call cm_query_value
 jnc .bad
 mov eax,ebp
 mov ecx,12
 call cm_query_value
 jc .bad
 cmp eax,12
 jne .bad
 cmp dword [cm_testout],CM_DWORD
 jne .bad
 cmp dword [cm_testout+4],4
 jne .bad
 cmp dword [cm_testout+8],0x12345678
 jne .bad
 mov eax,ebp
 xor ecx,ecx
 mov edi,cm_testout
 call cm_enum_value
 jc .bad
 cmp dword [cm_testout],'Test'
 jne .bad
 mov eax,ebp
 call cm_delete_key
 jnc .bad
 mov eax,ebp
 call cm_delete_value
 jc .bad
 mov eax,ebp
 mov edx,CM_SZ
 mov ecx,4
 mov edi,cm_testdata
 call cm_set_value
 jnc .bad
 mov eax,ebp
 mov edx,CM_SZ
 mov ecx,3
 mov edi,cm_teststr
 call cm_set_value
 jc .bad
 mov eax,ebp
 mov edx,CM_MULTI_SZ
 mov ecx,5
 mov edi,cm_testmulti
 call cm_set_value
 jc .bad
 mov eax,ebp
 mov edx,CM_BINARY
 mov ecx,4
 mov edi,cm_testdata
 call cm_set_value
 jc .bad
 mov eax,ebp
 mov edi,cm_testout
 mov ecx,72
 call cm_query_value
 jc .bad
 cmp dword [cm_testout],CM_BINARY
 jne .bad
 cmp dword [cm_testout+8],0x12345678
 jne .bad
 mov eax,ebp
 call cm_delete_value
 jc .bad
 mov eax,ebp
 call cm_delete_key
 jc .bad
 mov eax,ebp
 call cm_delete_key
 jnc .bad
 mov eax,8
 mov esi,cm_testkey
 call cm_open_key
 jnc .bad
 mov esi,cm_ok_msg
 call debug_string
 popad
 clc
 ret
.bad:
 mov esi,cm_bad_msg
 call debug_string
 popad
 stc
 ret
cm_testkey db 'Stage21',0
cm_testkey_lower db 'stage21',0
cm_testvalue db 'TestValue',0
cm_teststr db "OK",0
cm_testmulti db "A",0,"B",0,0
cm_testdata dd 0x12345678
cm_testout times 72 db 0
cm_ok_msg db 'CM SELFTEST OK',10,0
cm_bad_msg db 'CM SELFTEST ERROR',10,0
