; IA-32 non-PAE, 4 KiB pages, supervisor RW, single address space.
; All paging structures are PMM-owned and identity reachable.
; Caller must serialize changes; no page-table reclamation yet.
PG_PRESENT equ 1
PG_WRITE equ 2
PG_FLAGS equ PG_PRESENT | PG_WRITE
VMM_ALIAS equ 0x40000000

; EAX = virtual address, EDX = physical address; CF on failure.
; Preserves all GPRs. Does not overwrite an existing mapping.
map_page:
 push ecx
 xor ecx,ecx
 call map_page_flags270
 pop ecx
 ret

; ECX = 0 or PCD|PWT (0x18); other flags rejected.
map_page_flags270:
 pushad
 test ecx,0xffffffe7
 jnz .bad
 test edx,4095
 jnz .bad
 or edx,ecx
 test eax,4095
 jnz .bad
 mov ebx,eax
 mov ebp,edx
 mov ecx,eax
 shr ecx,22
 mov esi,[page_directory]
 lea esi,[esi+ecx*4]
 test dword [esi],PG_PRESENT
 jnz .existing
 call alloc_page
 jc .bad
 mov edi,eax
 push eax
 xor eax,eax
 mov ecx,1024
 rep stosd
 pop eax
 or eax,PG_FLAGS
 mov [esi],eax
 jmp .table
.existing:
 test dword [esi],0x80
 jnz .bad
.table:
 mov edi,[esi]
 and edi,0xfffff000
 mov ecx,ebx
 shr ecx,12
 and ecx,1023
 lea edi,[edi+ecx*4]
 test dword [edi],PG_PRESENT
 jnz .bad
 or ebp,PG_FLAGS
 mov [edi],ebp
 call paging_flush
 popad
 clc
 ret
.bad:
 popad
 stc
 ret

; EAX = aligned virtual address; CF on absent mapping.
; EDX = physical page on success. Never frees physical memory.
; Identity range and framebuffer must remain mapped by caller.
unmap_page:
 push eax
 push ecx
 push edi
 test eax,4095
 jnz .bad
 mov ecx,eax
 shr ecx,22
 mov edi,[page_directory]
 mov edi,[edi+ecx*4]
 test edi,PG_PRESENT
 jz .bad
 and edi,0xfffff000
 shr eax,12
 and eax,1023
 lea edi,[edi+eax*4]
 mov edx,[edi]
 test edx,PG_PRESENT
 jz .bad
 and edx,0xfffff000
 mov dword [edi],0
 call paging_flush
 pop edi
 pop ecx
 pop eax
 clc
 ret
.bad:
 pop edi
 pop ecx
 pop eax
 stc
 ret

paging_flush:
 ; CR3 reload works on 80386 too (no INVLPG requirement).
 push eax
 mov eax,cr0
 test eax,0x80000000
 jz .done
 mov eax,cr3
 mov cr3,eax
.done:
 pop eax
 ret

page_directory dd 0
