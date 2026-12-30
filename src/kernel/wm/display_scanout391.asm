; cdecl prepare(bytes), kernel CR3 only. Extend the existing identity
; mapping only for the verified, page-aligned Bochs BAR used at boot.
; A zero length checks eligibility without allocating anything.
ul_video_prepare391:
 pushfd
 cli
 pushad
 mov eax,[esp+40]
 cmp eax,1920*1080*2
 ja .reject
 cmp dword [BI+BI_TARGET],BOOT_TARGET_DESKTOP
 jne .reject
 cmp byte [comp_ready],1
 jne .reject
 cmp dword [BI+BI_PITCH],1600
 jne .reject
 cmp dword [bochs256_id],0xb0c5
 jne .reject
 mov ebx,[BI+BI_FB]
 cmp ebx,0x80000000
 jb .reject
 cmp ebx,0xffc00000
 jae .reject
 test ebx,4095
 jnz .reject
 cmp ebx,[comp_hw_base]
 jne .reject
 cmp ebx,[bochs256_base]
 jne .reject
 add eax,4095
 and eax,0xfffff000
 mov ebp,eax
 mov ecx,[comp_output_mapped391]
.more:
 cmp ecx,ebp
 jae .ready
 lea eax,[ebx+ecx]
 mov edx,eax
 call map_page
 jc .undo
 add ecx,4096
 jmp .more
.undo:
 cmp ecx,[comp_output_mapped391]
 jbe .reject
 sub ecx,4096
 lea eax,[ebx+ecx]
 call unmap_page
 jmp .undo
.ready:
 mov [comp_output_mapped391],ecx
 xor eax,eax
 jmp .return
.reject:
 or eax,-1
.return:
 mov [esp+28],eax
 popad
 popfd
 ret

; Commit after successful DISPI readback. The shell's logical 800x600
; surface remains in place. Drop mappings beyond the new scanout.
ul_video_bind391:
 pushfd
 cli
 pushad
 mov ecx,[esp+40]
 mov edx,[esp+44]
 mov [comp_output_width391],ecx
 mov [comp_output_height391],edx
 imul ecx,edx
 lea ecx,[ecx*2+4095]
 and ecx,0xfffff000
 mov ebx,[BI+BI_FB]
.tail:
 cmp [comp_output_mapped391],ecx
 jbe .repaint
 sub dword [comp_output_mapped391],4096
 mov eax,[comp_output_mapped391]
 add eax,ebx
 call unmap_page
 jmp .tail
.repaint:
 mov byte [comp_first],0
 call comp_present
 mov byte [comp_dirty],1
 popad
 popfd
 ret

; ESI is the composed RGB565 logical row, EDX the logical row index.
; Compute the destination interval [ceil(y*h/600), ceil((y+1)*h/600)).
; This is the inverse of floor(dst_y*600/h), with no gaps or overlap.
comp_scale_row391:
 pushad
 mov ebx,[comp_output_height391]
 imul edx,ebx
 lea eax,[edx+599]
 xor edx,edx
 mov ecx,600
 div ecx
 mov ebp,eax
 lea eax,[edx+ebx]
 xor edx,edx
 div ecx
 push eax
 mov ebx,[comp_output_width391]
 imul ebp,ebx
 lea edi,[ebp*2]
 add edi,[comp_hw_base]
.vertical:
 push esi
 xor edx,edx
 mov ecx,ebx
.pixel:
 movsw
 sub esi,2
 add edx,800
 cmp edx,ebx
 jb .next
 sub edx,ebx
 add esi,2
.next:
 dec ecx
 jnz .pixel
 pop esi
 lea eax,[ebx*2]
 add [comp_written_bytes152],eax
 dec dword [esp]
 jnz .vertical
 pop eax
 popad
 ret

align 4
comp_output_width391 dd 800
comp_output_height391 dd 600
comp_output_mapped391 dd (800*600*2+4095)&0xfffff000
