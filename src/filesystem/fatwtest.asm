fatw_selftest:
 call vfs_close
 mov esi,fw_test_name
 mov edi,fw_payload
 mov ecx,fw_payload_end-fw_payload
 call vfs_write
 jc .bad
 call vfs_write
 jnc .bad
 mov esi,fw_test_name
 call vfs_open
 jc .bad
 mov edi,0x28800
 mov ecx,512
 call vfs_read
 jc .bad
 cmp eax,fw_payload_end-fw_payload
 jne .bad
 mov esi,fw_payload
 mov edi,0x28800
 mov ecx,eax
 repe cmpsb
 jne .bad
 call vfs_close
 mov esi,fw_test_name
 call vfs_delete
 jc .bad
 call vfs_delete
 jnc .bad
 mov esi,fw_test_name
 call vfs_open
 jnc .bad
 mov esi,fw_test_name
 mov edi,fw_payload
 mov ecx,fw_payload_end-fw_payload
 call vfs_write
 jc .bad
 call vfs_delete
 jc .bad
 call fs_selftest
 jc .bad
 mov esi,fw_ok
 call debug_string
 clc
 ret
.bad:
 mov esi,fw_error
 call debug_string
 stc
 ret
fw_payload db 'ReactOS DE FAT12 write test',10

fw_payload_end:
fw_ok db 'FAT WRITE SELFTEST OK',10,0
fw_error db 'FAT WRITE SELFTEST ERROR',10,0
