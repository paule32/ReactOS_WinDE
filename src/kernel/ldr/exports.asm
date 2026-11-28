; ESI = desired name; bootstrap profile: exactly one named export.
pe_find_export:
 cmp dword [pe_base],0
 je pe_bad
 mov ebx,[pe_opt]
 mov eax,[ebx+96]
 mov ecx,[ebx+100]
 cmp ecx,40
 jb pe_bad
 call pe_range
 jc pe_bad
 mov ebx,eax
 cmp dword [ebx+20],1
 jne pe_bad
 cmp dword [ebx+24],1
 jne pe_bad
 mov eax,[ebx+32]
 mov ecx,4
 call pe_range
 jc pe_bad
 mov eax,[eax]
 call pe_name
 jc pe_bad
 mov eax,[ebx+36]
 mov ecx,2
 call pe_range
 jc pe_bad
 cmp word [eax],0
 jne pe_bad
 mov eax,[ebx+28]
 mov ecx,4
 call pe_range
 jc pe_bad
 mov eax,[eax]
 ; Refuse forwarded exports, and require the validated entrypoint for now.
 cmp eax,[pe_entry_rva]
 jne pe_bad
 mov ecx,1
 jmp pe_range
