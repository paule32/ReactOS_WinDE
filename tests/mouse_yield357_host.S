.text
.global _start
_start:
 lea edi,[event]
 mov r9d,1
 call input_take_motion357
 jc fail
 cmp DWORD PTR [input_tail],0
 jne fail
 cmp DWORD PTR [event+4],17
 jne fail
 cmp DWORD PTR [event+8],-3
 jne fail
 /* A keyboard event blocks further collection without modifying the queue. */
 mov r9d,2
 call input_take_motion357
 jnc fail
 cmp DWORD PTR [input_tail],0
 jne fail
 cmp DWORD PTR [input_queue],1
 jne fail
 /* Likewise, button and wheel events belong to the desktop consumer. */
 mov r9d,3
 mov DWORD PTR [input_tail],1
 call input_take_motion357
 jnc fail
 cmp DWORD PTR [input_tail],1
 jne fail
 mov DWORD PTR [input_tail],2
 call input_take_motion357
 jnc fail
 cmp DWORD PTR [input_tail],2
 jne fail
 mov DWORD PTR [input_tail],3
 call input_take_motion357
 jnc fail
 xor edi,edi
 jmp exit
fail: mov edi,r9d
exit:
 mov eax,60
 syscall

.data
input_head: .long 3
input_tail: .long 31
input_queue:
 .long 1,0x1e,0x61,0
 .long 2,1,1,1
 .long 2,0,0,0x100
 .zero 28*16
 .long 2,17,-3,0
event: .zero 16
