heap_selftest:
 call heap_validate
 jc .bad
 mov eax,33
 call kmalloc
 jc .bad
 test eax,15
 jnz .bad
 mov ebx,eax
 mov dword [ebx],0x12345678
 mov eax,17
 mov ecx,3
 call kcalloc
 jc .bad
 mov ebp,eax
 cmp eax,ebx
 je .bad
 mov edi,eax
 mov ecx,51
 xor eax,eax
 repe scasb
 jne .bad
 mov eax,ebx
 inc eax
 call kfree
 jnc .bad
 mov eax,ebx
 mov ecx,128
 call krealloc
 jc .bad
 cmp dword [eax],0x12345678
 jne .bad
 mov ebx,eax
 mov ecx,16
 call krealloc
 jc .bad
 cmp eax,ebx
 jne .bad
 mov eax,ebp
 call kfree
 jc .bad
 mov eax,ebp
 call kfree
 jnc .bad
 mov eax,ebx
 call kfree
 jc .bad
 mov eax,0xffffffff
 mov ecx,2
 call kcalloc
 jnc .bad
 test eax,eax
 jnz .bad
 push dword 0x54736554
 push dword 64
 push dword 0
 call ExAllocatePoolWithTag
 jc .bad
 mov ebx,eax
 push dword 0
 push ebx
 call ExFreePoolWithTag
 jnc .bad
 push dword 0x54736554
 push ebx
 call ExFreePoolWithTag
 jc .bad
 mov eax,HEAP_SIZE-H_HEADER
 call kmalloc
 jc .bad
 mov ebx,eax
 mov eax,1
 call kmalloc
 jnc .bad
 mov eax,ebx
 mov ecx,HEAP_SIZE
 call krealloc
 jnc .bad
 mov eax,ebx
 call kfree
 jc .bad
 mov eax,heap_test_stats
 call heap_stats
 jc .bad
 cmp dword [heap_test_stats],HEAP_SIZE-H_HEADER
 jne .bad
 cmp dword [heap_test_stats+4],0
 jne .bad
 cmp dword [heap_test_stats+8],HEAP_SIZE-H_HEADER
 jne .bad
 cmp dword [heap_test_stats+12],1
 jne .bad
 mov esi,heap_ok
 call debug_string
 clc
 ret
.bad:
 stc
 ret
heap_ok db 'HEAP SELFTEST OK',10,0
heap_error db 'HEAP SELFTEST ERROR',10,0
align 4
heap_test_stats times 4 dd 0
