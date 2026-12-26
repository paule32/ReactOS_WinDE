; Boot monitor catalog, logical coordinates only. 28-byte records.
video293_boot:
 pushad
 mov eax,[gfx_width]
 mov edx,[gfx_height]
 test eax,eax
 jz .done
 test edx,edx
 jz .done
 mov [video293_records+8],eax
 mov [video293_records+12],edx
 mov dword [video293_records+16],-1 ; BIOS adapter identity unknown
 mov dword [video293_records+24],1 ; primary
 mov dword [video293_count],1
.done:
 popad
 ret
; EAX index -> EAX record, CF invalid. Read-only kernel pointer.
video293_get:
 cmp eax,[video293_count]
 jae .bad
 imul eax,28
 add eax,video293_records
 clc
 ret
.bad:
 xor eax,eax
 stc
 ret
align 4
video293_count dd 0
video293_records: times 16*28 db 0
