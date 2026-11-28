; Stage 14 bounded multi-descriptor, named imports only, separate ILT/IAT.
pe_resolve_imports14:
 mov ebx,[pe_opt]
 mov eax,[ebx+104]
 mov ecx,[ebx+108]
 test ecx,ecx
 jz .ok
 cmp ecx,20
 jb pe_bad
 cmp ecx,180
 ja pe_bad
 call pe_range
 jc pe_bad
 mov [imp_desc],eax
 add eax,ecx
 mov [imp_end],eax
.desc:
 mov ebx,[imp_desc]
 mov eax,[imp_end]
 sub eax,ebx
 cmp eax,20
 jb pe_bad
 mov eax,[ebx]
 or eax,[ebx+4]
 or eax,[ebx+8]
 or eax,[ebx+12]
 or eax,[ebx+16]
 jz .end
 cmp dword [ebx+4],0
 jne pe_bad
 cmp dword [ebx+8],0
 jne pe_bad
 mov eax,[ebx]
 cmp eax,4096
 jb pe_bad
 mov [imp_lookup],eax
 mov eax,[ebx+16]
 cmp eax,4096
 jb pe_bad
 mov [imp_iat],eax
 mov dword [imp_count],0
.thunk:
 mov eax,[imp_lookup]
 mov ecx,4
 call pe_range
 jc pe_bad
 mov eax,[eax]
 mov [imp_name],eax
 mov eax,[imp_iat]
 mov ecx,4
 call pe_range
 jc pe_bad
 mov [imp_target],eax
 mov edx,[imp_name]
 cmp [eax],edx
 jne pe_bad
 test edx,edx
 jz .advance
 cmp dword [imp_count],32
 jae pe_bad
 test edx,0x80000000
 jnz pe_bad
 mov eax,edx
 add eax,2
 jc pe_bad
 mov edx,[ebx+12]
 call nt_resolve_import
 jc pe_bad
 mov edx,[imp_target]
 mov [edx],eax
 add dword [imp_lookup],4
 add dword [imp_iat],4
 inc dword [imp_count]
 jmp .thunk
.advance:
 add dword [imp_desc],20
 jmp .desc
.end:
 add ebx,20
 cmp ebx,[imp_end]
 jne pe_bad
.ok:
 clc
 ret
imp_desc dd 0
imp_end dd 0
imp_lookup dd 0
imp_iat dd 0
imp_count dd 0
imp_name dd 0
imp_target dd 0
