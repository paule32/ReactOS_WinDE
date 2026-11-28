; ABSOLUTE and HIGHLOW only. Directory metadata is bounded per block.
pe_relocate:
 mov ebp,[pe_base]
 sub ebp,[pe_preferred]
 jz .ok
 mov edi,[pe_opt]
 mov eax,[edi+136]
 mov ecx,[edi+140]
 test ecx,ecx
 jz pe_bad
 call pe_range
 jc pe_bad
 mov esi,eax
 lea edi,[eax+ecx]
.block:
 cmp esi,edi
 je .ok
 mov ecx,edi
 sub ecx,esi
 cmp ecx,8
 jb pe_bad
 mov ebx,[esi]
 test ebx,4095
 jnz pe_bad
 mov edx,[esi+4]
 cmp edx,8
 jb pe_bad
 test edx,3
 jnz pe_bad
 cmp edx,ecx
 ja pe_bad
 add edx,esi
 add esi,8
.entry:
 cmp esi,edx
 je .block
 movzx eax,word [esi]
 add esi,2
 mov ecx,eax
 shr ecx,12
 jz .entry
 cmp ecx,3
 jne pe_bad
 and eax,4095
 add eax,ebx
 jc pe_bad
 mov ecx,4
 call pe_range
 jc pe_bad
 ; Do not permit fixups to modify relocation metadata itself.
 cmp eax,edi
 jae .apply
 mov ecx,[pe_opt]
 mov ecx,[ecx+136]
 add ecx,[pe_base]
 add eax,4
 cmp eax,ecx
 ja pe_bad
 sub eax,4
.apply:
 add [eax],ebp
 jmp .entry
.ok:
 clc
 ret
