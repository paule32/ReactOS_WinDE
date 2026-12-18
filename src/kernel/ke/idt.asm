; IA-32 interrupt gates, ring 0, flat GDT. IRQs remain disabled.
; Stack at common entry: vector, error, EIP, CS, EFLAGS.
idt_init:
 pushad
 mov esi,idt_stubs
 mov edi,idt_table
 mov ecx,256
.next:
 lodsd
 mov [edi],ax
 mov word [edi+2],0x08
 mov word [edi+4],0x8e00
 shr eax,16
 mov [edi+6],ax
 add edi,8
 loop .next
 lidt [idtr]
 popad
 ret

idt_selftest:
 mov byte [idt_seen],0
 int3
.return:
 cmp byte [idt_seen],1
 jne .bad
 mov esi,idt_ok
 call debug_string
 clc
 ret
.bad: stc
 ret

%macro ISR 1
isr_%1:
 ; Only architectural error-code exceptions supported by this IA-32 kernel.
 %if %1 != 8 && %1 != 10 && %1 != 11 && %1 != 12 && %1 != 13 && %1 != 14 && %1 != 17 && %1 != 21 && %1 != 29 && %1 != 30
 push dword 0
 %endif
 push dword %1
 jmp idt_common
%endmacro
%assign n 0
%rep 32
 ISR n
 %assign n n+1
%endrep
isr_unexpected:
 push dword 0
 push dword 255
 jmp idt_common

idt_common:
 cli
 cld
 pushad
%ifdef USERLAND_TEST50
 ; SS is kernel SS even if a ring-3 program changed DS to a null selector.
 cmp byte [ss:ul_boot_active50],1
 jne .ul_legacy
 cmp dword [esp+44],0x1b
 jne .ul_legacy
 mov ax,0x10
 mov ds,ax
 mov es,ax
 mov fs,ax
 mov gs,ax
%ifdef SHELL54
 ; Stage 144: resume genuine swapped heap pages. The C callback runs on
 ; kernel CR3; all other user exceptions keep the original abort path.
 cmp dword [esp+32],14
 jne .ul_abort
 cmp dword [ul_boot_module50+4],3
 jne .ul_abort
 mov edx,[esp+36]
 mov eax,edx
 and eax,13
 cmp eax,4
 jne .ul_abort
 mov ecx,cr2
 mov ebx,cr3
 mov eax,[page_directory]
 mov cr3,eax
 mov ebp,esp
 and esp,-16
 sub esp,8
 push edx
 push ecx
 call [ul_boot_module50+20]
 mov esp,ebp
 mov cr3,ebx
 test eax,eax
 jz .ul_abort
 mov ax,0x23
 mov ds,ax
 mov es,ax
 mov fs,ax
 mov gs,ax
 jmp .resume
.ul_abort:
%endif
 mov eax,[esp+32]
 or eax,0xc0000000
 push eax
 call [ul_boot_module50+12] ; restores interrupted kernel continuation
 jmp halt
.ul_legacy:
%endif
%if STAGE >= 5
 cmp dword [esp+32],14
 jne .breakpoint
 mov ebp,esp
%if STAGE >= 16
 cmp byte [user_active],1
 jne .kernel_pf
 call user_pf_probe
 jc .fatal
 jmp .resume
.kernel_pf:
%endif
 call pagefault_probe_handler
 jc .fatal
 jmp .resume
.breakpoint:
%endif
 ; pushad adds 32 bytes. Only our deliberate INT3 may return.
 cmp dword [esp+32],3
 jne .fatal
 cmp dword [esp+40],idt_selftest.return
 jne .fatal
 mov byte [idt_seen],1
.resume:
 popad
 add esp,8
 iretd
.fatal:
 mov ebp,esp
 mov esi,stop_msg
 call debug_string
 mov eax,[ebp+32]
 call debug_hex32
 mov esi,error_msg
 call debug_string
 mov eax,[ebp+36]
 call debug_hex32
 mov esi,eip_msg
 call debug_string
 mov eax,[ebp+40]
 call debug_hex32
 mov esi,cr2_msg
 call debug_string
 mov eax,cr2
 call debug_hex32
 mov esi,newline
 call debug_string
 cmp dword [BI+BI_VIDEO],1
 je .blue
 mov edi,0xb8000
 mov ax,0x1f20
 mov ecx,2000
 rep stosw
 mov edi,0xb8000
 mov esi,stop_msg
 call stop_text
 mov eax,[ebp+32]
 call stop_hex
 mov edi,0xb80a0
 mov esi,error_msg
 call stop_text
 mov eax,[ebp+36]
 call stop_hex
 mov edi,0xb8140
 mov esi,eip_msg
 call stop_text
 mov eax,[ebp+40]
 call stop_hex
 mov edi,0xb81e0
 mov esi,cr2_msg
 call stop_text
 mov eax,cr2
 call stop_hex
 jmp halt
.blue:
 mov ax,0x001f
 call fill_screen
 ; Graphics mode currently uses blue stop color; full diagnostics on port E9.
 jmp halt

stop_text:
 mov ah,0x1f
.next: lodsb
 test al,al
 jz .done
 stosw
 jmp .next
.done: ret

stop_hex:
 mov edx,eax
 mov ecx,8
.next: rol edx,4
 mov eax,edx
 and eax,15
 mov al,[digits+eax]
 mov ah,0x1f
 stosw
 loop .next
 ret

debug_hex32:
 mov edx,eax
 mov ecx,8
.next: rol edx,4
 mov eax,edx
 and eax,15
 mov al,[digits+eax]
 out 0xe9,al
 loop .next
 ret
idt_seen db 0
idt_ok db 'IDT SELFTEST OK',10,0
stop_msg db 'STOP: VECTOR=0x',0
error_msg db ' ERROR=0x',0
eip_msg db ' EIP=0x',0
cr2_msg db ' CR2=0x',0
newline db 10,0
align 4

idt_stubs:
%assign n 0
%rep 32
 dd isr_%+n
 %assign n n+1
%endrep
 %if STAGE >= 4
%ifdef SHELL54
 times 16 dd isr_unexpected ; 20h..2Fh reserved for software
%endif
%assign n 0
%rep 16
 dd irq_%+n
 %assign n n+1
%endrep
%ifdef SHELL54
 times 192 dd isr_unexpected
%else
 times 208 dd isr_unexpected
%endif
%else
 times 224 dd isr_unexpected
%endif
idtr: dw 256*8-1
 dd idt_table
align 8
idt_table: times 256 dq 0
