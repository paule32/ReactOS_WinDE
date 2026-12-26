; Read-only adapter catalog. Candidate != active driver.
; EAX index -> EAX record, CF invalid. 32-byte records.
video291_get:
 cmp eax,[video291_count]
 jae .bad
 shl eax,5
 add eax,video291_records
 clc
 ret
.bad: xor eax,eax
 stc
 ret
; Called once after PCI discovery, before any graphics initialization.
video291_init:
 pushad
 mov eax,[video255_count]
 cmp eax,VIDEO255_MAX
 jbe .count
 mov eax,VIDEO255_MAX
.count:
 mov [video291_count],eax
 mov dword [video291_preferred],-1
 mov dword [video291_active],0
 xor ebp,ebp
 xor ebx,ebx
.loop:
 cmp ebp,[video291_count]
 jae .done
 mov eax,ebp
 call video255_get_adapter
 jc .done
 mov esi,eax
 mov edi,ebp
 shl edi,5
 add edi,video291_records
 mov dword [edi],32
 mov eax,[esi]
 mov [edi+4],eax
 mov eax,[esi+4]
 mov [edi+8],eax
 mov eax,[esi+8]
 mov [edi+12],eax
 mov eax,[esi+12]
 mov [edi+16],eax
 mov dword [edi+20],0 ; broker service candidate
 mov dword [edi+24],0 ; priority
 mov dword [edi+28],0 ; verified capabilities (none)
 cmp eax,VIDEO255_BOCHS
 jne .vmware
 mov dword [edi+20],11
 mov dword [edi+24],300
 jmp .rank
.vmware:
 cmp eax,VIDEO255_VMWARE
 jne .virtio
 mov dword [edi+20],12
 mov dword [edi+24],200
 jmp .rank
.virtio:
 cmp eax,VIDEO255_VIRTIO
 jne .qxl
 mov dword [edi+20],13
 mov dword [edi+24],100
 jmp .rank
.qxl:
 cmp eax,VIDEO255_QXL
 jne .rank
 mov dword [edi+20],14
 mov dword [edi+24],50
.rank:
 mov eax,[edi+24]
 cmp eax,ebx
 jbe .next
 mov ebx,eax
 mov [video291_preferred],ebp
.next:
 inc ebp
 jmp .loop
.done:
 popad
 ret
; Only after successful gfx_init. No PCI identity inferred for BIOS LFB.
video291_boot_active:
 mov dword [video291_active],1
 ret
; EAX = active backend (0 none, 1 BIOS LFB), EDX = preferred candidate index.
video291_status:
 mov eax,[video291_active]
 mov edx,[video291_preferred]
 ret
align 4
video291_count dd 0
video291_preferred dd -1
video291_active dd 0
video291_records: times VIDEO255_MAX*32 db 0
