; 32-entry single producer/consumer ring, 4 dwords per event.
; type 1 key: raw scan, ASCII (0 if none), flags (bit0 release, bit1 extended).
; type 2 mouse: signed dx, signed dy (screen direction), buttons.
input_push:
 pushad
 mov esi,[input_head]
 lea edi,[esi+1]
 and edi,31
 cmp edi,[input_tail]
 je .full
 shl esi,4
 mov [input_queue+esi],eax
 mov [input_queue+esi+4],ebx
 mov [input_queue+esi+8],ecx
 mov [input_queue+esi+12],edx
 mov [input_head],edi
 popad
 ret
.full:
 inc dword [input_dropped]
 popad
 ret
; EDI points to writable kernel buffer of 16 bytes, CF empty.
input_pop:
 pushfd
 cli
 pushad
 mov eax,[input_tail]
 cmp eax,[input_head]
 je .empty
 mov esi,eax
 shl esi,4
 add esi,input_queue
 mov ecx,4
 cld
 rep movsd
 inc eax
 and eax,31
 mov [input_tail],eax
 popad
 popfd
 clc
 ret
.empty:
 popad
 popfd
 stc
 ret
input_key:
 movzx ebx,al
 cmp al,0xe0
 jne .normal
 mov byte [input_extended],2
 ret
.normal:
 movzx edx,byte [input_extended]
 mov byte [input_extended],0
 xor ecx,ecx
 test al,0x80
 jz .make
 or edx,1
.make:
 and ebx,0x7f
 test edx,2
 jnz .emit
 cmp ebx,0x2a
 jne .right
 mov al,1
 jmp .shift
.right:
 cmp ebx,0x36
 jne .translate
 mov al,2
.shift:
 test edx,1
 jnz .up
 or [input_shift],al
 jmp .emit
.up:
 not al
 and [input_shift],al
 jmp .emit
.translate:
 test edx,1
 jnz .emit
 cmp ebx,58
 jae .emit
 mov cl,[input_map+ebx]
 cmp byte [input_shift],0
 je .emit
 mov cl,[input_shiftmap+ebx]
.emit:
 mov eax,1
 call input_push
 ret
input_map:
 db 0,27,'1234567890',0,0,8,9
 db 'qwertzuiop',0,0,13,0,'asdfghjkl',0,0,0,0,'#','yxcvbnm',',.-',0,0,0,' '
input_shiftmap:
 db 0,27,'!"',0,'$%&/()=', '?',0,8,9
 db 'QWERTZUIOP',0,0,13,0,'ASDFGHJKL',0,0,0,0,39,'YXCVBNM',';:_',0,0,0,' '
input_mouse:
 movzx esi,byte [input_mouse_count]
 test esi,esi
 jnz .save
 test al,8
 jz .done
.save:
 mov [input_packet+esi],al
 inc esi
 mov eax,esi
 mov [input_mouse_count],al
 cmp esi,3
 jne .done
 mov byte [input_mouse_count],0
 movzx edx,byte [input_packet]
 test edx,0xc0
 jnz .done
 movzx ebx,byte [input_packet+1]
 test edx,0x10
 jz .x
 sub ebx,256
.x:
 movzx ecx,byte [input_packet+2]
 test edx,0x20
 jz .y
 sub ecx,256
.y:
 neg ecx
 and edx,7
 mov eax,2
 call input_push
.done: ret
input_head dd 0
input_tail dd 0
input_dropped dd 0
input_shift db 0
input_extended db 0
input_mouse_count db 0
input_packet times 3 db 0
align 4
input_queue times 32*16 db 0
