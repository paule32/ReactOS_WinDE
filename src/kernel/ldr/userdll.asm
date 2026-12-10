; Stage 20: fixed-base, trusted PE32 user module profile, not a general loader.
; All tables are validated against generated metadata before resolving names.
U20_NT equ 0x60010000
U20_K32 equ 0x60020000

u20_load_all:
 call user_map
 jc .bad
 mov edi,u20_nt_pages
 mov edx,16
 call u20_alloc_dll
 jc .bad
 mov edi,u20_k32_pages
 mov edx,32
 call u20_alloc_dll
 jc .bad
 call paging_flush
 mov ebp,u20_records
.loop:
 push ebp
 call u20_load_one
 pop ebp
 jc .bad
 add ebp,28
 cmp ebp,u20_records_end
 jb .loop
 mov dword [u20_bound],0
 mov ebx,U20_K32
 mov edx,[u20_k32_pages+4]
 call u20_resolve
 jc .bad
 mov ebx,U_BASE
 mov edx,[user_pages+8]
 call u20_resolve
 jc .bad
 cmp dword [u20_bound],10
 jne .bad
 clc
 ret
.bad:
 stc
 ret

; EDI two page slots, EDX first PTE index. Track partial allocations.
u20_alloc_dll:
 pushad
 mov ecx,2
.loop:
 call alloc_page
 jc .bad
 stosd
 mov ebx,[user_pages]
 or eax,5
 mov [ebx+edx*4],eax
 and eax,0xfffff000
 push edi
 push ecx
 mov edi,eax
 xor eax,eax
 mov ecx,1024
 rep stosd
 pop ecx
 pop edi
 inc edx
 loop .loop
 popad
 clc
 ret
.bad:
 popad
 stc
 ret

; EBP record: name, base, physical header/code slots, dirs, metadata,
; metadata file offset, COFF characteristics. Preserve record across validator.
u20_load_one:
 mov esi,[ebp]
 push ebp
 call vfs_open
 jc .open_bad
 mov edi,PE_FILE
 mov ecx,PE_MAX_FILE
 call vfs_read
 jc .read_bad
 push eax
 call vfs_close
 pop ecx
 pop ebp
 cmp ecx,1536
 jne .bad
 mov esi,PE_FILE
 push ebp
 call pe_validate
 pop ebp
 jc .bad
 mov eax,[ebp+4]
 cmp eax,[pe_preferred]
 jne .bad
 cmp dword [pe_size],8192
 jne .bad
 cmp dword [pe_count],1
 jne .bad
 cmp dword [pe_headers],512
 jne .bad
 cmp dword [pe_entry_rva],4096
 jne .bad
 mov esi,[pe_sections]
 cmp dword [esi+8],1024
 jne .bad
 cmp dword [esi+12],4096
 jne .bad
 cmp dword [esi+16],1024
 jne .bad
 cmp dword [esi+20],512
 jne .bad
 cmp dword [esi+36],0x60000020
 jne .bad
 mov esi,[pe_opt]
 mov ax,[ebp+24]
 cmp [esi-2],ax
 jne .bad
 cmp word [esi+68],3
 jne .bad
 add esi,96
 mov edi,[ebp+12]
 mov ecx,32
 repe cmpsd
 jne .bad
 mov esi,PE_FILE
 add esi,[ebp+20]
 mov edi,[ebp+16]
 mov ecx,1536
 sub ecx,[ebp+20]
 repe cmpsb
 jne .bad
 mov ebx,[ebp+8]
 mov edi,[ebx]
 mov esi,PE_FILE
 mov ecx,512
 rep movsb
 mov edi,[ebx+4]
 mov ecx,1024
 rep movsb
 clc
 ret
.read_bad:
 call vfs_close
.open_bad:
 pop ebp
.bad:
 stc
 ret

; EBX importing module VA, EDX its supervisor physical .text alias.
; Descriptors, ILTs and export tables are bounded by the validated profile.
u20_resolve:
 mov [u20_import_base],ebx
 mov [u20_alias],edx
 lea eax,[ebx+0x1200]
 mov [u20_descriptor],eax
.desc:
 mov edi,[u20_descriptor]
 mov eax,[edi]
 test eax,eax
 jz .done
 add eax,[u20_import_base]
 mov [u20_ilt],eax
 mov eax,[edi+16]
 sub eax,4096
 add eax,[u20_alias]
 mov [u20_iat],eax
 mov esi,[edi+12]
 add esi,[u20_import_base]
 mov edi,u20_nt_name
 call u20_equal
 jne .try_k32
 mov dword [u20_target],U20_NT
 jmp .thunk
.try_k32:
 mov edi,u20_k32_name
 call u20_equal
 jne .bad
 mov dword [u20_target],U20_K32
.thunk:
 mov esi,[u20_ilt]
 mov esi,[esi]
 test esi,esi
 jz .next
 add esi,[u20_import_base]
 add esi,2
 mov ebx,[u20_target]
 call u20_lookup
 jc .bad
 mov edi,[u20_iat]
 mov [edi],eax
 inc dword [u20_bound]
 add dword [u20_ilt],4
 add dword [u20_iat],4
 jmp .thunk
.next:
 add dword [u20_descriptor],20
 jmp .desc
.done:
 clc
 ret
.bad:
 stc
 ret

; ESI desired name, EBX DLL base. Read actual PE export directory arrays.
u20_lookup:
 lea edx,[ebx+0x1100]
 mov ecx,[edx+24]
 xor ebp,ebp
.loop:
 cmp ebp,ecx
 jae .bad
 mov edi,[edx+32]
 add edi,ebx
 mov edi,[edi+ebp*4]
 add edi,ebx
 call u20_equal
 je .found
 inc ebp
 jmp .loop
.found:
 mov edi,[edx+36]
 add edi,ebx
 movzx eax,word [edi+ebp*2]
 cmp eax,[edx+20]
 jae .bad
 mov edi,[edx+28]
 add edi,ebx
 mov eax,[edi+eax*4]
 cmp eax,0x1000
 jb .bad
 cmp eax,0x1100
 jae .bad
 add eax,ebx
 clc
 ret
.bad:
 stc
 ret

; ASCIIZ comparison, ZF result; preserve registers. Inputs already validated.
u20_equal:
 push eax
 push esi
 push edi
.loop:
 lodsb
 scasb
 jne .done
 test al,al
 jnz .loop
.done:
 pop edi
 pop esi
 pop eax
 ret

; Call only after private PDE was detached and TLB flushed.
u20_free_pages:
 mov esi,u20_nt_pages
 mov ecx,4
.loop:
 mov eax,[esi]
 test eax,eax
 jz .next
 call free_page
 jc .bad
 mov dword [esi],0
.next:
 add esi,4
 loop .loop
 clc
 ret
.bad:
 stc
 ret

align 4
u20_nt_pages: times 2 dd 0
u20_k32_pages: times 2 dd 0
u20_import_base dd 0
u20_alias dd 0
u20_descriptor dd 0
u20_ilt dd 0
u20_iat dd 0
u20_target dd 0
u20_bound dd 0

u20_records:
 dd u20_nt_file,U20_NT,u20_nt_pages,u20_ntdll_dirs,u20_ntdll_meta,768,0x2103
 dd u20_k32_file,U20_K32,u20_k32_pages,u20_kernel32_dirs,u20_kernel32_meta,768,0x2103
 dd user_filename,U_BASE,user_pages+4,u20_hello_dirs,u20_hello_meta,1024,0x103

u20_records_end:
u20_nt_file db 'NTDLL   DLL'
u20_k32_file db 'KERNEL32DLL'
u20_nt_name db 'NTDLL.DLL',0
u20_k32_name db 'KERNEL32.DLL',0
u20_ok db 'USER DLL SELFTEST OK',10,0
%include "user20_profile.inc"
