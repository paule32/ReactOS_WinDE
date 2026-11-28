; Primary master, legacy ATA PIO, LBA28, one sector, read only.
; EAX=LBA, EDI=destination. CF error. All GPR preserved.
ata_read:
 pushad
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
