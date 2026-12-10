; Single CPU, ring 0, fixed table. IRQ frame: PUSHAD, IRQ number, EIP, CS, EFLAGS.
; All scheduling occurs with IF=0. Slot zero is the boot/idle thread.
THREAD_MAX equ 8
T_ESP equ 0
T_STACK equ 4
T_STATE equ 8
T_WAKE equ 12
T_SIZE equ 16
T_READY equ 1
T_SLEEP equ 2
T_DEAD equ 3
THREAD_STACK equ 4096

scheduler_init:
 mov dword [threads+T_STATE],T_READY
 mov dword [current_thread],0
 mov byte [scheduler_active],1
 ret
; Called directly from IRQ0 after EOI, EAX = saved frame pointer.
; Return EAX = frame pointer of selected thread.
context_switch:
 cmp byte [scheduler_active],1
 jne .return
 mov ebx,[current_thread]
 shl ebx,4
 mov [threads+ebx+T_ESP],eax
 ; Wake sleepers using signed modular tick difference (< 2^31 ticks).
 xor ecx,ecx
.wake:
 cmp dword [threads+ecx+T_STATE],T_SLEEP
 jne .nextwake
 mov edx,[timer_ticks]
 sub edx,[threads+ecx+T_WAKE]
 js .nextwake
 mov dword [threads+ecx+T_STATE],T_READY
.nextwake:
 add ecx,T_SIZE
 cmp ecx,THREAD_MAX*T_SIZE
 jb .wake
 ; Round robin, including slot zero as a runnable idle thread.
 mov ecx,THREAD_MAX
.pick:
 add ebx,T_SIZE
 and ebx,THREAD_MAX*T_SIZE-1
 cmp dword [threads+ebx+T_STATE],T_READY
 je .selected
 loop .pick
 ; Slot zero is never allowed to sleep or exit.
 xor ebx,ebx
.selected:
 mov eax,[threads+ebx+T_ESP]
 shr ebx,4
 cmp ebx,[current_thread]
 je .return
 mov [current_thread],ebx
 inc dword [scheduler_switches]
.return:
 ret
align 4
threads: times THREAD_MAX*T_SIZE db 0
current_thread dd 0
scheduler_switches dd 0
scheduler_active db 0
