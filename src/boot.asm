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
 mov ax,0x0210 ; 16 sectors, all on first floppy track
 mov cx,2
 xor dh,dh
 mov dl,[drive]
 push di
 int 0x13
 pop di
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
times 510-($-$$) db 0
dw 0xaa55
