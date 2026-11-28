; Physical page allocator, flat protected mode, interrupts disabled.
LIMIT equ 0x10000000
PAGES equ LIMIT/4096
%if STAGE >= 28
BITMAP equ 0x1c000
OWNED equ 0x1e000
%elif STAGE >= 23
BITMAP equ 0x1a000
OWNED equ 0x1c000
%elif STAGE >= 16
BITMAP equ 0x18000
OWNED equ 0x1a000
%elif STAGE >= 6
BITMAP equ 0x16000
OWNED equ 0x18000
%else
BITMAP equ 0x12000
OWNED equ 0x14000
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
 mov ecx,16
 mov eax,-1
 rep stosd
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
 mov eax,512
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
 cmp eax,0x200000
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
pmm_total dd 0
pmm_free dd 0
