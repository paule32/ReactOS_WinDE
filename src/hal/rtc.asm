%include "hal.inc"
; Stable raw snapshot: second, minute, hour, day, month, year, status B.
; BCD/binary and 12/24 hour encoded by status B. No century assumption.
rtc_snapshot:
 push ecx
 push esi
 mov ecx,100000
.wait:
 mov al,0x0a
 call cmos_read
 test al,0x80
 jz .read
 loop .wait
 stc
 jmp .done
.read:
 mov esi,rtc_indices
 mov ecx,7
.next:
 lodsb
 call cmos_read
 stosb
 loop .next
 mov al,0x0a
 call cmos_read
 test al,0x80
 jnz .unstable
 clc
 jmp .done
.unstable: stc
.done:
 pop esi
 pop ecx
 ret

rtc_read:
 pushad
 mov ebx,8
.retry:
 mov edi,rtc_data
 call rtc_snapshot
 jc .again
 mov edi,rtc_check
 call rtc_snapshot
 jc .again
 mov esi,rtc_data
 mov edi,rtc_check
 mov ecx,7
 repe cmpsb
 je .ok
.again:
 dec ebx
 jnz .retry
 popad
 stc
 ret
.ok:
 popad
 clc
 ret
rtc_indices db 0,2,4,7,8,9,0x0b
rtc_data times 7 db 0
rtc_check times 7 db 0
