; Bootstrap address space. Identity map 0..256 MiB except page zero.
; Mapping physical holes does not authorize access or allocation.
vmm_init:
 call alloc_page
 jc .bad
 mov [page_directory],eax
 mov edi,eax
 xor eax,eax
 mov ecx,1024
 rep stosd
 mov eax,4096
.identity:
 mov edx,eax
 call map_page
 jc .bad
 add eax,4096
 cmp eax,LIMIT
 jb .identity
 ; Explicitly identity map the complete VESA framebuffer above LIMIT.
 cmp dword [BI+BI_VIDEO],1
 jne .enable
 mov ebx,[BI+BI_FB]
 cmp ebx,4096
 jb .bad
 mov edx,[BI+BI_PITCH]
 imul edx,600
 test edx,edx
 jz .bad
 dec edx
 add edx,ebx
 jc .bad
 and ebx,0xfffff000
 and edx,0xfffff000
 cmp ebx,LIMIT
 jae .fb_start
 mov ebx,LIMIT
.fb_start:
 cmp ebx,edx
 ja .enable
.fb:
 mov eax,ebx
 push edx
 mov edx,eax
 call map_page
 pop edx
 jc .bad
 cmp ebx,edx
 je .enable
 add ebx,4096
 jmp .fb
.enable:
 mov eax,[page_directory]
 mov cr3,eax
 mov eax,cr0
 or eax,0x80000000
 mov cr0,eax
 jmp short .active
.active:
 clc
 ret
.bad:
 stc
 ret

vmm_selftest:
 call alloc_page
 jc vmm_test_bad
 mov [vmm_test_page],eax
 mov edx,eax
 mov eax,VMM_ALIAS
 call map_page
 jc vmm_test_bad
 mov dword [VMM_ALIAS],0x51a5cafe
 mov ebx,[vmm_test_page]
 cmp dword [ebx],0x51a5cafe
 jne vmm_test_bad
 mov dword [ebx],0xabcdef12
 cmp dword [VMM_ALIAS],0xabcdef12
 jne vmm_test_bad
 mov eax,VMM_ALIAS
 call unmap_page
 jc vmm_test_bad
 cmp edx,[vmm_test_page]
 jne vmm_test_bad
 mov eax,edx
 call free_page
 jc vmm_test_bad
 ; Real not-present read; handler resumes only the exact test instruction.
 mov byte [pf_seen],0
 mov byte [pf_armed],1

pf_probe:
 mov eax,[VMM_ALIAS]

pf_resume:
 mov byte [pf_armed],0
 cmp byte [pf_seen],1
 jne vmm_test_bad
 mov esi,vmm_ok
 call debug_string
 clc
 ret

vmm_test_bad:
 stc
 ret
vmm_test_page dd 0
vmm_ok db 'VMM SELFTEST OK',10,0
