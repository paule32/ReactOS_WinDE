; Stage 6: single CPU, nonpaged virtual arena backed by PMM pages.
; All public routines preserve GPRs except EAX (result), CF signals failure.
; Heap operations serialize against maskable IRQs, preserving caller IF.
HEAP_BASE equ 0x50000000
HEAP_SIZE equ 0x10000
HEAP_END equ HEAP_BASE+HEAP_SIZE
H_SIZE equ 0
H_STATE equ 4
H_REQ equ 8
H_TAG equ 12
H_HEADER equ 16
H_FREE equ 0x46524545
H_USED equ 0x55534544

heap_init:
 pushad
 cmp byte [heap_ready],0
 jne .bad
 mov ebx,HEAP_BASE
.next:
 call alloc_page
 jc .rollback
 mov edx,eax
 mov eax,ebx
 call map_page
 jc .unmapped
 mov edi,ebx
 xor eax,eax
 mov ecx,1024
 rep stosd
 add ebx,4096
 cmp ebx,HEAP_END
 jb .next
 mov dword [HEAP_BASE+H_SIZE],HEAP_SIZE
 mov dword [HEAP_BASE+H_STATE],H_FREE
 mov byte [heap_ready],1
 popad
 clc
 ret
.unmapped:
 mov eax,edx
 call free_page
.rollback:
 cmp ebx,HEAP_BASE
 jbe .bad
 sub ebx,4096
 mov eax,ebx
 call unmap_page
 jc .bad
 mov eax,edx
 call free_page
 jc .bad
 jmp .rollback
.bad:
 popad
 stc
 ret

; Validate every header before trusting any size or next address.
; Caller holds IRQ exclusion (or is booting with IF=0).
heap_validate_locked:
 pushad
 cmp byte [heap_ready],1
 jne .bad
 mov esi,HEAP_BASE
 xor ebp,ebp
.next:
 mov ecx,[esi+H_SIZE]
 cmp ecx,32
 jb .bad
 test ecx,15
 jnz .bad
 mov edx,HEAP_END
 sub edx,esi
 cmp ecx,edx
 ja .bad
 cmp dword [esi+H_STATE],H_FREE
 jne .used
 cmp dword [esi+H_REQ],0
 jne .bad
 cmp dword [esi+H_TAG],0
 jne .bad
 test ebp,ebp
 jnz .bad
 mov ebp,1
 jmp .advance
.used:
 cmp dword [esi+H_STATE],H_USED
 jne .bad
 mov eax,[esi+H_REQ]
 test eax,eax
 jz .bad
 mov edx,ecx
 sub edx,H_HEADER
 cmp eax,edx
 ja .bad
 xor ebp,ebp
.advance:
 add esi,ecx
 cmp esi,HEAP_END
 jb .next
 popad
 clc
 ret
.bad:
 popad
 stc
 ret

heap_validate:
 pushfd
 cli
 call heap_validate_locked
 jc .bad
 popfd
 clc
 ret
.bad:
 popfd
 stc
 ret

; EAX payload address -> ESI exact allocated header, CF if invalid.
; All callers have already validated the heap and excluded IRQs.
heap_find:
 mov esi,HEAP_BASE
.next:
 lea ecx,[esi+H_HEADER]
 cmp eax,ecx
 je .found
 add esi,[esi+H_SIZE]
 cmp esi,HEAP_END
 jb .next
 stc
 ret
.found:
 cmp dword [esi+H_STATE],H_USED
 jne .bad
 clc
 ret
.bad:
 stc
 ret

; EAX requested bytes, EDX tag (internal); returns EAX or zero, CF.
kmalloc:
 push edx
 xor edx,edx
 call heap_alloc_tag
 pop edx
 ret

heap_alloc_tag:
 pushfd
 cli
 pushad
 call heap_validate_locked
 jc .bad
 test eax,eax
 jz .bad
 cmp eax,HEAP_SIZE-H_HEADER
 ja .bad
 mov ebp,eax
 lea ebx,[eax+15]
 and ebx,0xfffffff0
 add ebx,H_HEADER
 mov esi,HEAP_BASE
.scan:
 cmp dword [esi+H_STATE],H_FREE
 jne .next
 mov ecx,[esi+H_SIZE]
 cmp ecx,ebx
 jb .next
 sub ecx,ebx
 cmp ecx,32
 jb .whole
 lea edi,[esi+ebx]
 mov [edi+H_SIZE],ecx
 mov dword [edi+H_STATE],H_FREE
 mov dword [edi+H_REQ],0
 mov dword [edi+H_TAG],0
 mov [esi+H_SIZE],ebx
.whole:
 mov dword [esi+H_STATE],H_USED
 mov [esi+H_REQ],ebp
 mov [esi+H_TAG],edx
 lea eax,[esi+H_HEADER]
 mov [esp+28],eax
 popad
 popfd
 clc
 ret
.next:
 add esi,[esi+H_SIZE]
 cmp esi,HEAP_END
 jb .scan
.bad:
 mov dword [esp+28],0
 popad
 popfd
 stc
 ret

; EAX payload address. NULL is a no-op. Returns zero, CF on error.
kfree:
 pushfd
 cli
 pushad
 test eax,eax
 jz .ok
 call heap_validate_locked
 jc .bad
 call heap_find
 jc .bad
 mov dword [esi+H_STATE],H_FREE
 mov dword [esi+H_REQ],0
 mov dword [esi+H_TAG],0
 ; Coalesce adjacent free blocks in a single forward pass.
 mov esi,HEAP_BASE
.merge:
 mov edi,esi
 add edi,[esi+H_SIZE]
 cmp edi,HEAP_END
 jae .ok
 cmp dword [esi+H_STATE],H_FREE
 jne .advance
 cmp dword [edi+H_STATE],H_FREE
 jne .advance
 mov ecx,[edi+H_SIZE]
 add [esi+H_SIZE],ecx
 jmp .merge
.advance:
 mov esi,edi
 jmp .merge
.ok:
 mov dword [esp+28],0
 popad
 popfd
 clc
 ret
.bad:
 mov dword [esp+28],0
 popad
 popfd
 stc
 ret

; EAX count, ECX element size. Zero length and multiplication overflow fail.
kcalloc:
 pushfd
 cli
 pushad
 mul ecx
 test edx,edx
 jnz .bad
 mov ebx,eax
 call kmalloc
 jc .bad
 mov edi,eax
 mov [esp+28],eax
 mov ecx,ebx
 xor eax,eax
 cld
 rep stosb
 popad
 popfd
 clc
 ret
.bad:
 mov dword [esp+28],0
 popad
 popfd
 stc
 ret

; EAX old pointer, ECX new size. NULL allocates; size zero frees.
; Shrink stays in place. Grow allocates/copies/frees; OOM preserves old block.
krealloc:
 pushfd
 cli
 pushad
 test eax,eax
 jnz .old
 mov eax,ecx
 call kmalloc
 jc .bad
 jmp .ok
.old:
 call heap_validate_locked
 jc .bad
 mov ebx,ecx
 call heap_find
 jc .bad
 test ebx,ebx
 jz .zero
 cmp ebx,[esi+H_REQ]
 ja .grow
 mov [esi+H_REQ],ebx
 jmp .ok
.grow:
 mov ebp,eax
 mov edx,[esi+H_TAG]
 mov ecx,[esi+H_REQ]
 mov eax,ebx
 call heap_alloc_tag
 jc .bad
 mov ebx,eax
 mov edi,eax
 mov esi,ebp
 cld
 rep movsb
 mov eax,ebp
 call kfree
 jc .bad
 mov eax,ebx
 jmp .ok
.zero:
 call kfree
 jc .bad
.ok:
 mov [esp+28],eax
 popad
 popfd
 clc
 ret
.bad:
 mov dword [esp+28],0
 popad
 popfd
 stc
 ret

; EAX -> 16 byte output: free payload, used requested, largest free, blocks.
; Caller supplies valid writable buffer outside heap metadata.
heap_stats:
 pushfd
 cli
 pushad
 call heap_validate_locked
 jc .bad
 mov edi,eax
 xor eax,eax
 mov ecx,4
 cld
 rep stosd
 sub edi,16
 mov esi,HEAP_BASE
.next:
 inc dword [edi+12]
 mov ecx,[esi+H_SIZE]
 cmp dword [esi+H_STATE],H_FREE
 jne .used
 mov edx,ecx
 sub edx,H_HEADER
 add [edi],edx
 cmp edx,[edi+8]
 jbe .advance
 mov [edi+8],edx
 jmp .advance
.used:
 mov edx,[esi+H_REQ]
 add [edi+4],edx
.advance:
 add esi,ecx
 cmp esi,HEAP_END
 jb .next
 popad
 popfd
 clc
 ret
.bad:
 popad
 popfd
 stc
 ret
heap_ready db 0
