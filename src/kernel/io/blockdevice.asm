; EAX=LBA, EDI=512-byte destination. Preserve all GPR.
; device 0: loader-cached FAT12 volume; 1: ATA primary master.
block_read:
 cmp byte [block_device],1
 je ata_read
 cmp eax,64
 jae .bad
 pushad
 shl eax,9
 lea esi,[eax+0x20000]
 mov ecx,128
 cld
 rep movsd
 popad
 clc
 ret
.bad:
 stc
 ret
block_device db 0
%if STAGE >= 23
; EAX=LBA, ESI=512-byte source. RAM only; boot sector protected.
block_write:
 cmp byte [block_device],0
 jne .bad
 test eax,eax
 jz .bad
 cmp eax,64
 jae .bad
 pushfd
 cli
 pushad
 shl eax,9
 lea edi,[eax+0x20000]
 mov ecx,128
 cld
 rep movsd
 popad
 popfd
 clc
 ret
.bad: stc
 ret
%endif
