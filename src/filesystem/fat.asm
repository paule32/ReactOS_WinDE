; Read-only FAT12/16/32, 512-byte sectors, superfloppy, root 8.3 names.
; Shared scratch buffers, not reentrant. CF indicates failure.
FAT_BUF equ 0x28000
FAT_NEXT equ 0x28200
FAT_DATA equ 0x28400

fat_mount:
 mov byte [fat_mounted],0
 mov byte [fat_opened],0
 xor eax,eax
 mov edi,FAT_BUF
 call block_read
 jc .bad
 cmp word [FAT_BUF+510],0xaa55
 jne .bad
 cmp word [FAT_BUF+11],512
 jne .bad
 movzx eax,byte [FAT_BUF+13]
 test eax,eax
 jz .bad
 cmp eax,128
 ja .bad
 lea edx,[eax-1]
 test eax,edx
 jnz .bad
 mov [fat_spc],eax
 movzx eax,word [FAT_BUF+14]
 test eax,eax
 jz .bad
 mov [fat_start],eax
 movzx eax,byte [FAT_BUF+16]
 cmp eax,1
 jb .bad
 cmp eax,2
 ja .bad
 mov ebx,eax
 movzx eax,word [FAT_BUF+22]
 test eax,eax
 jnz .size
 mov eax,[FAT_BUF+36]
.size:
 test eax,eax
 jz .bad
 mov [fat_size],eax
 mul ebx
 test edx,edx
 jnz .bad
 add eax,[fat_start]
 jc .bad
 mov [fat_root],eax
 movzx edx,word [FAT_BUF+17]
 mov [fat_root_entries],edx
 add edx,15
 shr edx,4
 mov [fat_root_secs],edx
 add eax,edx
 jc .bad
 mov [fat_first],eax
 movzx edx,word [FAT_BUF+19]
 test edx,edx
 jnz .total
 mov edx,[FAT_BUF+32]
.total:
 cmp edx,0x10000000
 ja .bad
 cmp edx,eax
 jbe .bad
 mov [fat_total],edx
 sub edx,eax
 mov eax,edx
 xor edx,edx
 div dword [fat_spc]
 test eax,eax
 jz .bad
 mov [fat_clusters],eax
 mov byte [fat_kind],12
 cmp eax,4085
 jb .small
 mov byte [fat_kind],16
 cmp eax,65525
 jb .small
 mov byte [fat_kind],32
 cmp eax,0x0fffffed
 ja .bad
 cmp dword [fat_root_entries],0
 jne .bad
 cmp word [FAT_BUF+22],0
 jne .bad
 test word [FAT_BUF+40],0x80 ; active FAT other than mirrored FAT unsupported
 jnz .bad
 cmp word [FAT_BUF+42],0
 jne .bad
 mov eax,[FAT_BUF+44]
 mov [fat_root_cluster],eax
 call fat_cluster_lba
 jc .bad
 jmp .capacity
.small:
 cmp word [FAT_BUF+22],0
 je .bad
 cmp dword [fat_root_entries],0
 je .bad
.capacity:
 ; FAT must contain all cluster entries.
 mov eax,[fat_clusters]
 add eax,2
 cmp byte [fat_kind],12
 jne .cap16
 lea eax,[eax+eax*2+1]
 shr eax,1
 jmp .capcheck
.cap16:
 shl eax,1
 cmp byte [fat_kind],16
 je .capcheck
 shl eax,1
.capcheck:
 add eax,511
 shr eax,9
 cmp eax,[fat_size]
 ja .bad
 mov byte [fat_mounted],1
 clc
 ret
.bad:
 stc
 ret

; EAX=cluster -> EAX=first LBA. Preserve EBX, ECX, EDX.
fat_cluster_lba:
 cmp eax,2
 jb .bad
 sub eax,2
 cmp eax,[fat_clusters]
 jae .bad
 imul eax,[fat_spc]
 add eax,[fat_first]
 clc
 ret
.bad:
 stc
 ret

; EAX=cluster -> EAX=next cluster, 0=end, CF=invalid/IO error.
fat_next:
 push ebx
 push ecx
 push edx
 push edi
 mov ebx,eax
 call fat_cluster_lba
 jc .bad
 mov eax,ebx
 cmp byte [fat_kind],12
 jne .wide
 shr eax,1
 add eax,ebx
 jmp .offset
.wide:
 shl eax,1
 cmp byte [fat_kind],16
 je .offset
 shl eax,1
.offset:
 mov ecx,eax
 and ecx,511
 shr eax,9
 cmp eax,[fat_size]
 jae .bad
 mov edx,eax
 add eax,[fat_start]
 mov edi,FAT_BUF
 call block_read
 jc .bad
 cmp byte [fat_kind],32
 je .dword
 cmp ecx,511
 jne .word
 inc edx
 cmp edx,[fat_size]
 jae .bad
 inc eax
 mov edi,FAT_NEXT
 call block_read
 jc .bad
.word:
 movzx eax,word [FAT_BUF+ecx]
 cmp byte [fat_kind],16
 je .e16
 test ebx,1
 jz .even
 shr eax,4
.even:
 and eax,0xfff
 cmp eax,0xff8
 jae .end
 cmp eax,0xff0
 jae .bad
 jmp .check
.e16:
 cmp eax,0xfff8
 jae .end
 cmp eax,0xfff0
 jae .bad
 jmp .check
.dword:
 mov eax,[FAT_BUF+ecx]
 and eax,0x0fffffff
 cmp eax,0x0ffffff8
 jae .end
 cmp eax,0x0ffffff0
 jae .bad
.check:
 cmp eax,2
 jb .bad
 lea edx,[eax-2]
 cmp edx,[fat_clusters]
 jae .bad
 jmp .ok
.end:
 xor eax,eax
.ok:
 pop edi
 pop edx
 pop ecx
 pop ebx
 clc
 ret
.bad:
 pop edi
 pop edx
 pop ecx
 pop ebx
 stc
 ret

; ESI=11-byte uppercase short name. Return file cluster and size in globals.
fat_open:
 mov byte [fat_opened],0
 cmp byte [fat_mounted],1
 jne .bad
 mov [fat_name],esi
 mov eax,[fat_root]
 mov [fat_scan_lba],eax
 mov eax,[fat_root_secs]
 mov [fat_scan_left],eax
 mov eax,[fat_root_entries]
 mov [fat_entries_left],eax
 mov dword [fat_budget],4096
 cmp byte [fat_kind],32
 jne .sector
 mov eax,[fat_root_cluster]
.cluster:
 mov [fat_scan_cluster],eax
 call fat_cluster_lba
 jc .bad
 mov [fat_scan_lba],eax
 mov eax,[fat_spc]
 mov [fat_scan_left],eax
.sector:
 dec dword [fat_budget]
 jz .bad
 mov eax,[fat_scan_lba]
 mov edi,FAT_DATA
 call block_read
 jc .bad
 mov ebx,FAT_DATA
 mov edx,16
.entry:
 cmp byte [fat_kind],32
 je .entry_check
 cmp dword [fat_entries_left],0
 je .bad
 dec dword [fat_entries_left]
.entry_check:
 cmp byte [ebx],0
 je .bad
 cmp byte [ebx],0xe5
 je .skip
 test byte [ebx+11],0x18
 jnz .skip
 mov esi,[fat_name]
 mov edi,ebx
 mov ecx,11
 repe cmpsb
 je .found
.skip:
 add ebx,32
 dec edx
 jnz .entry
 inc dword [fat_scan_lba]
 dec dword [fat_scan_left]
 jnz .sector
 cmp byte [fat_kind],32
 jne .bad
 mov eax,[fat_scan_cluster]
 call fat_next
 jc .bad
 test eax,eax
 jnz .cluster
.bad:
 stc
 ret
.found:
 movzx eax,word [ebx+26]
 cmp byte [fat_kind],32
 jne .save
 movzx edx,word [ebx+20]
 shl edx,16
 or eax,edx
 and eax,0x0fffffff
.save:
 mov [fat_file_cluster],eax
 mov eax,[ebx+28]
 mov [fat_file_size],eax
 mov byte [fat_opened],1
 clc
 ret

; EDI=destination, ECX=capacity. Read complete file, max 64 KiB.
; EAX=bytes read on success. No writes past capacity, partial on IO error.
fat_read:
 cmp byte [fat_opened],1
 jne .bad
 cld
 mov eax,[fat_file_size]
 cmp eax,ecx
 ja .bad
 cmp eax,65536
 ja .bad
 mov [fat_remaining],eax
 test eax,eax
 jz .done
 mov [fat_dest],edi
 mov eax,[fat_file_cluster]
.cluster:
 mov [fat_read_cluster],eax
 call fat_cluster_lba
 jc .bad
 mov ebx,eax
 mov edx,[fat_spc]
.sector:
 mov eax,ebx
 mov edi,FAT_DATA
 call block_read
 jc .bad
 mov ecx,[fat_remaining]
 cmp ecx,512
 jbe .copy
 mov ecx,512
.copy:
 sub [fat_remaining],ecx
 mov esi,FAT_DATA
 mov edi,[fat_dest]
 rep movsb
 mov [fat_dest],edi
 cmp dword [fat_remaining],0
 je .last
 inc ebx
 dec edx
 jnz .sector
 mov eax,[fat_read_cluster]
 call fat_next
 jc .bad
 test eax,eax
 jnz .cluster
.bad:
 stc
 ret
.last:
 mov eax,[fat_read_cluster]
 call fat_next
 jc .bad
 test eax,eax
 jnz .bad
.done:
 mov eax,[fat_file_size]
 clc
 ret
align 4
fat_kind db 0
fat_mounted db 0
fat_opened db 0
align 4
fat_spc dd 0
fat_start dd 0
fat_size dd 0
fat_root dd 0
fat_root_secs dd 0
fat_root_entries dd 0
fat_entries_left dd 0
fat_first dd 0
fat_total dd 0
fat_clusters dd 0
fat_root_cluster dd 0
fat_name dd 0
fat_scan_lba dd 0
fat_scan_left dd 0
fat_scan_cluster dd 0
fat_budget dd 0
fat_file_cluster dd 0
fat_file_size dd 0
fat_remaining dd 0
fat_dest dd 0
fat_read_cluster dd 0
