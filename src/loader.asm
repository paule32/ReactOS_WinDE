bits 16
org 0x8000
%ifndef STAGE
%define STAGE 30
%endif
%include "bootinfo.inc"
%include "bootlayout.inc"

start:
 xor ax,ax
 mov ds,ax
 mov es,ax
 cld
 mov [bootdrive],dl
%if STAGE >= 30
 ; Check the complete conventional-memory staging window before writing.
 push ds
 int 0x12
 pop ds
 cmp ax,RAMDISK_STAGE_END/1024
 jb fatal
%endif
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
%if STAGE >= 30
%include "boot2_menu.inc"

text_mode:
 mov byte [graphics],0
 mov byte [boottarget],BOOT_TARGET_TEXTUI
 mov ax,3
 int 0x10
 jmp memory

desktop_mode:
 mov byte [boottarget],BOOT_TARGET_DESKTOP
 jmp try_graphics

c64_mode:
 mov byte [boottarget],BOOT_TARGET_C64
%ifdef NATIVE28
 call load_c64_rom
 jc menu_c64_error
%endif
 jmp try_graphics

amiga_mode:
 mov byte [boottarget],BOOT_TARGET_AMIGA
%ifdef NATIVE28
 call load_amiga_png
 jc menu_asset_error
%endif
 ; fall through
try_graphics:
 push ds
 pop es
 mov ax,0x4f01
 mov cx,0x114
 mov di,modeinfo
 int 0x10
 cmp ax,0x004f
 jne menu_vesa_error
 mov ax,[modeinfo]
 and ax,0x91
 cmp ax,0x91
 jne menu_vesa_error
 cmp word [modeinfo+18],800
 jne menu_vesa_error
 cmp word [modeinfo+20],600
 jne menu_vesa_error
 cmp byte [modeinfo+25],16
 jne menu_vesa_error
 cmp byte [modeinfo+27],6
 jne menu_vesa_error
 cmp dword [modeinfo+40],0
 je menu_vesa_error
 cmp byte [modeinfo+31],5
 jne menu_vesa_error
 cmp byte [modeinfo+32],11
 jne menu_vesa_error
 cmp byte [modeinfo+33],6
 jne menu_vesa_error
 cmp byte [modeinfo+34],5
 jne menu_vesa_error
 cmp byte [modeinfo+35],5
 jne menu_vesa_error
 cmp byte [modeinfo+36],0
 jne menu_vesa_error
 cmp word [modeinfo+16],1600
 jb menu_vesa_error
%if STAGE >= 30
 cmp dword [modeinfo+40],0x200000
 jb menu_vesa_error
 movzx eax,word [modeinfo+16]
 imul eax,600
 dec eax
 add eax,[modeinfo+40]
 jc menu_vesa_error
%endif
 mov ax,0x4f02
 mov bx,0x4114
 int 0x10
 cmp ax,0x004f
 jne menu_vesa_error
 mov byte [graphics],1
 jmp memory

menu_c64_error:
 mov si,c64_asset_error
 jmp menu_error_common
menu_asset_error:
 mov si,amiga_asset_error
 jmp menu_error_common
menu_vesa_error:
 mov si,vesa_error
menu_error_common:
 push si
 mov ax,3
 int 0x10
 mov ah,1
 mov cx,0x2607
 int 0x10
 call boot_menu_draw
 call ui_text_init
 mov di,(17*80+16)*2
 mov ah,0x4f
 pop si
 call ui_puts_at
.wait:
 call show_time
 mov ah,1
 int 0x16
 jnz .read
 sti
 hlt
 jmp .wait
.read:
 xor ax,ax
 int 0x16
 call boot_menu_draw
 jmp main_bootmenu_loop

%else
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
%if STAGE >= 30
 ; Validate the entire physical range before the protected-mode clear.
 cmp dword [modeinfo+40],4096
 jb fallback
 movzx eax,word [modeinfo+16]
 imul eax,600
 dec eax
 add eax,[modeinfo+40]
 jc fallback
%endif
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
%endif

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
%if STAGE >= 30
 ; E820 must cover the entire high destination and contain no conflicting
 ; reserved entry. Validate before the first write above 1 MiB.
 call kernel_range_usable
 jc fatal
%endif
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

%if STAGE >= 30
; Check a single covering usable E820 record, reject any overlapping
; reserved record. Zero-length and disabled records do not describe RAM.
; 32-bit arithmetic with saturation for lengths extending above 4 GiB.
kernel_range_usable:
 pushad
 movzx ecx,word [map_count]
 test ecx,ecx
 jz .bad
 cmp ecx,128
 ja .bad
 mov esi,MAP
 xor ebp,ebp
.next:
 test dword [esi+20],1
 jz .skip
 cmp dword [esi+4],0
 jne .skip
 mov eax,[esi]
 cmp eax,KERNEL_END
 jae .skip
 mov edx,[esi+8]
 or edx,[esi+12]
 jz .skip
 mov edx,eax
 add edx,[esi+8]
 jc .high
 cmp dword [esi+12],0
 je .end
.high:
 mov edx,0xffffffff
.end:
 cmp edx,KERNEL_BASE
 jbe .skip
 cmp dword [esi+16],1
 jne .bad
 cmp eax,KERNEL_BASE
 ja .skip
 cmp edx,KERNEL_END
 jb .skip
 mov ebp,1
.skip:
 add esi,24
 dec ecx
 jnz .next
 test ebp,ebp
 jz .bad
 popad
 clc
 ret
.bad:
 popad
 stc
 ret
%endif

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
vesa_error db 'VESA 800x600x16 unavailable. Press any key.',0
c64_asset_error db 'C64 ROM read/memory error. Press any key.',0
amiga_asset_error db 'Amiga PNG read/memory error. Press any key.',0
mem_error db 'Kernel read, E820 or A20 failed.',0
%else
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
%endif
bootdrive db 0
lba dw KERNEL_LBA
load_off dw 0
map_count dw 0
graphics db 0
%if STAGE >= 30
boottarget db BOOT_TARGET_TEXTUI
%endif
align 4
modeinfo times 256 db 0

; Kernel disk range: KERNEL_LBA .. FAT_LBA-1.
; Stage 30: stage in conventional RAM, then relocate after A20/PM entry.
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
%if STAGE >= 30
 ; One 512-byte sector per paragraph window. BX stays zero, and ES
 ; advances by 32 paragraphs per sector, including the 64 KiB crossings.
 mov ax,[lba]
 sub ax,KERNEL_LBA
 shl ax,5
 add ax,KERNEL_STAGE_BASE/16
 mov es,ax
 xor bx,bx
%else
 mov ax,KERNEL_STAGE_BASE/16
 mov es,ax
 mov bx,[load_off]
%endif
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
%if STAGE < 30
 add word [load_off],512
%endif
 cmp word [lba],FAT_LBA
 jb .next
 xor ax,ax
 mov es,ax
 clc
 ret
%if STAGE >= 8
; Cache 64 FAT12 sectors; Stage 30 stages them outside the kernel image.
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
 mov ax,RAMDISK_STAGE_BASE/16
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
 cmp word [lba],NATIVE_LBA
 jb .next
 xor ax,ax
 mov es,ax
 clc
 ret
%endif
%ifdef NATIVE28
; 128 sectors at NATIVE_LBA, physical 0x40000..0x4ffff.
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
 mov ax,NATIVE_LOAD_BASE/16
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
 cmp word [lba],NATIVE_END_LBA
 jb .next
 xor ax,ax
 mov es,ax
 clc
 ret
%endif
%if STAGE >= 30
%ifdef NATIVE28
; Only target 4 loads the original compressed PNG. Conventional memory is
; checked first; each CHS sector has its own paragraph-aligned DMA window.
; Load the C64 ROM from its own fixed disk slot into the same RAM used
; by the mutually exclusive Amiga splash. Nine sectors include the header.
load_c64_rom:
 pusha
 push es
 push ds
 int 0x12
 pop ds
 cmp ax,(C64_ROM_BASE+C64_ROM_SECTORS*512+1023)/1024
 jb .bad
 mov word [amiga_lba],C64_ROM_LBA
 mov word [amiga_seg],C64_ROM_BASE/16
 mov word [amiga_left],C64_ROM_SECTORS
.next:
 call amiga_read_sector
 jc .bad
 inc word [amiga_lba]
 add word [amiga_seg],32
 dec word [amiga_left]
 jnz .next
 mov ax,C64_ROM_BASE/16
 mov es,ax
 cmp dword [es:0],C64_ROM_MAGIC
 jne .bad
 cmp dword [es:4],C64_ROM_BYTES
 jne .bad
 pop es
 popa
 clc
 ret
.bad:
 pop es
 popa
 stc
 ret

load_amiga_png:
 pusha
 push es
 push ds
 int 0x12
 pop ds
 cmp ax,AMIGA_PNG_END/1024
 jb .bad
 mov word [amiga_lba],AMIGA_PNG_LBA
 mov word [amiga_seg],AMIGA_PNG_BASE/16
 call amiga_read_sector
 jc .bad
 mov ax,[amiga_seg]
 mov es,ax
 cmp dword [es:0],AMIGA_PNG_MAGIC
 jne .bad
 mov eax,[es:4]
 cmp eax,45
 jb .bad
 cmp eax,AMIGA_PNG_MAX
 ja .bad
 add eax,8+511
 shr eax,9
 mov [amiga_left],ax
.next:
 dec word [amiga_left]
 jz .ok
 inc word [amiga_lba]
 add word [amiga_seg],32
 call amiga_read_sector
 jnc .next
.bad:
 pop es
 popa
 stc
 ret
.ok:
 pop es
 popa
 clc
 ret

amiga_read_sector:
 mov si,3
.retry:
 mov ax,[amiga_lba]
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
 mov ax,[amiga_seg]
 mov es,ax
 xor bx,bx
 mov ax,0x0201
 push si
 push ds
 int 0x13
 pop ds
 pop si
 jnc .ok
 xor ax,ax
 mov dl,[bootdrive]
 push si
 push ds
 int 0x13
 pop ds
 pop si
 dec si
 jnz .retry
 stc
 ret
.ok:
 clc
 ret
amiga_lba dw 0
amiga_seg dw 0
amiga_left dw 0
%endif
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
%if STAGE >= 30
 movzx eax,byte [boottarget]
 mov [BI+BI_TARGET],eax
%endif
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
%if STAGE >= 30
 ; VBE mode set did not request preservation. Explicitly clear the visible
 ; RGB565 area in protected mode, before any kernel initialization.
 call boot_clear_graphics
%endif
.enter:
%if STAGE >= 30
 ; Both disk payloads are staged in disjoint low-memory windows.
 ; Copy the kernel FIRST, then restore FAT12 over the old staging area.
 call boot_relocate_payloads
%endif
 mov esi,BI
 jmp 0x08:KERNEL
%if STAGE >= 30
; 32-bit flat segments, A20 verified, paging not yet enabled.
boot_relocate_payloads:
 pushad
 cld
 mov esi,KERNEL_STAGE_BASE
 mov edi,KERNEL_BASE
 mov ecx,KERNEL_BYTES/4
 rep movsd
 ; The old low window also covers scratch, registry and PMM memory.
 ; Clear it before restoring FAT12 so none of those users see kernel bytes.
 xor eax,eax
 mov edi,KERNEL_STAGE_BASE
 mov ecx,KERNEL_BYTES/4
 rep stosd
 mov esi,RAMDISK_STAGE_BASE
 mov edi,RAMDISK_BASE
 mov ecx,RAMDISK_SECTORS*DISK_SECTOR_BYTES/4
 rep movsd
 mov edi,RAMDISK_STAGE_BASE
 mov ecx,RAMDISK_SECTORS*DISK_SECTOR_BYTES/4
 rep stosd
 popad
 ret

; Physical VESA LFB is accessible here (paging is not enabled yet).
; Honor BIOS pitch; never write into the row padding.
boot_clear_graphics:
 pushad
 mov edi,[BI+BI_FB]
 mov edx,[BI+BI_PITCH]
 mov ebx,600
 xor eax,eax
 cld
.row:
 push edi
 mov ecx,400
 rep stosd
 pop edi
 add edi,edx
 dec ebx
 jnz .row
 popad
 ret
%endif

times 8192-($-$$) db 0
