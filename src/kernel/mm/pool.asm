; Preliminary NT-style x86 stdcall adapters, not full NT ABI semantics.
; Only NonPagedPool (0), no quotas, IRQL enforcement or exceptions.
; ExAllocatePoolWithTag(PoolType, NumberOfBytes, Tag) -> pointer or NULL.
ExAllocatePoolWithTag:
 push edx
 cmp dword [esp+8],0
 jne .bad
 mov eax,[esp+12]
 mov edx,[esp+16]
 call heap_alloc_tag
 pop edx
 ret 12
.bad:
 xor eax,eax
 pop edx
 stc
 ret 12

; ExFreePoolWithTag(Pointer, Tag), extension: CF on invalid pointer/tag.
ExFreePoolWithTag:
 pushfd
 cli
 pushad
 mov eax,[esp+40]
 call heap_validate_locked
 jc .bad
 call heap_find
 jc .bad
 mov edx,[esp+44]
 cmp edx,[esi+H_TAG]
 jne .bad
 call kfree
 jc .bad
 popad
 popfd
 clc
 ret 8
.bad:
 popad
 popfd
 stc
 ret 8
