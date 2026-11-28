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
 mov ebx,[esp+32]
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
 mov ebx,[esp+32]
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
