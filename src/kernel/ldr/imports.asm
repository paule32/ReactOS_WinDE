; Bootstrap import resolver: one descriptor, one named import, no ordinals.
; Only our private synthetic ntoskrnl.exe!DemoAddOne is permitted.
pe_resolve_imports:
%if STAGE >= 14
 jmp pe_resolve_imports14
%endif
 mov ebx,[pe_opt]
 mov eax,[ebx+104]
 mov ecx,[ebx+108]
 test ecx,ecx
 jz .ok
 cmp ecx,40
 jne pe_bad
 call pe_range
 jc pe_bad
 mov ebx,eax
 mov esi,eax
 add esi,20
 mov ecx,5
.zero:
 lodsd
 test eax,eax
 jnz pe_bad
 loop .zero
 cmp dword [ebx+4],0
 jne pe_bad
 cmp dword [ebx+8],0
 jne pe_bad
%if STAGE < 13
 mov eax,[ebx+12]
 mov esi,pe_dll_name
 call pe_name
 jc pe_bad
%endif
 mov eax,[ebx]
 test eax,eax
 jnz .lookup
 mov eax,[ebx+16]
.lookup:
 mov ecx,8
 call pe_range
 jc pe_bad
 cmp dword [eax+4],0
 jne pe_bad
 mov eax,[eax]
 test eax,0x80000000
 jnz pe_bad
 add eax,2
 jc pe_bad
%if STAGE >= 13
 mov edx,[ebx+12]
 call nt_resolve_import
 jc pe_bad
 mov [nt_import_target],eax
%else
 mov esi,pe_import_name
 call pe_name
 jc pe_bad
%endif
 mov eax,[ebx+16]
 cmp eax,4096
 jb pe_bad
 mov edx,[pe_opt]
 cmp dword [edx+196],0
 je .iat
 cmp eax,[edx+192]
 jne pe_bad
 cmp dword [edx+196],8
 jne pe_bad
.iat:
 mov ecx,8
 call pe_range
 jc pe_bad
 cmp dword [eax+4],0
 jne pe_bad
%if STAGE >= 13
 mov edx,[nt_import_target]
 mov [eax],edx
%else
 mov dword [eax],pe_demo_add_one
%endif
.ok:
 clc
 ret

pe_demo_add_one:
 mov eax,[esp+4]
 inc eax
 ret 4
pe_dll_name db 'ntoskrnl.exe',0
pe_import_name db 'DemoAddOne',0
