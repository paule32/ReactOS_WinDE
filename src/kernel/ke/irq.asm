; IRQ gates are installed by idt_init. No nested maskable IRQs.
%macro IRQ 1
irq_%1:
 push dword %1
 jmp irq_common
%endmacro
%assign n 0
%rep 16
 IRQ n
 %assign n n+1
%endrep
irq_common:
 pushad
 cld
%ifdef SHELL54
 xor edi,edi
 test byte [esp+40],3
 jz .kernel
 push ds
 push es
 push fs
 push gs
 mov edi,esp
 mov ax,0x10
 mov ds,ax
 mov es,ax
 mov fs,ax
 mov gs,ax
 mov ebx,[esp+48]
 jmp .vector
.kernel:
%endif
 mov ebx,[esp+32]
%ifdef SHELL54
.vector:
%endif
 ; Spurious IRQ7: no EOI. Spurious IRQ15: master EOI only.
 cmp ebx,7
 jne .slave_check
 mov al,0x0b
 out 0x20,al
 in al,0x20
 test al,0x80
 jz .done
.slave_check:
 cmp ebx,15
 jne .dispatch
 mov al,0x0b
 out 0xa0,al
 in al,0xa0
 test al,0x80
 jz .master_eoi
.dispatch:
 inc dword [irq_counts+ebx*4]
%if STAGE >= 24
 cmp ebx,1
 je .input
 cmp ebx,12
 je .input
%endif
 cmp ebx,0
 jne .ack
 call timer_tick
%if STAGE >= 24
 jmp .ack
.input:
 call ps2_irq
%endif
.ack:
 cmp ebx,8
 jb .master_eoi
 mov al,0x20
 out 0xa0,al
.master_eoi:
 mov al,0x20
 out 0x20,al
.done:
%ifdef SHELL54
 test edi,edi
 jz .schedule
 cmp ebx,0
 jne .guest_restore
 cmp dword [amiga_irq_callback],0
 je .guest_restore
 push edi
 call [amiga_irq_callback]
 add esp,4
.guest_restore:
 pop gs
 pop fs
 pop es
 pop ds
 jmp .restore
.schedule:
%endif
%if STAGE >= 7
 cmp ebx,0
 jne .restore
 mov eax,esp
 call context_switch
 mov esp,eax
.restore:
%endif
 popad
 add esp,4
 iretd
align 4
irq_counts: times 16 dd 0
%ifdef SHELL54
amiga_irq_callback dd 0
%endif
