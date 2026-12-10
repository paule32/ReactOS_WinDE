; Physical page allocator, flat protected mode, interrupts disabled.
LIMIT equ 0x10000000
PAGES equ LIMIT/4096
BITMAP equ PMM_BITMAP_BASE
OWNED equ PMM_OWNED_BASE
%if STAGE >= 30
PMM_FIRST equ NATIVE_BSS_END/4096
%else
PMM_FIRST equ 512
%endif
pmm_init:
 cmp dword [BI+BI_MAP],MAP
 jne .fail
 mov ecx,[BI+BI_COUNT]
 test ecx,ecx
 jz .fail
 cmp ecx,128
 ja .fail
 ; Verify the entire fixed bitmap range is usable and not reserved.
 mov esi,MAP
 xor ebp,ebp
.check:
 test dword [esi+20],1
 jz .skip
 cmp dword [esi+4],0
 jne .skip
 mov eax,[esi]
 cmp eax,OWNED+PAGES/8
 jae .skip
 mov edx,[esi+8]
 or edx,[esi+12]
 jz .skip
 mov edx,eax
 add edx,[esi+8]
 jc .high
 cmp dword [esi+12],0
 je .end
.high: mov edx,0xffffffff
.end:
 cmp edx,BITMAP
 jbe .skip
 cmp dword [esi+16],1
 jne .fail
 cmp eax,BITMAP
 ja .skip
 cmp edx,OWNED+PAGES/8
 jb .skip
 mov ebp,1
.skip:
 add esi,24
 loop .check
 test ebp,ebp
 jz .fail
 mov edi,BITMAP
 mov ecx,PAGES/32
 mov eax,-1
 rep stosd
 mov edi,OWNED
 mov ecx,PAGES/32
 xor eax,eax
 rep stosd
 mov ebp,1
 call map_pass
 xor ebp,ebp
 call map_pass
 mov edi,BITMAP
 xor eax,eax
.reserve_low:
 bts dword [BITMAP],eax
 inc eax
 cmp eax,PMM_FIRST
 jb .reserve_low
 ; Reserve framebuffer pages even if BIOS E820 marks them usable.
 cmp dword [BI+BI_VIDEO],1
 jne .count
 mov eax,[BI+BI_FB]
 cmp eax,LIMIT
 jae .count
 mov edx,[BI+BI_PITCH]
 imul edx,600
 add edx,eax
 jc .cap
 cmp edx,LIMIT
 jbe .range
.cap: mov edx,LIMIT
.range:
 shr eax,12
 add edx,4095
 shr edx,12
.reserve:
 cmp eax,edx
 jae .count
 bts dword [BITMAP],eax
 inc eax
 jmp .reserve
.count:
 xor eax,eax
 xor edx,edx
.next:
 bt dword [BITMAP],eax
 jc .used
 inc edx
.used:
 inc eax
 cmp eax,PAGES
 jb .next
 mov [pmm_total],edx
 mov [pmm_free],edx
 test edx,edx
 jz .fail
 clc
 ret
.fail: stc
 ret

map_pass:
 mov ecx,[BI+BI_COUNT]
 mov esi,MAP
.entry:
 push ecx
 test dword [esi+20],1
 jz .next
 cmp dword [esi+4],0
 jne .next
 mov eax,[esi]
 cmp eax,LIMIT
 jae .next
 mov edx,[esi+8]
 or edx,[esi+12]
 jz .next
 mov edx,eax
 add edx,[esi+8]
 jc .cap
 cmp dword [esi+12],0
 jne .cap
 cmp edx,LIMIT
 jbe .range
.cap: mov edx,LIMIT
.range:
 cmp dword [esi+16],1
 jne .reserved
 test ebp,ebp
 jz .next
 add eax,4095
 shr eax,12
 shr edx,12
 jmp .pages
.reserved:
 test ebp,ebp
 jnz .next
 shr eax,12
 add edx,4095
 shr edx,12
.pages:
 cmp eax,edx
 jae .next
 test ebp,ebp
 jz .set
 btr dword [BITMAP],eax
 jmp .advance
.set: bts dword [BITMAP],eax
.advance: inc eax
 jmp .pages
.next:
 add esi,24
 pop ecx
 dec ecx
 jnz .entry
 ret

alloc_page:
 mov eax,PMM_FIRST
.scan:
 cmp eax,PAGES
 jae .fail
 bts dword [BITMAP],eax
 jnc .found
 inc eax
 jmp .scan
.found:
 bts dword [OWNED],eax
 dec dword [pmm_free]
 shl eax,12
 clc
 ret
.fail: xor eax,eax
 stc
 ret

free_page:
 test eax,4095
 jnz .fail
 cmp eax,PMM_FIRST*4096
 jb .fail
 cmp eax,LIMIT
 jae .fail
 shr eax,12
 btr dword [OWNED],eax
 jnc .fail
 btr dword [BITMAP],eax
 inc dword [pmm_free]
 shl eax,12
 clc
 ret
.fail: stc
 ret
%if STAGE >= 30
; cdecl: allocate a contiguous physical run. Same bitmap/ownership as alloc_page.
; IRQs are masked throughout search and commit; no partial ownership on failure.
alloc_pages105:
 pushfd
 cli
 push ebx
 push esi
 push edi
 mov ebx,[esp+20]
 test ebx,ebx
 jz .bad
 cmp ebx,PAGES-PMM_FIRST
 ja .bad
 mov ecx,PMM_FIRST
 xor edx,edx
.scan:
 cmp ecx,PAGES
 jae .bad
 bt dword [BITMAP],ecx
 jc .used
 test edx,edx
 jnz .continue
 mov esi,ecx
.continue:
 inc edx
 cmp edx,ebx
 je .commit
 jmp .advance
.used:
 xor edx,edx
.advance:
 inc ecx
 jmp .scan
.commit:
 mov edi,esi
 mov ecx,ebx
.mark:
 bts dword [BITMAP],edi
 bts dword [OWNED],edi
 inc edi
 loop .mark
 sub [pmm_free],ebx
 mov eax,esi
 shl eax,12
 jmp .done
.bad:
 xor eax,eax
.done:
 pop edi
 pop esi
 pop ebx
 popfd
 ret
; cdecl: int free_pages105(base, count). Validate the whole run first.
free_pages105:
 pushfd
 cli
 push ebx
 push esi
 push edi
 mov esi,[esp+20]
 mov ebx,[esp+24]
 test ebx,ebx
 jz .bad
 test esi,4095
 jnz .bad
 shr esi,12
 cmp esi,PMM_FIRST
 jb .bad
 cmp esi,PAGES
 jae .bad
 mov eax,PAGES
 sub eax,esi
 cmp ebx,eax
 ja .bad
 mov edi,esi
 mov ecx,ebx
.check:
 bt dword [OWNED],edi
 jnc .bad
 inc edi
 loop .check
 mov edi,esi
 mov ecx,ebx
.clear:
 btr dword [OWNED],edi
 btr dword [BITMAP],edi
 inc edi
 loop .clear
 add [pmm_free],ebx
 xor eax,eax
 jmp .done
.bad:
 mov eax,-1
.done:
 pop edi
 pop esi
 pop ebx
 popfd
 ret
%endif
pmm_total dd 0
pmm_free dd 0
