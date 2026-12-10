; Two non-yielding workers prove preemption, then sleep and return.
sched_worker_a:
 mov ebx,0x1234abcd
.loop:
 inc dword [worker_a_count]
 cmp ebx,0x1234abcd
 jne .bad
 cmp dword [worker_b_count],0
 je .loop
 mov eax,3
 call thread_sleep
 jc .bad
 cmp ebx,0x1234abcd
 jne .bad
 mov byte [worker_a_done],1
 ret
.bad:
 mov byte [worker_error],1
 ret

sched_worker_b:
 mov ecx,0x5678abcd
.loop:
 inc dword [worker_b_count]
 cmp ecx,0x5678abcd
 jne .bad
 cmp dword [worker_a_count],0
 je .loop
 mov eax,4
 call thread_sleep
 jc .bad
 cmp ecx,0x5678abcd
 jne .bad
 mov byte [worker_b_done],1
 ret
.bad:
 mov byte [worker_error],1
 ret

scheduler_selftest:
 call scheduler_init
 mov eax,sched_worker_a
 call thread_create
 jc .bad
 mov eax,sched_worker_b
 call thread_create
 jc .bad
 mov ecx,0x10000000
 sti
.wait:
 cmp byte [worker_error],0
 jne .bad
 cmp byte [worker_a_done],1
 jne .again
 cmp byte [worker_b_done],1
 jne .again
 cmp dword [threads+T_SIZE+T_STATE],T_DEAD
 jne .again
 cmp dword [threads+2*T_SIZE+T_STATE],T_DEAD
 je .ok
.again:
 dec ecx
 jnz .wait
.bad:
 cli
 mov esi,sched_error
 call debug_string
 stc
 ret
.ok:
 cli
 call thread_reap
 cmp dword [threads+T_SIZE+T_STATE],0
 jne .bad
 cmp dword [threads+2*T_SIZE+T_STATE],0
 jne .bad
 cmp dword [scheduler_switches],4
 jb .bad
 call heap_validate
 jc .bad
 mov esi,sched_ok
 call debug_string
 clc
 ret
align 4
worker_a_count dd 0
worker_b_count dd 0
worker_a_done db 0
worker_b_done db 0
worker_error db 0
sched_ok db 'SCHED SELFTEST OK',10,0
sched_error db 'SCHED SELFTEST ERROR',10,0
switch_msg db 'Context switches (hex): ',0
