/* IA-32 cdecl. The Workbench supervisor dispatches one private guest
 * continuation at a time; IRQ0 can return a Workbench slice to idle. */
.intel_syntax noprefix
.code32
.text
.globl ul_cpu_enter46,ul_cpu_gate46,ul_cpu_abort46
.type ul_cpu_enter46,@function
ul_cpu_enter46:
    pushfd
    cli
    cld
    push ebp
    push ebx
    push esi
    push edi
    mov edi,[esp+24] /* context */
    test edi,edi
    jz .Lfail
    cmp DWORD PTR [edi+28],0
    jne .Lfail
    mov eax,[edi]
    test eax,eax
    jz .Lfail
    cmp DWORD PTR [edi+4],0
    je .Lfail
    mov ecx,[esp+28] /* new CR3 */
    test ecx,4095
    jnz .Lfail
    test ecx,ecx
    jz .Lfail
    cmp DWORD PTR [esp+40],0
    je .Lfail
    mov edx,cr3
    mov ebx,[ul_cpu_current46]
    test ebx,ebx
    jz .Lparent_ok
    cmp DWORD PTR [ebx+40],1 /* outer call is suspended in its gate */
    jne .Lfail
    cmp edx,[ebx+16]
    jne .Lfail
.Lparent_ok:
    mov [edi+32],ebx
    mov [edi+36],ecx
    mov DWORD PTR [edi+40],0
    mov [edi+12],esp
    mov [edi+16],edx
    mov edx,[eax]
    mov [edi+20],edx
    mov [eax],esp /* hardware privilege stack grows below saved continuation */
    mov DWORD PTR [edi+24],0
    mov DWORD PTR [edi+28],1
    mov [ul_cpu_current46],edi
    mov eax,[esp+32] /* user EIP */
    mov edx,[esp+36] /* user ESP */
    mov cr3,ecx
    mov esi,[edi+44]
    mov ecx,2
    test esi,esi
    jz .Lfresh
    or ecx,0x200
    cmp DWORD PTR [esi+68],0
    jne .Lresume_slice
    mov ebx,cr0
    test ebx,12                  /* no FPU instructions with EM or TS */
    jnz .Lfresh
    fninit
.Lfresh:
    push 0x23
    push edx
    push ecx
    push 0x1b
    push eax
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
.Lresume_slice:
    mov DWORD PTR [esi+68],0
    mov eax,cr0
    test eax,12
    jnz .Lresume_frame
    frstor [esi+72]
.Lresume_frame:
    sub esp,68
    mov edi,esp
    mov ecx,17
    rep movsd
    pop gs
    pop fs
    pop es
    pop ds
    popad
    iretd
.Lfail:
    xor eax,eax
    jmp .Lrestore
.size ul_cpu_enter46,.-ul_cpu_enter46

.globl ul_cpu_dos21_287
.type ul_cpu_dos21_287,@function
ul_cpu_dos21_287:
    cli
    cld
    pushad
    mov DWORD PTR [esp+12],0x21373238
    jmp .Lgate_common
.size ul_cpu_dos21_287,.-ul_cpu_dos21_287
/* DPL3 virtual software interrupts 60h..67h. The kernel IDT is never
 * writable by a DOS process; every gate uses the existing checked dispatcher. */
.macro DOS288_GATE n
.globl ul_cpu_dosvec288_\n
ul_cpu_dosvec288_\n:
    cli
    cld
    pushad
    mov DWORD PTR [esp+12],(0x21373360+\n)
    jmp .Lgate_common
.endm
.irp i,0,1,2,3,4,5,6,7
DOS288_GATE \i
.endr
.section .rodata
.balign 4
.globl ul_cpu_dosvectors288
ul_cpu_dosvectors288:
.irp i,0,1,2,3,4,5,6,7
    .long ul_cpu_dosvec288_\i
.endr
.text
.type ul_cpu_gate46,@function
ul_cpu_gate46:
    cli
    cld
    pushad
    mov DWORD PTR [esp+12],0
.Lgate_common:
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov fs,ax
    mov gs,ax
    mov ebx,[ul_cpu_current46]
    test ebx,ebx
    jz .Lstray
    cmp DWORD PTR [esp+36],0x1b
    jne .Lstray
    mov ebp,esp
 /* Pass the untouched trap frame. Restore kernel CR3 while servicing it. */
    mov eax,[ebx+16]
    mov cr3,eax
    mov DWORD PTR [ebx+40],1
    and esp,-16
    sub esp,8
    push ebp
    push DWORD PTR [ebx+8]
    call DWORD PTR [ebx+4]
    mov esp,ebp
    mov DWORD PTR [ebx+40],0
    test eax,eax
    jnz .Lreturn
 /* Always reload CR3 to invalidate stale translations after map updates. */
    mov eax,[ebx+36]
    mov cr3,eax
    mov ax,0x23
    mov ds,ax
    mov es,ax
    mov fs,ax
    mov gs,ax
    popad
    iretd
.Lstray:
    test BYTE PTR [esp+36],3
    jnz .Lhalt
    cmp DWORD PTR [esp+12],0x21373238
    jne .Lstray_native
    or DWORD PTR [esp+40],1
    mov DWORD PTR [esp+28],1
    jmp .Lstray_done
.Lstray_native:
    mov DWORD PTR [esp+28],0xffffffff
.Lstray_done:
    popad
    iretd
.size ul_cpu_gate46,.-ul_cpu_gate46

.globl ul_cpu_tick_amiga
.type ul_cpu_tick_amiga,@function
ul_cpu_tick_amiga:
    mov edx,[ul_cpu_current46]
    test edx,edx
    jz .Ltick_done
    mov eax,[edx+44]
    test eax,eax
    jz .Ltick_done
    dec DWORD PTR [edx+48]
    jnz .Ltick_done
    mov ebx,edx
    mov esi,[esp+4]              /* segments, PUSHAD, IRQ number, IRET frame */
    mov edi,eax
    mov ecx,12
    rep movsd
    add esi,4
    mov ecx,5
    rep movsd
    mov DWORD PTR [edi],1
    mov edx,cr0
    test edx,12
    jnz .Lreturn
    fnsave [edi+4]
    jmp .Lreturn
.Ltick_done:
    ret
.size ul_cpu_tick_amiga,.-ul_cpu_tick_amiga
.type ul_cpu_abort46,@function
ul_cpu_abort46:
    cli
    cld
    mov ax,0x10
    mov ds,ax
    mov es,ax
    mov fs,ax
    mov gs,ax
    mov ebx,[ul_cpu_current46]
    test ebx,ebx
    jz .Lhalt
    mov eax,[esp+4]
    mov [ebx+24],eax
.Lreturn:
    mov eax,[ebx+16]
    mov cr3,eax
    mov eax,[ebx]
    mov edx,[ebx+20]
    mov [eax],edx
    mov DWORD PTR [ebx+28],0
    mov DWORD PTR [ebx+40],0
    mov eax,[ebx+32]
    mov [ul_cpu_current46],eax
    mov DWORD PTR [ebx+32],0
    mov esp,[ebx+12]
    mov edx,[esp+40]
    mov eax,[ebx+24]
    mov [edx],eax
    mov eax,1
.Lrestore:
    pop edi
    pop esi
    pop ebx
    pop ebp
    popfd
    ret
.Lhalt:
    hlt
    jmp .Lhalt
.size ul_cpu_abort46,.-ul_cpu_abort46
.data
.align 4
.globl ul_cpu_current46
ul_cpu_current46: .long 0
.section .note.GNU-stack,"",@progbits

/* Cooperative kernel-only disk stack. Both stacks use the kernel CR3.
 * Save the cdecl nonvolatile registers. IF stays clear across the switch. */
.section .text.ul_ftp_switch370,"ax",@progbits
.globl ul_ftp_switch370
.type ul_ftp_switch370,@function
ul_ftp_switch370:
    push ebp
    push ebx
    push esi
    push edi
    mov eax,[esp+20]
    mov [eax],esp
    mov esp,[esp+24]
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
.size ul_ftp_switch370,.-ul_ftp_switch370
