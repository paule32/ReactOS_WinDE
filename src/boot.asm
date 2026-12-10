bits 16
org 0x7c00
jmp 0:start

start:
 cli
 xor ax,ax
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov sp,0x7c00
 sti
 cld
 mov [drive],dl
 mov di,3
.retry:
 xor ax,ax
 mov es,ax
 mov bx,0x8000
%ifdef USB_BOOT68
 mov word [dap_count],16
 mov si,dap68
 mov ah,0x42
 mov dl,[drive]
 push di
 int 0x13
 pop di
%else
 mov ax,0x0210 ; 16 sectors, all on first floppy track
 mov cx,2
 xor dh,dh
 mov dl,[drive]
 push di
 int 0x13
 pop di
%endif
 jnc .ok
 xor ax,ax
 mov dl,[drive]
 push di
 int 0x13
 pop di
 dec di
 jnz .retry
 mov si,error
.print:
 lodsb
 test al,al
 jz .halt
 mov ah,0x0e
 mov bx,7
 int 0x10
 jmp .print
.halt:
 cli
 hlt
 jmp .halt
.ok:
 mov dl,[drive]
 jmp 0:0x8000
drive db 0
error db 'Boot read error',0
%ifdef USB_BOOT68
align 4, db 0
dap68 db 16,0
dap_count dw 16
 dw 0x8000,0
 dq 1
 times 446-($-$$) db 0
 times 64 db 0
%endif
times 510-($-$$) db 0
dw 0xaa55
