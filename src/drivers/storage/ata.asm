; Primary master, legacy ATA PIO, LBA28, one sector, read only.
; EAX=LBA, EDI=destination. CF error. All GPR preserved.
ata_read:
 pushad
%ifdef SHELL54
 cmp byte [ul_disk_pending370],0
 je .select
 call ul_ftp_disk_fence370
 mov dx,0x3f6
 in al,dx
 cmp al,0xff
 je .restore_lba
 test al,0x88
 jnz .bad
.restore_lba:
 mov eax,[esp+28]
.select:
%endif
 cmp eax,0x0fffffff
 ja .bad
 mov ebx,eax
 mov dx,0x1f6
 shr eax,24
 or al,0xe0
 out dx,al
 mov dx,0x3f6
 in al,dx
 in al,dx
 in al,dx
 in al,dx
 mov ecx,0x100000
.wait_ready:
 in al,dx
 cmp al,0xff
 je .bad
 test al,al
 jz .bad
 test al,0x80
 jnz .retry
 test al,0x40
 jnz .setup
.retry:
 loop .wait_ready
 jmp .bad
.setup:
 mov dx,0x1f2
 mov al,1
 out dx,al
 inc dx
 mov eax,ebx
 out dx,al
 inc dx
 shr eax,8
 out dx,al
 inc dx
 shr eax,8
 out dx,al
 mov dx,0x1f7
 mov al,0x20
 out dx,al
 mov dx,0x3f6
 in al,dx
 in al,dx
 in al,dx
 in al,dx
 mov ecx,0x100000
.wait_data:
 in al,dx
 test al,0x80
 jnz .again
 test al,0x21
 jnz .bad
 test al,8
 jnz .read
.again:
 loop .wait_data
 jmp .bad
.read:
 mov dx,0x1f0
 mov ecx,256
 cld
 rep insw
 mov dx,0x1f7
 mov ecx,0x100000
.finish:
 in al,dx
 test al,0x80
 jnz .finish_retry
 test al,0x29
 jnz .bad
 popad
 clc
 ret
.finish_retry:
 loop .finish
.bad:
 popad
 stc
 ret

%if STAGE >= 30
; Called only before storage I/O at boot or after a failed read-only boot
; probe. Confirm DRQ persists with BSY, DF and ERR clear. CF reports that
; the one permitted primary channel reset was performed.
ata_boot_recover381:
 pushad
 cmp byte [ata_boot_reset381],0
 jne .done
 mov dx,0x3f6
 in al,dx
 and al,0xa9
 cmp al,8
 jne .done
 pushfd
 sti
 call ata_boot_delay381
 in al,dx
 and al,0xa9
 cmp al,8
 jne .restore
 mov byte [ata_boot_reset381],1
 mov al,6                   ; SRST + nIEN
 out dx,al
 call ata_boot_delay381
 mov al,2                   ; Release SRST, retain polled mode (nIEN).
 out dx,al
 call ata_boot_delay381
 popfd
 mov esi,ata_boot_reset_msg381
 call debug_string
 popad
 stc
 ret
.restore:
 popfd
.done:
 popad
 clc
 ret

; Two PIT ticks guarantee at least one full 10 ms interval after the call.
; Bound the wait in case the timer ceases to deliver interrupts.
ata_boot_delay381:
 mov ebx,[timer_ticks]
 mov ecx,0x1000000
.wait:
 mov eax,[timer_ticks]
 sub eax,ebx
 cmp eax,2
 jae .done
 loop .wait
.done:
 ret

ata_boot_reset381 db 0
ata_boot_reset_msg381 db 'ATA381 PRIMARY IDE RESET AFTER STALE BOOT DRQ',10,0
%endif
