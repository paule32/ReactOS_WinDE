bits 16
org 0x8000
%ifndef STAGE
%define STAGE 30
%endif
%include "bootinfo.inc"
start:
 xor ax,ax
 mov ds,ax
 mov es,ax
 cld
 mov [bootdrive],dl
 call load_kernel
 jc fatal
%if STAGE >= 8
 call load_ramdisk
 jc fatal
%endif
%ifdef NATIVE28
 int 0x12
 cmp ax,480
 jb fatal
 call load_native
 jc fatal
%endif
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
 cmp byte [modeinfo+31],5
 jne fallback
 cmp byte [modeinfo+32],11
 jne fallback
 cmp byte [modeinfo+33],6
 jne fallback
 cmp byte [modeinfo+34],5
 jne fallback
 cmp byte [modeinfo+35],5
 jne fallback
 cmp byte [modeinfo+36],0
 jne fallback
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
 jnc .valid
 cmp word [map_count],0
 jne .done
 jmp fatal
.valid:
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
%if STAGE >= 30
menu db 'ReactOS DE Stage 30',13,10
%elif STAGE >= 29
menu db 'ReactOS DE Stage 29',13,10
%elif STAGE >= 28
menu db 'ReactOS DE Stage 28',13,10
%elif STAGE >= 27
menu db 'ReactOS DE Stage 27',13,10
%elif STAGE >= 26
menu db 'ReactOS DE Stage 26',13,10
%elif STAGE >= 25
menu db 'ReactOS DE Stage 25',13,10
%elif STAGE >= 24
menu db 'ReactOS DE Stage 24',13,10
%elif STAGE >= 23
menu db 'ReactOS DE Stage 23',13,10
%elif STAGE >= 22
menu db 'ReactOS DE Stage 22',13,10
%elif STAGE >= 21
menu db 'ReactOS DE Stage 21',13,10
%elif STAGE >= 20
menu db 'ReactOS DE Stage 20',13,10
%elif STAGE >= 19
menu db 'ReactOS DE Stage 19',13,10
%elif STAGE >= 18
menu db 'ReactOS DE Stage 18',13,10
%elif STAGE >= 17
menu db 'ReactOS DE Stage 17',13,10
%elif STAGE >= 16
menu db 'ReactOS DE Stage 16',13,10
%elif STAGE >= 15
menu db 'ReactOS DE Stage 15',13,10
%elif STAGE >= 14
menu db 'ReactOS DE Stage 14',13,10
%elif STAGE >= 13
menu db 'ReactOS DE Stage 13',13,10
%elif STAGE >= 12
menu db 'ReactOS DE Stage 12',13,10
%elif STAGE >= 11
menu db 'ReactOS DE Stage 11',13,10
%elif STAGE >= 10
menu db 'ReactOS DE Stage 10',13,10
%elif STAGE >= 9
menu db 'ReactOS DE Stage 9',13,10
%elif STAGE >= 8
menu db 'ReactOS DE Stage 8',13,10
%elif STAGE >= 7
menu db 'ReactOS DE Stage 7',13,10
%elif STAGE >= 6
menu db 'ReactOS DE Stage 6',13,10
%elif STAGE >= 5
menu db 'ReactOS DE Stage 5',13,10
%elif STAGE >= 4
menu db 'ReactOS DE Stage 4',13,10
%elif STAGE >= 3
menu db 'ReactOS DE Stage 3',13,10
%else
menu db 'ReactOS DE Stage 2',13,10
%endif
 db '1 - Text 80x25',13,10,'2 - VESA 800x600x16',13,10,0
vesa_error db 'VESA unavailable; text fallback.',13,10,0
mem_error db 'Kernel read, E820 or A20 failed.',0
bootdrive db 0
lba dw 17
load_off dw 0
map_count dw 0
graphics db 0
align 4
modeinfo times 256 db 0

; Kernel LBA 17..32 (Stages 2-5), 17..48 (6-8), 17..64 (9-15), 17..80 (16-22), 17..96 (23-27), 17..112 (28+).
; Fixed 1.44 MiB floppy geometry (also El Torito emulation).
bits 16
load_kernel:
.next:
 mov si,3
.retry:
 mov ax,[lba]
 xor dx,dx
 mov bx,18
 div bx
 mov cl,dl
 inc cl
 mov dh,al
 and dh,1
 shr ax,1
 mov ch,al
 mov dl,[bootdrive]
 mov ax,0x1000
 mov es,ax
 mov bx,[load_off]
 mov ax,0x0201
 push si
 int 0x13
 pop si
 jnc .ok
 xor ax,ax
 mov dl,[bootdrive]
 push si
 int 0x13
 pop si
 dec si
 jnz .retry
 stc
 ret
.ok:
 inc word [lba]
 add word [load_off],512
%if STAGE >= 28
 cmp word [lba],113
%elif STAGE >= 23
 cmp word [lba],97
%elif STAGE >= 16
 cmp word [lba],81
%elif STAGE >= 9
 cmp word [lba],65
%elif STAGE >= 6
 cmp word [lba],49
%else
 cmp word [lba],33
%endif
 jb .next
 xor ax,ax
 mov es,ax
 clc
 ret
%if STAGE >= 8
; Cache LBA 49..112 (Stage 8) or 65..128 (Stages 9-15), or 81..144 (Stages 16-22), or 97..160 (Stages 23-27), or 113..176 (Stage 28+), at 0x20000.
load_ramdisk:
 mov word [load_off],0
.next:
 mov si,3
.retry:
 mov ax,[lba]
 xor dx,dx
 mov bx,18
 div bx
 mov cl,dl
 inc cl
 mov dh,al
 and dh,1
 shr ax,1
 mov ch,al
 mov dl,[bootdrive]
 mov ax,0x2000
 mov es,ax
 mov bx,[load_off]
 mov ax,0x0201
 push si
 int 0x13
 pop si
 jnc .ok
 xor ax,ax
 mov dl,[bootdrive]
 push si
 int 0x13
 pop si
 dec si
 jnz .retry
 stc
 ret
.ok:
 inc word [lba]
 add word [load_off],512
%if STAGE >= 28
 cmp word [lba],177
%elif STAGE >= 23
 cmp word [lba],161
%elif STAGE >= 16
 cmp word [lba],145
%elif STAGE >= 9
 cmp word [lba],129
%else
 cmp word [lba],113
%endif
 jb .next
 xor ax,ax
 mov es,ax
 clc
 ret
%endif
%ifdef NATIVE28
; 128 sectors at LBA 177..304, physical 0x40000..0x4ffff.
load_native:
 mov word [load_off],0
.next:
 mov si,3
.retry:
 mov ax,[lba]
 xor dx,dx
 mov bx,18
 div bx
 mov cl,dl
 inc cl
 mov dh,al
 and dh,1
 shr ax,1
 mov ch,al
 mov dl,[bootdrive]
 mov ax,0x4000
 mov es,ax
 mov bx,[load_off]
 mov ax,0x0201
 push si
 int 0x13
 pop si
 jnc .ok
 xor ax,ax
 mov dl,[bootdrive]
 push si
 int 0x13
 pop si
 dec si
 jnz .retry
 stc
 ret
.ok:
 inc word [lba]
 add word [load_off],512
 cmp word [lba],305
 jb .next
 xor ax,ax
 mov es,ax
 clc
 ret
%endif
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
 mov edi,BI
 xor eax,eax
 mov ecx,BI_SIZE/4
 rep stosd
 mov dword [BI],BI_MAGIC
 mov dword [BI+4],BI_SIZE
 movzx eax,word [map_count]
 mov [BI+BI_COUNT],eax
 mov dword [BI+BI_MAP],MAP
 movzx eax,byte [bootdrive]
 mov [BI+BI_DRIVE],eax
 cmp byte [graphics],0
 jne .gfx
 mov dword [BI+BI_FB],0xb8000
 mov dword [BI+BI_PITCH],160
 mov dword [BI+BI_WIDTH],80
 mov dword [BI+BI_HEIGHT],25
 jmp .enter
.gfx:
 mov dword [BI+BI_VIDEO],1
 mov eax,[modeinfo+40]
 mov [BI+BI_FB],eax
 movzx eax,word [modeinfo+16]
 mov [BI+BI_PITCH],eax
 mov dword [BI+BI_WIDTH],800
 mov dword [BI+BI_HEIGHT],600
.enter:
 mov esi,BI
 jmp 0x08:KERNEL
times 8192-($-$$) db 0
