bits 16
org 0x8000
MAP equ 0x5000
BITMAP equ 0x100000
LIMIT equ 0x10000000 ; manage first 256 MiB
PAGES equ LIMIT/4096

start:
 xor ax,ax
 mov ds,ax
 mov es,ax
 cld
 mov ax,3
 int 0x10
 mov si,menu
 call puts
.key:
 xor ax,ax
 int 0x16
 cmp al,'1'
 je text_mode
 cmp al,'2'
 jne .key
 mov ax,0x4f01
 mov cx,0x114
 mov di,modeinfo
 int 0x10
 cmp ax,0x004f
 jne fallback
 mov ax,[modeinfo]
 and ax,0x91
 cmp ax,0x91
 jne fallback
 cmp word [modeinfo+18],800
 jne fallback
 cmp word [modeinfo+20],600
 jne fallback
 cmp byte [modeinfo+25],16
 jne fallback
 cmp byte [modeinfo+27],6
 jne fallback
 cmp dword [modeinfo+40],0
 je fallback
 cmp word [modeinfo+16],1600
 jb fallback
 mov ax,0x4f02
 mov bx,0x4114
 int 0x10
 cmp ax,0x004f
 jne fallback
 mov byte [graphics],1
 jmp memory

fallback:
 mov ax,3
 int 0x10
 mov si,vesa_error
 call puts
 jmp memory

text_mode:
 mov ax,3
 int 0x10

memory:
 xor ax,ax
 mov es,ax
 xor ebx,ebx
 mov di,MAP
.next:
 mov dword [es:di+20],1
 mov eax,0xe820
 mov edx,0x534d4150
 mov ecx,24
 int 0x15
 jc fatal
 cmp eax,0x534d4150
 jne fatal
 cmp ecx,20
 jb fatal
 inc word [map_count]
 add di,24
 test ebx,ebx
 jz .done
 cmp word [map_count],128
 jb .next
 jmp fatal
.done:
 ; fast A20 gate, then verify aliasing
 in al,0x92
 or al,2
 and al,0xfe
 out 0x92,al
 call a20_test
 jnc .enabled
 mov ax,0x2401
 int 0x15
 call a20_test
 jc fatal
.enabled:
 cli
 lgdt [gdtr]
 mov eax,cr0
 or eax,1
 mov cr0,eax
 jmp 0x08:protected

fatal:
 mov ax,3
 int 0x10
 mov si,mem_error
 call puts
 cli
.halt: hlt
 jmp .halt

puts:
 lodsb
 test al,al
 jz .done
 mov ah,0x0e
 mov bx,7
 int 0x10
 jmp puts
.done: ret

a20_test:
 pushf
 cli
 push ds
 push es
 push ax
 xor ax,ax
 mov ds,ax
 dec ax
 mov es,ax
 mov al,[0x500]
 mov ah,[es:0x510]
 push ax
 mov byte [0x500],0
 mov byte [es:0x510],0xff
 cmp byte [0x500],0xff
 pop ax
 mov [es:0x510],ah
 mov [0x500],al
 je .off
 pop ax
 pop es
 pop ds
 popf
 clc
 ret
.off:
 pop ax
 pop es
 pop ds
 popf
 stc
 ret
align 8
gdt: dq 0,0x00cf9a000000ffff,0x00cf92000000ffff
gdtr: dw $-gdt-1
 dd gdt
menu db 'ReactOS DE',13,10,'1 - Text 80x25',13,10,'2 - VESA 800x600x16',13,10,0
vesa_error db 'VESA unavailable; text fallback.',13,10,0
mem_error db 'E820 or A20 failed.',0
map_count dw 0
graphics db 0
align 4
modeinfo times 256 db 0
bits 32

protected:
 mov ax,0x10
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov fs,ax
 mov gs,ax
 mov esp,0x7c00
 cld
 ; ensure bitmap storage lies entirely in usable RAM and no reserved overlap
 movzx ecx,word [map_count]
 mov esi,MAP
 xor ebp,ebp
.check:
 cmp dword [esi+4],0
 jne .skip
 mov eax,[esi]
 cmp eax,BITMAP+PAGES/8
 jae .skip
 mov edx,[esi+8]
 or edx,[esi+12]
 jz .skip
 mov edx,[esi]
 add edx,[esi+8]
 jc .high
 cmp dword [esi+12],0
 je .end
.high: mov edx,0xffffffff
.end:
 cmp edx,BITMAP
 jbe .skip
 test dword [esi+20],1
 jz .skip
 cmp dword [esi+16],1
 jne pm_fail
 cmp eax,BITMAP
 ja .skip
 cmp edx,BITMAP+PAGES/8
 jb .skip
 mov ebp,1
.skip:
 add esi,24
 dec ecx
 jnz .check
 test ebp,ebp
 jz pm_fail
 mov edi,BITMAP
 mov ecx,PAGES/32
 mov eax,-1
 rep stosd
 ; pass 1: free usable full pages; pass 2: reserve all overlapping nonusable pages
 mov ebp,1
 call map_pass
 xor ebp,ebp
 call map_pass
 ; reserve low memory and bitmap (first 2 MiB)
 mov edi,BITMAP
 mov ecx,16
 mov eax,-1
 rep stosd
 call alloc_page
 jc pm_fail
 mov [test_page],eax
 call free_page
 jc pm_fail
 pushad
 mov esi,stage1_text
 cmp byte [graphics],0
 je .debug
 mov esi,stage1_graphics
.debug:
 lodsb
 test al,al
 jz .debug_done
 out 0xe9,al
 jmp .debug
.debug_done:
 popad
 cmp byte [graphics],0
 jne draw
 mov esi,ready
 mov edi,0xb8000
 mov ah,0x0f
.print: lodsb
 test al,al
 jz halt
 stosw
 jmp .print

draw:
 ; green screen indicates successful initialization; honor pitch
 mov edi,[modeinfo+40]
 movzx edx,word [modeinfo+16]
 mov ebx,600
.row:
 push edi
 mov ecx,800
 mov ax,0x07e0
 rep stosw
 pop edi
 add edi,edx
 dec ebx
 jnz .row
 jmp halt

pm_fail:
 cmp byte [graphics],0
 jne halt
 mov dword [0xb8000],0x4f524f45
halt: cli
 hlt
 jmp halt

map_pass:
 movzx ecx,word [map_count]
 mov esi,MAP
.entry:
 push ecx
 test dword [esi+20],1
 jz .next
 cmp dword [esi+4],0
 jne .next
 mov eax,[esi]
 cmp eax,LIMIT
 jae .next
 mov edx,[esi+8]
 or edx,[esi+12]
 jz .next
 mov edx,eax
 add edx,[esi+8]
 jc .cap
 cmp dword [esi+12],0
 jne .cap
 cmp edx,LIMIT
 jbe .range
.cap: mov edx,LIMIT
.range:
 cmp dword [esi+16],1
 jne .reserved
 test ebp,ebp
 jz .next
 add eax,4095
 shr eax,12
 shr edx,12
 jmp .pages
.reserved:
 test ebp,ebp
 jnz .next
 shr eax,12
 add edx,4095
 shr edx,12
.pages:
 cmp eax,edx
 jae .next
 test ebp,ebp
 jz .set
 btr dword [BITMAP],eax
 jmp .advance
.set: bts dword [BITMAP],eax
.advance: inc eax
 jmp .pages
.next:
 add esi,24
 pop ecx
 dec ecx
 jnz .entry
 ret
; EAX = physical page address, CF on failure. Single-threaded only.
alloc_page:
 mov eax,512
.scan:
 cmp eax,PAGES
 jae .fail
 bts dword [BITMAP],eax
 jnc .found
 inc eax
 jmp .scan
.found: shl eax,12
 clc
 ret
.fail: xor eax,eax
 stc
 ret
; Only pass addresses returned by alloc_page, exactly once.
free_page:
 test eax,4095
 jnz .fail
 cmp eax,0x200000
 jb .fail
 cmp eax,LIMIT
 jae .fail
 shr eax,12
 btr dword [BITMAP],eax
 jnc .fail
 clc
 ret
.fail: stc
 ret
stage1_text db 'VIDEO=TEXT ReactOS DE Stage 1: PMM SELFTEST OK',10,0
stage1_graphics db 'VIDEO=GRAPHICS ReactOS DE Stage 1: PMM SELFTEST OK',10,0
ready db 'ReactOS DE: physical memory manager ready.',0
test_page dd 0
times 8192-($-$$) db 0
