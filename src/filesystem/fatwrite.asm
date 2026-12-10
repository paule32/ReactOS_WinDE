; Stage 23: bounded RAM FAT12 writer, exact embedded geometry only.
; All public calls preserve GPR, CF signals failure. Trusted kernel buffers.
; No open file allowed. Single CPU, IRQ exclusion, no physical disk writes.
%macro FW_ENTER 0
 pushfd
 cli
 pushad
 cld
%endmacro
%macro FW_RETURN 1
 popad
 popfd
 %1
 ret
%endmacro
FW_FAT equ 0x20200
FW_MIRROR equ 0x20400
FW_ROOT equ 0x20600

fw_check:
 cmp byte [block_device],0
 jne .bad
 cmp byte [fat_mounted],1
 jne .bad
 cmp byte [fat_opened],0
 jne .bad
 cmp byte [fat_kind],12
 jne .bad
 cmp dword [fat_spc],1
 jne .bad
 cmp dword [fat_start],1
 jne .bad
 cmp dword [fat_size],1
 jne .bad
 cmp dword [fat_root],3
 jne .bad
 cmp dword [fat_first],4
 jne .bad
 cmp dword [fat_total],64
 jne .bad
 cmp dword [fat_root_entries],16
 jne .bad
 push esi
 push edi
 push ecx
 mov esi,FW_FAT
 mov edi,FW_MIRROR
 mov ecx,128
 repe cmpsd
 pop ecx
 pop edi
 pop esi
 jne .bad
 clc
 ret
.bad: stc
 ret
; EAX cluster -> EDX raw 12-bit entry, EBX byte offset.
fw_get:
 mov ebx,eax
 shr ebx,1
 add ebx,eax
 movzx edx,word [FW_FAT+ebx]
 test eax,1
 jz .even
 shr edx,4
.even: and edx,0xfff
 ret
; EAX cluster, ECX new value. Preserve neighboring nibble, mirror both FATs.
fw_set:
 call fw_get
 movzx edx,word [FW_FAT+ebx]
 test eax,1
 jz .even
 and edx,0xf
 shl ecx,4
 jmp .store
.even: and edx,0xf000
.store:
 or edx,ecx
 mov [FW_FAT+ebx],dx
 mov [FW_MIRROR+ebx],dx
 ret
; ESI 11-byte canonical uppercase short name. Restrict writes to dedicated file.
fw_name:
 push esi
 push edi
 push ecx
 mov edi,fw_test_name
 mov ecx,11
 repe cmpsb
 pop ecx
 pop edi
 pop esi
 jne .bad
 clc
 ret
.bad: stc
 ret
; ESI name, EDI source, ECX length 1..512. Create only, no overwrite.
vfs_write:
fat_create:
 FW_ENTER
 call fw_check
 jc .bad
 call fw_name
 jc .bad
 test ecx,ecx
 jz .bad
 cmp ecx,512
 ja .bad
 mov [fw_source],edi
 mov [fw_length],ecx
 mov ebp,FW_ROOT
 xor edi,edi
.scan:
 cmp byte [ebp],0
 je .end_slot
 cmp byte [ebp],0xe5
 je .deleted
 push esi
 push edi
 mov edi,ebp
 mov ecx,11
 repe cmpsb
 pop edi
 pop esi
 je .bad
 jmp .next
.deleted:
 test edi,edi
 jnz .next
 mov edi,ebp
.next:
 add ebp,32
 cmp ebp,FW_ROOT+512
 jb .scan
 jmp .slot
.end_slot:
 test edi,edi
 jnz .slot
 mov edi,ebp
.slot:
 test edi,edi
 jz .bad
 mov [fw_slot],edi
 mov eax,2
.find:
 call fw_get
 test edx,edx
 jz .found
 inc eax
 cmp eax,62
 jb .find
 jmp .bad
.found:
 mov [fw_cluster],eax
 call fat_cluster_lba
 jc .bad
 shl eax,9
 lea edi,[eax+0x20000]
 push edi
 xor eax,eax
 mov ecx,128
 rep stosd
 pop edi
 mov esi,[fw_source]
 mov ecx,[fw_length]
 rep movsb
 mov eax,[fw_cluster]
 mov ecx,0xfff
 call fw_set
 mov edi,[fw_slot]
 push edi
 xor eax,eax
 mov ecx,8
 rep stosd
 pop edi
 mov esi,fw_test_name
 mov ecx,11
 rep movsb
 mov byte [edi],0x20
 mov eax,[fw_cluster]
 mov [edi+15],ax
 mov eax,[fw_length]
 mov [edi+17],eax
 FW_RETURN clc
.bad: FW_RETURN stc
; ESI name. Delete only dedicated single-cluster regular file.
vfs_delete:
fat_delete:
 FW_ENTER
 call fw_check
 jc .bad
 call fw_name
 jc .bad
 mov ebp,FW_ROOT
.scan:
 cmp byte [ebp],0
 je .bad
 cmp byte [ebp],0xe5
 je .next
 push esi
 mov edi,ebp
 mov ecx,11
 repe cmpsb
 pop esi
 je .found
.next:
 add ebp,32
 cmp ebp,FW_ROOT+512
 jb .scan
 jmp .bad
.found:
 cmp byte [ebp+11],0x20
 jne .bad
 cmp dword [ebp+28],512
 ja .bad
 cmp dword [ebp+28],0
 je .bad
 movzx eax,word [ebp+26]
 call fat_cluster_lba
 jc .bad
 movzx eax,word [ebp+26]
 call fw_get
 cmp edx,0xff8
 jb .bad
 xor ecx,ecx
 call fw_set
 mov byte [ebp],0xe5
 FW_RETURN clc
.bad: FW_RETURN stc
fw_source dd 0
fw_length dd 0
fw_slot dd 0
fw_cluster dd 0
fw_test_name db 'WRITE   TXT'
