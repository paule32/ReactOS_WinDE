; EAX directory, ESI NUL-terminated case-sensitive ASCII component.
; Internal lookup returns borrowed pointer or CF; IRQs excluded.
ob_lookup_component:
 push ebx
 push ecx
 push edx
 push esi
 push edi
 mov edx,eax
 mov ebx,ob_objects
 mov ecx,OB_MAX
.scan:
 mov eax,[ebx]
 test eax,eax
 jz .next
 cmp [eax+OB_PARENT],edx
 jne .next
 push esi
 lea edi,[eax+OB_NAME]
 push ecx
 mov ecx,OB_NAME_MAX+1
.compare:
 mov al,[esi]
 cmp al,[edi]
 jne .different
 test al,al
 jz .found
 inc esi
 inc edi
 dec ecx
 jnz .compare
.different:
 pop ecx
 pop esi
.next:
 add ebx,4
 loop .scan
 xor eax,eax
 stc
 jmp .done
.found:
 pop ecx
 pop esi
 mov eax,[ebx]
 clc
.done:
 pop edi
 pop esi
 pop edx
 pop ecx
 pop ebx
 ret
; EAX object, EDX directory, ESI component. Directory owns a reference.
; Only anonymous objects can be attached; parents must be rooted.
ob_link:
 OB_ENTER
 mov ebx,eax
 call ob_check
 jc .bad
 cmp eax,[ob_root]
 je .bad
 cmp dword [eax+OB_PARENT],0
 jne .bad
 mov eax,edx
 call ob_check
 jc .bad
 cmp dword [eax+OB_TYPE],OB_DIRECTORY
 jne .bad
 cmp eax,[ob_root]
 je .parent_ok
 cmp dword [eax+OB_PARENT],0
 je .bad
.parent_ok:
 xor ecx,ecx
.validate:
 mov al,[esi+ecx]
 test al,al
 jz .end_name
 cmp ecx,OB_NAME_MAX
 jae .bad
 cmp al,33
 jb .bad
 cmp al,126
 ja .bad
 cmp al,92
 je .bad
 cmp al,47
 je .bad
 inc ecx
 jmp .validate
.end_name:
 test ecx,ecx
 jz .bad
 mov eax,edx
 call ob_lookup_component
 jnc .bad
 mov eax,ebx
 call ob_reference
 jc .bad
 mov [ebx+OB_PARENT],edx
 lea edi,[ebx+OB_NAME]
 inc ecx
 cld
 rep movsb
 mov eax,ebx
 OB_OK
.bad:
 OB_BAD
; EAX linked object, reject nonempty directories. Drops namespace ref.
ob_unlink:
 OB_ENTER
 call ob_check
 jc .bad
 mov ebx,eax
 mov edx,[eax+OB_PARENT]
 test edx,edx
 jz .bad
 mov esi,ob_objects
 mov ecx,OB_MAX
.scan:
 mov eax,[esi]
 test eax,eax
 jz .next
 cmp [eax+OB_PARENT],ebx
 je .bad
.next:
 add esi,4
 loop .scan
 mov dword [ebx+OB_PARENT],0
 mov eax,ebx
 call ob_dereference
 jc .restore
 xor eax,eax
 OB_OK
.restore:
 mov [ebx+OB_PARENT],edx
.bad:
 OB_BAD
