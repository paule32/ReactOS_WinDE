; Single trusted PE32 user fixture. Shared supervisor address space,
; temporary user-only PDE, no scheduler switching during this test.
U_BASE equ 0x60000000
U_CODE equ U_BASE+0x1000
U_STACK equ U_BASE+0x3000
U_TOP equ U_BASE+0x4000
U_PDE equ (U_BASE>>22)*4
U_TSS equ 0x2c000
U_KSTACK equ 0x2e000

user_setup:
 in al,0xa1
 test al,0x40
 jz .bad
 ; Private GDT retains original kernel selectors. TSS lives in reserved RAM.
 mov edi,U_TSS
 xor eax,eax
 mov ecx,104/4
 rep stosd
 mov dword [U_TSS+4],U_KSTACK
 mov word [U_TSS+8],0x10
 mov word [U_TSS+102],104 ; no I/O bitmap, deny ring-3 port I/O
 lgdt [user_gdtr]
%if STAGE >= 18
 ; LTR marks the descriptor busy; reset the type before reloading.
 mov byte [user_gdt+5*8+5],0x89
%endif
 mov ax,0x28
 ltr ax
 ; Vector 2Eh overlaps legacy IRQ14 (masked). Restore its gate after test.
 mov eax,[idt_table+0x2e*8]
 mov [user_saved_gate],eax
 mov eax,[idt_table+0x2e*8+4]
 mov [user_saved_gate+4],eax
 mov eax,user_syscall
 mov [idt_table+0x2e*8],ax
 mov word [idt_table+0x2e*8+2],8
 mov word [idt_table+0x2e*8+4],0xee00
 shr eax,16
 mov [idt_table+0x2e*8+6],ax
 clc
 ret
.bad:
 stc
 ret

; Allocate independent physical pages for code/header/stack and page table.
user_map:
 mov ebx,[page_directory]
 cmp dword [ebx+U_PDE],0
 jne .bad
 mov edi,user_pages
 mov ecx,4
.alloc:
 call alloc_page
 jc .bad
 stosd
 push edi
 push ecx
 mov edi,eax
 xor eax,eax
 mov ecx,1024
 rep stosd
 pop ecx
 pop edi
 loop .alloc
 mov edi,[user_pages]
 mov eax,[user_pages+4]
 or eax,5
 stosd
 mov eax,[user_pages+8]
 or eax,5
 stosd
 add edi,4 ; guard page
 mov eax,[user_pages+12]
 or eax,7
 stosd
 mov eax,[user_pages]
 or eax,7
 mov [ebx+U_PDE],eax
 mov byte [user_mapped],1
 call paging_flush
 clc
 ret
.bad:
 stc
 ret

user_unmap:
 cmp byte [user_mapped],0
 je .free
 mov ebx,[page_directory]
 mov dword [ebx+U_PDE],0
 mov byte [user_mapped],0
 call paging_flush
.free:
%if STAGE >= 20
 call u20_free_pages
 jc .bad
%endif
 mov esi,user_pages
 mov ecx,4
.loop:
 mov eax,[esi]
 test eax,eax
 jz .next
 call free_page
 jc .bad
 mov dword [esi],0
.next:
 add esi,4
 loop .loop
 clc
 ret
.bad:
 stc
 ret

; Save kernel continuation. Ring-3 exit discards the privilege-change frame.
user_enter:
 pushfd
 pushad
 mov [user_saved_esp],esp
 mov byte [user_active],1
 mov byte [user_saved_sched],0
 mov al,[scheduler_active]
 mov [user_saved_sched],al
 mov byte [scheduler_active],0
 push dword 0x23
 push dword U_TOP
 push dword 0x202
 push dword 0x1b
 push dword U_CODE
 mov ax,0x23
 mov ds,ax
 mov es,ax
 mov fs,ax
 mov gs,ax
 xor eax,eax
 xor ebx,ebx
 xor ecx,ecx
 xor edx,edx
 xor esi,esi
 xor edi,edi
 xor ebp,ebp
 iretd

user_return:
 cli
 mov ax,0x10
 mov ds,ax
 mov es,ax
 mov fs,ax
 mov gs,ax
 mov byte [user_active],0
 mov eax,[user_saved_gate]
 mov [idt_table+0x2e*8],eax
 mov eax,[user_saved_gate+4]
 mov [idt_table+0x2e*8+4],eax
 mov al,[user_saved_sched]
 mov [scheduler_active],al
 mov esp,[user_saved_esp]
 popad
 popfd
 ret

; EAX syscall: 1 write (EBX pointer, ECX length), 2 ticks, 3 exit (EBX status).
; Only the code page is accepted as write source. No arbitrary kernel pointers.
user_syscall:
 cld
 pushad
 mov ax,0x10
 mov ds,ax
 mov es,ax
 cmp byte [user_active],1
 jne fatal
 cmp dword [esp+36],0x1b
 jne fatal
 mov eax,[esp+28]
%if STAGE >= 19
 jmp ssdt_dispatch
%endif
 cmp eax,1
 je .write
 cmp eax,2
 je .ticks
 cmp eax,3
 je .exit
 mov eax,0xc000000d
 jmp .result
.write:
 mov esi,[esp+16] ; EBX
 mov ecx,[esp+24] ; ECX
 cmp esi,U_CODE
 jb .invalid
 cmp esi,U_CODE+4096
 jae .invalid
 mov eax,U_CODE+4096
 sub eax,esi
 cmp ecx,eax
 ja .invalid
 cmp ecx,128
 ja .invalid
 mov ebp,ecx
 mov edi,0xb8000+9*160
.loop:
 test ecx,ecx
 jz .written
 lodsb
 out 0xe9,al
 cmp dword [BI+BI_VIDEO],1
 je .next
 cmp al,10
 je .next
 mov ah,0x0f
 stosw
.next:
 dec ecx
 jmp .loop
.written:
 inc dword [user_writes]
 mov eax,ebp
 jmp .result
.invalid:
 inc dword [user_rejected]
 mov eax,0xc000000d
 jmp .result
.ticks:
 mov eax,[timer_ticks]
 inc dword [user_queries]
.result:
 mov [esp+28],eax
 mov ax,0x23
 mov ds,ax
 mov es,ax
 popad
 iretd
.exit:
 mov eax,[esp+16]
 mov [user_exit_code],eax
 jmp user_return

; EBP points to the common exception frame. Resume ONLY the two deliberate
; user protection probes, with exact faulting EIP, CS, error and CR2.
user_pf_probe:
 cmp byte [user_active],1
 jne .bad
 cmp dword [ebp+44],0x1b
 jne .bad
 mov eax,cr2
 cmp dword [user_pf_count],0
 jne .write
 cmp dword [ebp+40],U_CODE
 jne .bad
 cmp dword [ebp+36],5
 jne .bad
 cmp eax,0x10000
 jne .bad
 add dword [ebp+40],5
 jmp .ok
.write:
 cmp dword [user_pf_count],1
 jne .bad
 cmp dword [ebp+40],U_CODE+5
 jne .bad
 cmp dword [ebp+36],7
 jne .bad
 cmp eax,U_CODE
 jne .bad
 add dword [ebp+40],7
.ok:
 inc dword [user_pf_count]
 clc
 ret
.bad:
 stc
 ret

align 8

user_gdt:
 dq 0,0x00cf9a000000ffff,0x00cf92000000ffff
 dq 0x00cffa000000ffff,0x00cff2000000ffff
 ; 32-bit available TSS at 0x0002c000, limit 103.
 dq 0x00008902c0000067
user_gdtr: dw $-user_gdt-1
 dd user_gdt
align 4
user_pages: times 4 dd 0
user_saved_gate dq 0
user_saved_esp dd 0
user_exit_code dd 0
user_writes dd 0
user_rejected dd 0
user_queries dd 0
user_pf_count dd 0
user_mapped db 0
user_active db 0
user_saved_sched db 0
