%include "pe32.inc"
; Single loaded image, trusted modules only. ESI=file, ECX=length.
; All routines return CF on failure; registers volatile unless noted.
pe_validate:
 cmp dword [pe_base],0
 jne pe_bad
 mov [pe_file],esi
 mov [pe_length],ecx
 cmp ecx,64
 jb pe_bad
 cmp ecx,PE_MAX_FILE
 ja pe_bad
 cmp word [esi],0x5a4d
 jne pe_bad
 mov eax,[esi+0x3c]
 cmp eax,64
 jb pe_bad
 sub ecx,248
 jc pe_bad
 cmp eax,ecx
 ja pe_bad
 lea ebx,[esi+eax]
 cmp dword [ebx],0x4550
 jne pe_bad
 cmp word [ebx+4],0x14c
 jne pe_bad
 movzx ecx,word [ebx+6]
 test ecx,ecx
 jz pe_bad
 cmp ecx,PE_MAX_SECTIONS
 ja pe_bad
 mov [pe_count],ecx
 test word [ebx+22],2
 jz pe_bad
 cmp word [ebx+20],224
 jne pe_bad
 lea edi,[ebx+24]
 mov [pe_opt],edi
 cmp word [edi],0x10b
 jne pe_bad
 ; Packed PE transport requires the newer C PE mapper. Never execute packets.
 cmp dword [edi+52],0x39393250
 je pe_bad
 cmp dword [edi+52],0x31363350
 je pe_bad
 cmp dword [edi+32],4096
 jne pe_bad
 cmp dword [edi+36],512
 jne pe_bad
 cmp dword [edi+92],16
 jne pe_bad
 mov eax,[edi+56]
 test eax,4095
 jnz pe_bad
 cmp eax,8192
 jb pe_bad
 cmp eax,PE_MAX_IMAGE
 ja pe_bad
 mov [pe_size],eax
 mov eax,[edi+60]
 test eax,511
 jnz pe_bad
 cmp eax,4096
 ja pe_bad
 cmp eax,[pe_length]
 ja pe_bad
 mov [pe_headers],eax
 lea ebx,[edi+224]
 mov [pe_sections],ebx
 sub ebx,esi
 imul ecx,40
 add ebx,ecx
 cmp ebx,eax
 ja pe_bad
 mov eax,[edi+16]
 mov [pe_entry_rva],eax
 cmp eax,[pe_size]
 jae pe_bad
 mov eax,[edi+28]
 test eax,0xffff
 jnz pe_bad
 mov [pe_preferred],eax
 ; Reject unsupported data directories (TLS, delay imports, etc.).
 xor ecx,ecx
.dirs:
 mov eax,[edi+96+ecx*8]
 mov edx,[edi+100+ecx*8]
 test eax,eax
 jnz .present
 test edx,edx
 jnz pe_bad
 jmp .nextdir
.present:
 test edx,edx
 jz pe_bad
 cmp ecx,0
 je .range
 cmp ecx,1
 je .range
 cmp ecx,5
 je .range
 cmp ecx,12
 jne pe_bad
.range:
 cmp eax,4096
 jb pe_bad
 add eax,edx
 jc pe_bad
 cmp eax,[pe_size]
 ja pe_bad
.nextdir:
 inc ecx
 cmp ecx,16
 jb .dirs
 mov esi,[pe_sections]
 mov ecx,[pe_count]
 mov ebp,4096
 mov byte [pe_exec],0
.section:
 mov eax,[esi+12]
 test eax,4095
 jnz pe_bad
 cmp eax,ebp
 jb pe_bad
 mov edx,[esi+8]
 cmp edx,[esi+16]
 jae .span
 mov edx,[esi+16]
.span:
 test edx,edx
 jz pe_bad
 add edx,eax
 jc pe_bad
 cmp edx,[pe_size]
 ja pe_bad
 mov ebp,edx
 mov ebx,[pe_entry_rva]
 cmp ebx,eax
 jb .raw
 cmp ebx,edx
 jae .raw
 test dword [esi+36],0x20000000
 jz pe_bad
 sub ebx,eax
 cmp ebx,[esi+16]
 jae pe_bad
 mov byte [pe_exec],1
.raw:
 mov eax,[esi+16]
 test eax,eax
 jz .advance
 test eax,511
 jnz pe_bad
 mov edx,[esi+20]
 test edx,511
 jnz pe_bad
 cmp edx,[pe_headers]
 jb pe_bad
 add eax,edx
 jc pe_bad
 cmp eax,[pe_length]
 ja pe_bad
.advance:
 add esi,40
 dec ecx
 jnz .section
 cmp byte [pe_exec],1
 jne pe_bad
 clc
 ret

pe_bad:
 stc
 ret

pe_load:
 cmp dword [pe_base],0
 jne pe_bad
 call pe_validate
 jc pe_bad
 mov eax,[pe_size]
 add eax,4095
 call kmalloc
 jc pe_bad
 mov [pe_allocation],eax
 add eax,4095
 and eax,0xfffff000
 mov [pe_base],eax
 mov edi,eax
 xor eax,eax
 mov ecx,[pe_size]
 cld
 rep stosb
 call pe_map_sections
 call pe_relocate
 jc .cleanup
 call pe_resolve_imports
 jc .cleanup
 jmp pe_get_entrypoint
.cleanup:
 call pe_unload
 stc
 ret

pe_get_entrypoint:
 cmp dword [pe_base],0
 je pe_bad
 mov eax,[pe_entry_rva]
 add eax,[pe_base]
 clc
 ret

pe_unload:
 mov eax,[pe_allocation]
 call kfree
 jc pe_bad
 mov dword [pe_base],0
 mov dword [pe_allocation],0
 clc
 ret
; EAX RVA, ECX size -> EAX mapped pointer or CF. No wrap.
pe_range:
 cmp eax,[pe_size]
 jae pe_bad
 push edx
 mov edx,[pe_size]
 sub edx,eax
 cmp ecx,edx
 pop edx
 ja pe_bad
 add eax,[pe_base]
 clc
 ret
; EAX RVA, ESI expected ASCIIZ -> compare exact bounded string.
pe_name:
 cld
 push ecx
 push edi
 push esi
 mov ecx,[pe_size]
 sub ecx,eax
 jbe .bad
 add eax,[pe_base]
 mov edi,eax
.next:
 lodsb
 scasb
 jne .bad
 test al,al
 jz .ok
 loop .next
.bad:
 pop esi
 pop edi
 pop ecx
 stc
 ret
.ok:
 pop esi
 pop edi
 pop ecx
 clc
 ret
align 4
pe_base dd 0
pe_allocation dd 0
pe_file dd 0
pe_length dd 0
pe_opt dd 0
pe_size dd 0
pe_headers dd 0
pe_count dd 0
pe_sections dd 0
pe_preferred dd 0
pe_entry_rva dd 0
pe_exec db 0
