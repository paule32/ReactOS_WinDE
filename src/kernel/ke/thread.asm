; EAX = entry, returns EAX = slot (1..7), CF on failure.
; Entry is a ring-0 routine, no arguments; return means thread_exit.
thread_create:
 pushfd
 cli
 push ebx
 push ecx
 push edx
 push esi
 push edi
 mov esi,eax
 test esi,esi
 jz .bad
 mov ebx,T_SIZE
.find:
 cmp dword [threads+ebx+T_STATE],0
 je .found
 add ebx,T_SIZE
 cmp ebx,THREAD_MAX*T_SIZE
 jb .find
 jmp .bad
.found:
 mov eax,THREAD_STACK
 call kmalloc
 jc .bad
 mov [threads+ebx+T_STACK],eax
 lea edi,[eax+THREAD_STACK-52]
 mov [threads+ebx+T_ESP],edi
 ; 8 PUSHAD registers, IRQ number, EIP, CS, EFLAGS, return address.
 xor eax,eax
 mov ecx,9
 cld
 rep stosd
 mov eax,esi
 stosd
 mov eax,8
 stosd
 mov eax,0x202
 stosd
 mov eax,thread_exit
 stosd
 mov dword [threads+ebx+T_STATE],T_READY
 mov eax,ebx
 shr eax,4
 clc
 jmp .finish
.bad:
 xor eax,eax
 stc
.finish:
 pop edi
 pop esi
 pop edx
 pop ecx
 pop ebx
 ; Preserve CF while restoring caller IF and other flags.
 jc .fail
 popfd
 clc
 ret
.fail:
 popfd
 stc
 ret
; Yield waits until the next hardware tick; requires IF=1, thread context.
thread_yield:
 hlt
 ret
; EAX = ticks, 1..0x7fffffff. Slot zero cannot sleep.
thread_sleep:
 pushfd
 cli
 push ebx
 cmp eax,0
 je .bad
 test eax,0x80000000
 jnz .bad
 mov ebx,[current_thread]
 test ebx,ebx
 jz .bad
 shl ebx,4
 add eax,[timer_ticks]
 mov [threads+ebx+T_WAKE],eax
 mov dword [threads+ebx+T_STATE],T_SLEEP
 sti
 hlt
 ; IRQ0 is the only enabled IRQ. Resume when selected again.
 pop ebx
 popfd
 clc
 ret
.bad:
 pop ebx
 popfd
 stc
 ret

thread_exit:
 cli
 mov ebx,[current_thread]
 test ebx,ebx
 jz halt
 shl ebx,4
 mov dword [threads+ebx+T_STATE],T_DEAD
.wait:
 sti
 hlt
 jmp .wait
; Boot/idle thread only: reclaim dead stacks after switching away.
thread_reap:
 pushfd
 cli
 pushad
 cmp dword [current_thread],0
 jne .done
 mov ebx,T_SIZE
.loop:
 cmp dword [threads+ebx+T_STATE],T_DEAD
 jne .next
 mov eax,[threads+ebx+T_STACK]
 call kfree
 jc .next
 mov dword [threads+ebx+T_STATE],0
 mov dword [threads+ebx+T_STACK],0
 mov dword [threads+ebx+T_ESP],0
.next:
 add ebx,T_SIZE
 cmp ebx,THREAD_MAX*T_SIZE
 jb .loop
.done:
 popad
 popfd
 ret
