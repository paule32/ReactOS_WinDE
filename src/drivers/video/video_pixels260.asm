; RGB565 source scanline conversion. ESI source, EDI destination,
; ECX pixel count, EDX format (1=565,2=BGR24,3=BGRX32).
; Caller owns non-overlapping buffers of sufficient size. Preserves registers
; and direction flag; CF indicates unsupported format. No hardware writes.
video260_convert_row:
 cmp edx,1
 jb .bad
 cmp edx,3
 ja .bad
 pushfd
 pushad
 cld
 test ecx,ecx
 jz .done
 cmp edx,1
 jne .convert
 rep movsw
 jmp .done
.convert:
 mov ebp,edx
.loop:
 movzx eax,word [esi]
 add esi,2
 mov ebx,eax
 and ebx,31
 mov edx,ebx
 shl ebx,3
 shr edx,2
 or ebx,edx
 mov [edi],bl
 mov ebx,eax
 shr ebx,5
 and ebx,63
 mov edx,ebx
 shl ebx,2
 shr edx,4
 or ebx,edx
 mov [edi+1],bl
 shr eax,11
 mov edx,eax
 shl eax,3
 shr edx,2
 or eax,edx
 mov [edi+2],al
 add edi,3
 cmp ebp,3
 jne .next
 mov byte [edi],0
 inc edi
.next:
 dec ecx
 jnz .loop
.done:
 popad
 popfd
 clc
 ret
.bad:
 stc
 ret

; EAX width, ECX height, EDX bytes/pixel -> EAX packed pitch,
; EDX page-rounded allocation bytes. CF on invalid/overflow.
; EBX and ECX preserved. No allocation or mode change.
video260_surface_size:
 push ebx
 test eax,eax
 jz .invalid
 test ecx,ecx
 jz .invalid
 cmp edx,2
 jb .invalid
 cmp edx,4
 ja .invalid
 mul edx
 test edx,edx
 jnz .invalid
 mov ebx,eax
 mul ecx
 test edx,edx
 jnz .invalid
 add eax,4095
 jc .invalid
 and eax,0xfffff000
 mov edx,eax
 mov eax,ebx
 pop ebx
 clc
 ret
.invalid:
 xor eax,eax
 xor edx,edx
 pop ebx
 stc
 ret
