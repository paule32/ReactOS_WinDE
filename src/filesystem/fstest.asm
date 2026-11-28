; Test the embedded volume, then optional ATA test disk if present.
fs_selftest:
 mov byte [block_device],0
 call .volume
 jc .bad
 cmp byte [fat_kind],12
 jne .bad
 mov esi,fs_ram_ok
 call debug_string
 ; ATA optional: if no first sector readable, skip. If present, require valid FAT.
 mov byte [block_device],1
 xor eax,eax
 mov edi,FAT_DATA
 call block_read
 jc .skip
 ; Only auto-test our generated volumes, not an arbitrary attached disk.
 cmp dword [FAT_DATA+3],'REAC'
 jne .skip
 cmp dword [FAT_DATA+7],'TOSD'
 jne .skip
 call .volume
 jc .bad
 mov esi,fs_ata12
 cmp byte [fat_kind],12
 je .report
 mov esi,fs_ata16
 cmp byte [fat_kind],16
 je .report
 mov esi,fs_ata32
.report:
 call debug_string
.skip:
 mov byte [block_device],0
 call vfs_mount
 jc .bad
 mov esi,fs_ok
 call debug_string
 clc
 ret
.bad:
 mov esi,fs_error
 call debug_string
 stc
 ret
.volume:
 call vfs_mount
 jc .fail
 mov esi,fs_missing
 call vfs_open
 jnc .fail
 mov esi,fs_name
 call vfs_open
 jc .fail
 mov edi,0x28800
 mov ecx,699
 call vfs_read
 jnc .fail
 mov edi,0x28800
 mov ecx,700
 call vfs_read
 jc .fail
 cmp eax,700
 jne .fail
 mov esi,0x28800
 mov ecx,700
 xor eax,eax
.check:
 cmp byte [esi],al
 jne .fail
 inc esi
 inc eax
 cmp eax,251
 jb .next
 xor eax,eax
.next:
 loop .check
 call vfs_close
 mov edi,0x28800
 mov ecx,700
 call vfs_read
 jnc .fail
 clc
 ret
.fail:
 stc
 ret
fs_name db 'HELLO   TXT'
fs_missing db 'MISSING TXT'
fs_ram_ok db 'RAM FAT12 OK',10,0
fs_ata12 db 'ATA FAT12 OK',10,0
fs_ata16 db 'ATA FAT16 OK',10,0
fs_ata32 db 'ATA FAT32 OK',10,0
fs_ok db 'FS SELFTEST OK',10,0
fs_error db 'FS SELFTEST ERROR',10,0
