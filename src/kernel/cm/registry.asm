; Private volatile registry. Trusted kernel buffers only, single CPU.
; All public calls preserve registers except EAX; CF indicates failure.
; Key IDs are monotonic, never recycled. Root ID 1.
CM_KEYS equ 32
CM_VALUES equ 32
CM_KSIZE equ 40
CM_VSIZE equ 108
CM_KBASE equ 0x30000
CM_VBASE equ CM_KBASE+CM_KEYS*CM_KSIZE
CM_SZ equ 1
CM_BINARY equ 3
CM_DWORD equ 4
CM_MULTI_SZ equ 7
%macro CM_ENTER 0
 pushfd
 cli
 pushad
 cld
%endmacro
%macro CM_OK 0
 mov [esp+28],eax
 popad
 popfd
 clc
 ret
%endmacro
%macro CM_BAD 0
 mov dword [esp+28],0
 popad
 popfd
 stc
 ret
%endmacro
; EAX key ID -> EBX record. Parent field zero denotes unused.
cm_key:
 cmp eax,1
 jb .bad
 cmp eax,[cm_next]
 jae .bad
 imul ebx,eax,CM_KSIZE
 add ebx,CM_KBASE-CM_KSIZE
 cmp dword [ebx],0
 je .bad
 clc
 ret
.bad: stc
 ret
; ESI name, length 1..31 printable ASCII excluding separators.
cm_name:
 push eax
 push ecx
 xor ecx,ecx
.loop:
 mov al,[esi+ecx]
 test al,al
 jz .end
 cmp ecx,31
 jae .bad
 cmp al,32
 jb .bad
 cmp al,126
 ja .bad
 cmp al,92
 je .bad
 cmp al,47
 je .bad
 inc ecx
 jmp .loop
.end:
 test ecx,ecx
 jz .bad
 pop ecx
 pop eax
 clc
 ret
.bad:
 pop ecx
 pop eax
 stc
 ret
; Compare ASCII names case-insensitively, ESI/EDI preserved.
cm_equal:
 push eax
 push edx
 push ecx
 xor ecx,ecx
.loop:
 mov al,[esi+ecx]
 mov dl,[edi+ecx]
 cmp al,'a'
 jb .a
 cmp al,'z'
 ja .a
 sub al,32
.a:
 cmp dl,'a'
 jb .b
 cmp dl,'z'
 ja .b
 sub dl,32
.b:
 cmp al,dl
 jne .bad
 test al,al
 jz .ok
 inc ecx
 cmp ecx,32
 jb .loop
.bad:
 pop ecx
 pop edx
 pop eax
 stc
 ret
.ok:
 pop ecx
 pop edx
 pop eax
 clc
 ret
; EAX parent, ESI name -> EAX child ID.
cm_open_key:
 CM_ENTER
 call cm_key
 jc .bad
 call cm_name
 jc .bad
 mov edx,eax
 mov eax,2
.loop:
 cmp eax,[cm_next]
 jae .bad
 call cm_key
 jc .next
 cmp [ebx],edx
 jne .next
 lea edi,[ebx+4]
 call cm_equal
 jnc .ok
.next:
 inc eax
 jmp .loop
.ok: CM_OK
.bad: CM_BAD
; Open existing or create child. IDs not reused, max 32 lifetime keys.
cm_create_key:
 CM_ENTER
 call cm_key
 jc .bad
 call cm_name
 jc .bad
 mov edx,eax
 call cm_open_key
 jnc .ok
 mov eax,[cm_next]
 cmp eax,CM_KEYS
 ja .bad
 imul ebx,eax,CM_KSIZE
 add ebx,CM_KBASE-CM_KSIZE
 mov [ebx],edx
 lea edi,[ebx+4]
.copy:
 movsb
 cmp byte [edi-1],0
 jne .copy
 inc dword [cm_next]
.ok: CM_OK
.bad: CM_BAD
; EAX key, ESI name -> EBX value record, CF if absent.
cm_find_value:
 push eax
 push ecx
 push edi
 mov ebx,CM_VBASE
 mov ecx,CM_VALUES
.loop:
 cmp [ebx],eax
 jne .next
 lea edi,[ebx+12]
 call cm_equal
 jnc .ok
.next:
 add ebx,CM_VSIZE
 loop .loop
 pop edi
 pop ecx
 pop eax
 stc
 ret
.ok:
 pop edi
 pop ecx
 pop eax
 clc
 ret
; EAX key, ESI name, EDX type, ECX byte length, EDI data.
; ASCII SZ/MULTI_SZ for now, not NT UTF-16. Max 64 bytes.
cm_value_name:
 cmp byte [esi],0
 jne cm_name
 clc
 ret

cm_set_value:
 CM_ENTER
 call cm_key
 jc .bad
 call cm_value_name
 jc .bad
 cmp ecx,64
 ja .bad
 test ecx,ecx
 jnz .nonempty
 cmp edx,CM_BINARY
 je .valid
 jmp .bad
.nonempty:
 test edi,edi
 jz .bad
 cmp edx,CM_DWORD
 jne .binary
 cmp ecx,4
 jne .bad
 jmp .valid
.binary:
 cmp edx,CM_BINARY
 je .valid
 cmp edx,CM_SZ
 je .string
 cmp edx,CM_MULTI_SZ
 jne .bad
 cmp ecx,2
 jb .bad
 cmp byte [edi+ecx-2],0
 jne .bad
.string:
 cmp byte [edi+ecx-1],0
 jne .bad
.valid:
 call cm_find_value
 jnc .store
 mov ebx,CM_VBASE
 mov ebp,CM_VALUES
.scan:
 cmp dword [ebx],0
 je .store
 add ebx,CM_VSIZE
 dec ebp
 jnz .scan
 jmp .bad
.store:
 mov [ebx],eax
 mov [ebx+4],edx
 mov [ebx+8],ecx
 push edi
 lea edi,[ebx+12]
.name:
 movsb
 cmp byte [edi-1],0
 jne .name
 pop esi
 lea edi,[ebx+44]
 rep movsb
 xor eax,eax
 CM_OK
.bad: CM_BAD
; EAX key, ESI name, EDI output, ECX capacity.
; Output: DWORD type, DWORD length, data. EAX bytes copied including header.
cm_query_value:
 CM_ENTER
 call cm_key
 jc .bad
 call cm_value_name
 jc .bad
 call cm_find_value
 jc .bad
 mov edx,[ebx+8]
 lea eax,[edx+8]
 cmp ecx,eax
 jb .bad
 test edi,edi
 jz .bad
 mov ecx,[ebx+4]
 mov [edi],ecx
 mov [edi+4],edx
 add edi,8
 lea esi,[ebx+44]
 mov ecx,edx
 rep movsb
 CM_OK
.bad: CM_BAD

cm_delete_value:
 CM_ENTER
 call cm_key
 jc .bad
 call cm_value_name
 jc .bad
 call cm_find_value
 jc .bad
 mov edi,ebx
 xor eax,eax
 mov ecx,CM_VSIZE/4
 rep stosd
 CM_OK
.bad: CM_BAD
; Delete empty non-root key; reject children and values.
cm_delete_key:
 CM_ENTER
 cmp eax,1
 je .bad
 call cm_key
 jc .bad
 mov edi,ebx
 mov ebx,CM_KBASE
 mov ecx,CM_KEYS
.children:
 cmp [ebx],eax
 je .bad
 add ebx,CM_KSIZE
 loop .children
 mov ebx,CM_VBASE
 mov ecx,CM_VALUES
.values:
 cmp [ebx],eax
 je .bad
 add ebx,CM_VSIZE
 loop .values
 xor eax,eax
 mov ecx,CM_KSIZE/4
 rep stosd
 CM_OK
.bad: CM_BAD
; EAX parent, ECX zero-based ordinal -> EAX child ID.
cm_enum_key:
 CM_ENTER
 call cm_key
 jc .bad
 mov edx,eax
 mov eax,2
.loop:
 cmp eax,[cm_next]
 jae .bad
 call cm_key
 jc .next
 cmp [ebx],edx
 jne .next
 test ecx,ecx
 jz .ok
 dec ecx
.next:
 inc eax
 jmp .loop
.ok: CM_OK
.bad: CM_BAD
; EAX key, ECX ordinal, EDI output 32-byte name buffer.
cm_enum_value:
 CM_ENTER
 call cm_key
 jc .bad
 test edi,edi
 jz .bad
 mov ebx,CM_VBASE
 mov edx,CM_VALUES
.loop:
 cmp [ebx],eax
 jne .next
 test ecx,ecx
 jz .found
 dec ecx
.next:
 add ebx,CM_VSIZE
 dec edx
 jnz .loop
 jmp .bad
.found:
 lea esi,[ebx+12]
.copy:
 movsb
 cmp byte [edi-1],0
 jne .copy
 xor eax,eax
 CM_OK
.bad: CM_BAD
; Boot-only initialization, no reset during use.
cm_init:
 CM_ENTER
 cmp dword [cm_next],0
 jne .bad
 mov edi,CM_KBASE
 xor eax,eax
 mov ecx,(CM_KEYS*CM_KSIZE+CM_VALUES*CM_VSIZE)/4
 rep stosd
 mov dword [CM_KBASE],-1
 mov dword [cm_next],2
 mov ebp,cm_boot_tree
.loop:
 mov eax,[ebp]
 test eax,eax
 jz .ok
 mov esi,[ebp+4]
 call cm_create_key
 jc .bad
 add ebp,8
 jmp .loop
.ok: CM_OK
.bad: CM_BAD
cm_next dd 0

cm_boot_tree:
 dd 1,cm_machine,1,cm_user,2,cm_system,2,cm_software,2,cm_hardware
 dd 4,cm_controlset,7,cm_services,7,cm_control,7,cm_enum
 dd 3,cm_software,3,cm_environment,0,0
cm_machine db 'HKEY_LOCAL_MACHINE',0
cm_user db 'HKEY_CURRENT_USER',0
cm_system db 'SYSTEM',0
cm_software db 'SOFTWARE',0
cm_hardware db 'HARDWARE',0
cm_controlset db 'CurrentControlSet',0
cm_services db 'Services',0
cm_control db 'Control',0
cm_enum db 'Enum',0
cm_environment db 'Environment',0
