bits 32
org 0x10000
%ifndef STAGE
%define STAGE 3
%endif
%include "bootinfo.inc"
start:
 cld
 cmp esi,BI
 jne fatal
 cmp dword [esi],BI_MAGIC
 jne fatal
 cmp dword [esi+4],BI_SIZE
 jne fatal
%if STAGE >= 3
 call idt_init
 call idt_selftest
 jc fatal
%endif
 call pmm_init
 jc fatal
 call alloc_page
 jc fatal
 mov [page_a],eax
 call alloc_page
 jc fatal
 cmp eax,[page_a]
 je fatal
 mov [page_b],eax
 mov edi,eax
 mov dword [edi],0x12345678
 cmp dword [edi],0x12345678
 jne fatal
 mov eax,[page_a]
 call free_page
 jc fatal
 mov eax,[page_a]
 call free_page
 jnc fatal
 mov eax,0x10000
 call free_page
 jnc fatal
 call alloc_page
 jc fatal
 cmp eax,[page_a]
 jne fatal
 call free_page
 jc fatal
 mov eax,[page_b]
 call free_page
 jc fatal
 mov eax,[pmm_free]
 cmp eax,[pmm_total]
 jne fatal
 mov esi,video_text
 cmp dword [BI+BI_VIDEO],1
 jne .report
 mov esi,video_graphics
.report:
 call debug_string
%ifdef TEST_FAULT
 ; Genuine #GP: invalid selector outside the GDT.
 mov ax,0x18
 mov ds,ax
%endif
 mov esi,ready
 call debug_string
 cmp dword [BI+BI_VIDEO],1
 je .gfx
 mov edi,0xb8000
 mov esi,ready
 call text_string
 add edi,160
 mov esi,pages_msg
 call text_string
 mov eax,[pmm_free]
 call hex32
 jmp halt
.gfx:
 mov ax,0x07e0
 call fill_screen
 jmp halt
fatal:
 mov esi,failed
 call debug_string
 cmp dword [BI+BI_VIDEO],1
 je .red
 mov edi,0xb8000
 mov esi,failed
 call text_string
 jmp halt
.red:
 mov ax,0xf800
 call fill_screen
halt:
 cli
 hlt
 jmp halt
text_string:
 mov ah,0x0f
.next:
 lodsb
 test al,al
 jz .done
 stosw
 jmp .next
.done: ret
hex32:
 mov edx,eax
 mov ecx,8
.next:
 rol edx,4
 mov eax,edx
 and eax,15
 mov al,[digits+eax]
 mov ah,0x0f
 stosw
 loop .next
 ret
fill_screen:
 mov edi,[BI+BI_FB]
 mov edx,[BI+BI_PITCH]
 mov ebx,600
.row:
 push edi
 mov ecx,800
 rep stosw
 pop edi
 add edi,edx
 dec ebx
 jnz .row
 ret
debug_string:
.next:
 lodsb
 test al,al
 jz .done
 out 0xe9,al
 jmp .next
.done: ret
video_text db 'VIDEO=TEXT ',0
video_graphics db 'VIDEO=GRAPHICS ',0
%if STAGE >= 3
ready db 'ReactOS DE Stage 3: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 3: PMM ERROR',0
%else
ready db 'ReactOS DE Stage 2: PMM SELFTEST OK',0
failed db 'ReactOS DE Stage 2: PMM ERROR',0
%endif
pages_msg db 'Free pages (hex): ',0
digits db '0123456789ABCDEF'
page_a dd 0
page_b dd 0
%include "pmm.asm"
%if STAGE >= 3
%include "idt.asm"
%endif
times 8192-($-$$) db 0
