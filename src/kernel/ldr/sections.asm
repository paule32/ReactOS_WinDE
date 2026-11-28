pe_map_sections:
 mov esi,[pe_file]
 mov edi,[pe_base]
 mov ecx,[pe_headers]
 rep movsb
 mov ebx,[pe_sections]
 mov edx,[pe_count]
.next:
 mov ecx,[ebx+16]
 test ecx,ecx
 jz .skip
 mov esi,[pe_file]
 add esi,[ebx+20]
 mov edi,[pe_base]
 add edi,[ebx+12]
 rep movsb
.skip:
 add ebx,40
 dec edx
 jnz .next
 ret
