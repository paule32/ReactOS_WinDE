/* The real common queue and PS/2 make/break code are linked above this harness. */
.global _start
_start:
 /* Force a wrapping ring. A mouse event and a first key make must survive. */
 mov DWORD PTR [input_head],30
 mov DWORD PTR [input_tail],30
 mov al,0xe0
 call input_key
 mov al,0x4d
 call input_key
 mov eax,2
 mov ebx,3
 mov ecx,4
 mov edx,1
 call input_push
 mov DWORD PTR [iterations],500
repeat:
 mov al,0xe0
 call input_key
 mov al,0x4d
 call input_key
 dec DWORD PTR [iterations]
 jnz repeat
 cmp DWORD PTR [input_dropped],0
 jne fail1
 /* Only one pending repeat remains; releasing removes it. */
 cmp DWORD PTR [input_head],1
 jne fail1
 mov al,0xe0
 call input_key
 mov al,0xcd
 call input_key
 cmp DWORD PTR [input_head],1
 jne fail1
 mov edi,OFFSET FLAT:event
 call input_pop
 jc fail1
 cmp DWORD PTR [event+4],0x4d
 jne fail1
 cmp DWORD PTR [event+12],2
 jne fail1
 call input_pop
 jc fail1
 cmp DWORD PTR [event],2
 jne fail1
 cmp DWORD PTR [event+4],3
 jne fail1
 call input_pop
 jc fail1
 cmp DWORD PTR [event+4],0x4d
 jne fail1
 cmp DWORD PTR [event+12],3
 jne fail1
 call input_pop
 jnc fail1
 /* Press again: not a repeat. */
 mov al,0xe0
 call input_key
 mov al,0x4d
 call input_key
 cmp BYTE PTR [input_held194+128+0x4d],1
 jne fail2
 call input_pop
 jc fail2
 cmp DWORD PTR [event+12],2
 jne fail2
 /* Ordinary key and Caps Lock use the same release path. */
 mov al,0x1e
 call input_key
 mov al,0x1e
 call input_key
 mov al,0x9e
 call input_key
 call input_pop
 jc fail2
 cmp DWORD PTR [event+4],0x1e
 jne fail2
 cmp DWORD PTR [event+12],0
 jne fail2
 call input_pop
 jc fail2
 cmp DWORD PTR [event+12],1
 jne fail2
 call input_pop
 jnc fail2
 mov al,0x3a
 call input_key
 mov al,0x3a
 call input_key
 cmp BYTE PTR [input_caps],1
 jne fail2
 mov al,0xba
 call input_key
 call input_pop
 jc fail2
 call input_pop
 jc fail2
 call input_pop
 jnc fail2
 /* Saturate with unrelated events, then deliver release regardless. */
 mov DWORD PTR [iterations],31
fill:
 mov eax,2
 xor ebx,ebx
 xor ecx,ecx
 xor edx,edx
 call input_push
 dec DWORD PTR [iterations]
 jnz fill
 mov al,0xe0
 call input_key
 mov al,0xcd
 call input_key
 cmp BYTE PTR [input_held194+128+0x4d],0
 jne fail3
 mov DWORD PTR [iterations],30
consume:
 call input_pop
 jc fail3
 cmp DWORD PTR [event],2
 jne fail3
 dec DWORD PTR [iterations]
 jnz consume
 call input_pop
 jc fail3
 cmp DWORD PTR [event+12],3
 jne fail3
 call input_pop
 jnc fail3
 /* Stage 198: modifier flags on extended keys survive ring transport. */
 mov al,0x2a
 call input_key
 call input_pop
 jc fail4
 mov al,0xe0
 call input_key
 mov al,0x4b
 call input_key
 call input_pop
 jc fail4
 cmp DWORD PTR [event+12],10
 jne fail4
 mov al,0xe0
 call input_key
 mov al,0xcb
 call input_key
 call input_pop
 jc fail4
 mov al,0xe0
 call input_key
 mov al,0x52
 call input_key
 call input_pop
 jc fail4
 cmp DWORD PTR [event+12],10
 jne fail4
 mov al,0xe0
 call input_key
 mov al,0xd2
 call input_key
 call input_pop
 jc fail4
 mov al,0xaa
 call input_key
 call input_pop
 jc fail4
 mov al,0x1d
 call input_key
 call input_pop
 jc fail4
 mov al,0xe0
 call input_key
 mov al,0x52
 call input_key
 call input_pop
 jc fail4
 cmp DWORD PTR [event+12],0x22
 jne fail4
 mov al,0xe0
 call input_key
 mov al,0xd2
 call input_key
 call input_pop
 jc fail4
 mov al,0x9d
 call input_key
 call input_pop
 jc fail4
 mov al,0xe0
 call input_key
 mov al,0x52
 call input_key
 call input_pop
 jc fail4
 cmp DWORD PTR [event+12],2
 jne fail4
 /* Watchdog across the PIT wrap: no stale repeats without a break. */
 mov DWORD PTR [timer_ticks],0xfffffff0
 mov al,0x20
 call input_key
 call input_pop
 jc fail5
 mov DWORD PTR [timer_ticks],0x10
 mov al,0x20
 call input_key
 /* Preserve a mouse event when the repeat is canceled. */
 mov eax,2
 mov ebx,0
 mov ecx,0
 mov edx,0
 call input_push
 mov DWORD PTR [timer_ticks],0x1e4
 mov al,0x20
 call input_key
 cmp BYTE PTR [input_held194+0x20],2
 jne fail5
 call input_pop
 jc fail5
 cmp DWORD PTR [event],2
 jne fail5
 call input_pop
 jnc fail5
 mov DWORD PTR [iterations],500
stale200:
 mov al,0x20
 call input_key
 dec DWORD PTR [iterations]
 jnz stale200
 call input_pop
 jnc fail5
 mov al,0xa0
 call input_key
 call input_pop
 jc fail5
 cmp DWORD PTR [event+12],1
 jne fail5
 mov al,0x20
 call input_key
 call input_pop
 jc fail5
 cmp DWORD PTR [event+12],0
 jne fail5
 /* Real Pause sequences must leave the physical Ctrl state alone. */
 call pause263
 call input_take_break263
 test eax,eax
 jnz fail6
 mov DWORD PTR [input_head],30
 mov DWORD PTR [input_tail],30
 mov al,0x1d
 call input_key
 mov eax,2
 xor ebx,ebx
 xor ecx,ecx
 xor edx,edx
 call input_push
 call pause263
 cmp BYTE PTR [input_ctrl],1
 jne fail6
 mov al,0x9d
 call input_key
 call input_take_break263
 cmp eax,1
 jne fail6
 call input_take_break263
 test eax,eax
 jnz fail6
 /* Unrelated mouse and modifier events keep their order across wrap. */
 mov edi,OFFSET FLAT:event
 call input_pop
 jc fail6
 cmp DWORD PTR [event+4],0x1d
 jne fail6
 call input_pop
 jc fail6
 cmp DWORD PTR [event],2
 jne fail6
 call input_pop
 jc fail6
 cmp DWORD PTR [event+4],0x1d
 jne fail6
 test DWORD PTR [event+12],1
 jz fail6
 call input_pop
 jnc fail6
 /* Dedicated Set 1 Break packet. */
 mov al,0xe0
 call input_key
 mov al,0x46
 call input_key
 mov al,0xe0
 call input_key
 mov al,0xc6
 call input_key
 call input_take_break263
 cmp eax,1
 jne fail6
 call input_take_break263
 test eax,eax
 jnz fail6
 xor ebx,ebx
 jmp exit
pause263:
 mov al,0xe1
 call input_key
 mov al,0x1d
 call input_key
 mov al,0x45
 call input_key
 mov al,0xe1
 call input_key
 mov al,0x9d
 call input_key
 mov al,0xc5
 call input_key
 ret
fail6: mov ebx,6
 jmp exit
fail5: mov ebx,5
 jmp exit
fail1: mov ebx,1
 jmp exit
fail2: mov ebx,2
 jmp exit
fail3: mov ebx,3
 jmp exit
fail4: mov ebx,4
exit: mov eax,1
 int 0x80
.data
.balign 4
input_head: .long 0
input_tail: .long 0
input_dropped: .long 0
input_shift: .byte 0
input_extended: .byte 0
input_caps: .byte 0
input_altgr: .byte 0
input_left_alt: .byte 0
input_ctrl: .byte 0
input_pause263: .byte 0
input_altchars: .byte 123,91,93,125
input_map: .zero 58
input_shiftmap: .zero 58
.balign 4
input_queue: .zero 512
input_held194: .zero 256
.balign 4
input_pressed200: .zero 1024
timer_ticks: .long 0
event: .zero 16
iterations: .long 0
