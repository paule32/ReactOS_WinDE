; Single CPU, aligned 32-bit tick count, wraps after about 497 days.
timer_tick:
 inc dword [timer_ticks]
%if STAGE >= 13
 jnz .done
 inc dword [nt_tick_high]
.done:
%endif
 ret
; Return tick count in EAX, no other registers changed.
timer_now:
 mov eax,[timer_ticks]
 ret
; Called after PMM tests, IF=0. Poll with bounded iterations so a broken
; interrupt path does not leave the boot selftest in HLT forever.
irq_selftest:
 call pic_init
 call pit_init
 mov dword [timer_ticks],0
 call pic_enable_timer
 sti
 mov ecx,0x10000000
.wait:
 cmp dword [timer_ticks],5
 jae .ok
 dec ecx
 jnz .wait
 cli
 mov al,0xff
 out 0x21,al
 mov esi,irq_failed
 call debug_string
 stc
 ret
.ok:
 cli
 cmp dword [irq_counts],5
 jb .bad
 mov esi,irq_ok
 call debug_string
 clc
 ret
.bad:
 mov esi,irq_failed
 call debug_string
 stc
 ret
align 4
timer_ticks dd 0
irq_ok db 'IRQ0 SELFTEST OK',10,0
irq_failed db 'IRQ0 SELFTEST ERROR',10,0
ticks_msg db 'Timer ticks (hex): ',0
