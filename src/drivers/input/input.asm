; 32-entry single producer/consumer ring, 4 dwords per event.
; type 1 key: raw scan, ASCII (0 if none), flags (bit0 release, bit1 extended, bit3 Shift, bit4 repeat, bit5 Ctrl).
; Stage 194: bit4 = typematic repeat (internal queue bookkeeping).
; Stage 147: Tab with left Alt has bit2 set, bit3 for Shift+Alt+Tab.
; type 2 mouse: signed dx, signed dy (screen direction), buttons in bits 0..2.
; Stage 30: bits 8..15 = signed wheel delta, positive scrolls up.
input_push:
 pushad
 ; Both producers enter with IRQs disabled. Coalesce pending repeats and
 ; remove them immediately on key-up, before dispatch to ANY environment.
 cmp eax,1
 jne .publish
 test edx,0x11
 jz .publish
 call input_prune_repeat194
.publish:
 mov esi,[input_head]
 lea edi,[esi+1]
 and edi,31
 cmp edi,[input_tail]
 jne .store
 ; A saturated queue must not swallow a break edge. Normal repeats are
 ; coalesced above; on exceptional overflow prefer key-up to oldest event.
 cmp eax,1
 jne .full
 test edx,1
 jnz .priority263
 ; Preserve Ctrl+Break even during a flood of mouse moves.
 cmp ebx,0x46
 jne .full
 mov ebp,edx
 and ebp,0x32
 cmp ebp,0x22
 jne .full
.priority263:
 inc dword [input_tail]
 and dword [input_tail],31
 inc dword [input_dropped]
.store:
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
; Stable in-place ring compaction: only matching repeated key makes are
; removed. Preserve first makes, other keys, mouse movement/button edges.
; EAX/EBX/ECX/EDX and all caller registers survive.
input_prune_repeat194:
 pushad
 mov esi,[input_tail]
 mov edi,esi
.scan:
 cmp esi,[input_head]
 je .done
 mov ebp,esi
 shl ebp,4
 cmp dword [input_queue+ebp],1
 jne .keep
 cmp [input_queue+ebp+4],ebx
 jne .keep
 mov ecx,[input_queue+ebp+12]
 test ecx,0x10
 jz .keep
 xor ecx,edx
 test ecx,2
 jz .next
.keep:
 cmp esi,edi
 je .advance
 mov eax,edi
 shl eax,4
 mov ecx,[input_queue+ebp]
 mov [input_queue+eax],ecx
 mov ecx,[input_queue+ebp+4]
 mov [input_queue+eax+4],ecx
 mov ecx,[input_queue+ebp+8]
 mov [input_queue+eax+8],ecx
 mov ecx,[input_queue+ebp+12]
 mov [input_queue+eax+12],ecx
.advance:
 inc edi
 and edi,31
.next:
 inc esi
 and esi,31
 jmp .scan
.done:
 mov [input_head],edi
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
 ; Repeat marker is private to the queue; preserve the old consumer ABI.
 cmp dword [edi-16],1
 jne .popped194
 and dword [edi-4],0xffffffef
.popped194:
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

; Called with interrupts disabled. Consume only a Ctrl+Break make, even
; if it is behind unrelated events in the wrapped input ring.
input_take_break263: ; caller saves EBX, ESI and EDI
 mov esi,[input_tail]
.scan:
 cmp esi,[input_head]
 je .none
 mov edi,esi
 shl edi,4
 cmp dword [input_queue+edi],1
 jne .next
 cmp dword [input_queue+edi+4],0x46
 jne .next
 mov eax,[input_queue+edi+12]
 and eax,0x33
 cmp eax,0x22
 je .remove
.next:
 inc esi
 and esi,31
 jmp .scan
.remove:
 cmp esi,[input_tail]
 je .take
 dec esi
 and esi,31
 mov ebx,esi
 shl ebx,4
 mov eax,[input_queue+ebx]
 mov [input_queue+edi],eax
 mov eax,[input_queue+ebx+4]
 mov [input_queue+edi+4],eax
 mov eax,[input_queue+ebx+8]
 mov [input_queue+edi+8],eax
 mov eax,[input_queue+ebx+12]
 mov [input_queue+edi+12],eax
 mov edi,ebx
 jmp .remove
.take:
 inc dword [input_tail]
 and dword [input_tail],31
 mov eax,1
 jmp .done
.none:
 xor eax,eax
.done:
 ret

input_key:
%if STAGE >= 30
 ; Set 1 Pause uses E1 1D 45 E1 9D C5. The embedded Ctrl transitions
 ; are synthetic and must not change the actual left/right modifier.
 cmp al,0xe1
 jne .check_pause263
 mov byte [input_extended],0
 mov byte [input_pause263],1
 ret
.check_pause263:
 cmp byte [input_pause263],0
 je .regular263
 cmp byte [input_pause263],1
 jne .pause_tail263
 mov byte [input_pause263],2
 cmp al,0x1d
 je .pause_wait263
 cmp al,0x9d
 je .pause_wait263
 mov byte [input_pause263],0
 jmp .regular263
.pause_tail263:
 mov byte [input_pause263],0
 cmp al,0xc5
 je .pause_wait263
 cmp al,0x45
 jne .regular263
 cmp byte [input_ctrl],0
 je .pause_wait263
 mov eax,1
 mov ebx,0x46
 xor ecx,ecx
 mov edx,0x22
 call input_push
.pause_wait263:
 ret
.regular263:
%endif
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
 ; PS/2 hardware typematic uses repeated make codes. Keep separate normal
 ; and E0 scan identities; clear the held state on every break.
 mov esi,ebx
 test edx,2
 jz .held_index194
 add esi,128
.held_index194:
 test edx,1
 jnz .held_up194
 cmp byte [input_held194+esi],0
 je .held_new194
 ; Fail-safe: a missing PS/2 break must not cause unbounded typematic
 ; input. After five seconds suppress repeats until a physical break.
 cmp byte [input_held194+esi],2
 je .held_ignore194
 mov eax,[timer_ticks]
 sub eax,[input_pressed200+esi*4]
 cmp eax,500
 jb .repeat200
 mov byte [input_held194+esi],2
 call input_prune_repeat194
 jmp .held_ignore194
.repeat200:
 or edx,0x10
 ; Caps Lock must not toggle on a typematic make.
 cmp ebx,0x3a
 je .held_ignore194
 jmp .held_done194
.held_new194:
 mov byte [input_held194+esi],1
 mov eax,[timer_ticks]
 mov [input_pressed200+esi*4],eax
 jmp .held_done194
.held_up194:
 mov byte [input_held194+esi],0
 jmp .held_done194
.held_ignore194:
 ret
.held_done194:
%if STAGE >= 30
 cmp ebx,0x1d
 jne .not_ctrl
 mov al,1
 test edx,2
 jz .ctrl_side
 mov al,2
.ctrl_side:
 test edx,1
 jnz .ctrl_up
 or [input_ctrl],al
 jmp .emit
.ctrl_up:
 not al
 and [input_ctrl],al
 jmp .emit
.not_ctrl:
 test edx,2
 jz .nonextended
 cmp ebx,0x46
 jne .altgr263
 ; Native E0 46 / E0 C6 Break packet.
 or edx,0x20
 jmp .emit
.altgr263:
 cmp ebx,0x38
 jne .emit
 mov al,1
 test edx,1
 jz .altgr_store
 xor al,al
.altgr_store: mov [input_altgr],al
 jmp .emit
.nonextended:
 cmp ebx,0x38
 jne .not_left_alt
 mov al,1
 test edx,1
 jz .left_alt_store
 xor al,al
.left_alt_store: mov [input_left_alt],al
 jmp .emit
.not_left_alt:
%endif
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
%if STAGE >= 30
 cmp ebx,0x3a
 jne .not_caps
 xor byte [input_caps],1
 jmp .emit
.not_caps:
 cmp byte [input_altgr],1
 jne .iso
 cmp ebx,12
 jne .alt_q
 mov cl,92
 jmp .emit
.alt_q:
 cmp ebx,16
 jne .alt_braces
 mov cl,64
 jmp .emit
.alt_braces:
 cmp ebx,8
 jb .iso
 cmp ebx,11
 ja .iso
 mov cl,[input_altchars+ebx-8]
 jmp .emit
.iso:
 cmp ebx,86
 jne .plus
 mov cl,60
 cmp byte [input_shift],0
 je .iso_alt
 mov cl,62
.iso_alt:
 cmp byte [input_altgr],0
 je .emit
 mov cl,124
 jmp .emit
.plus:
 cmp ebx,27
 jne .basic
 mov cl,43
 cmp byte [input_shift],0
 je .emit
 mov cl,42
 jmp .emit
.basic:
 cmp ebx,12
 jne .umlaut_u
 mov cl,0xdf
 cmp byte [input_shift],0
 je .emit
 mov cl,63
 jmp .emit
.umlaut_u:
 cmp ebx,26
 jne .umlaut_o
 mov cl,0xfc
 jmp .umlaut_case
.umlaut_o:
 cmp ebx,39
 jne .umlaut_a
 mov cl,0xf6
 jmp .umlaut_case
.umlaut_a:
 cmp ebx,40
 jne .map
 mov cl,0xe4
.umlaut_case:
 mov al,0
 cmp byte [input_shift],0
 setne al
 xor al,[input_caps]
 jz .emit
 sub cl,32
 jmp .emit
.map:
%endif
 cmp ebx,58
 jae .emit
 mov cl,[input_map+ebx]
 cmp byte [input_shift],0
 je .mapped
 mov cl,[input_shiftmap+ebx]
.mapped:
%if STAGE >= 30
 cmp byte [input_caps],0
 je .emit
 mov al,cl
 or al,32
 cmp al,97
 jb .emit
 cmp al,122
 ja .emit
 xor cl,32
%endif
.emit:
%if STAGE >= 30
 cmp byte [input_ctrl],0
 je .plain
 cmp byte [input_altgr],0
 jne .plain
 cmp cl,'a'
 jb .ctrl_upper
 cmp cl,'z'
 ja .plain
 sub cl,0x60
 jmp .plain
.ctrl_upper:
 cmp cl,'A'
 jb .plain
 cmp cl,'Z'
 ja .plain
 sub cl,0x40
.plain:
 cmp ebx,0x0f
 jne .not_task_tab
 test edx,2
 jnz .not_task_tab
 cmp byte [input_left_alt],0
 je .not_task_tab
 or edx,4
 xor ecx,ecx
 cmp byte [input_shift],0
 je .not_task_tab
 or edx,8
.not_task_tab:
 cmp ebx,0x3e
 jne .not_close158
 cmp byte [input_left_alt],0
 je .not_close158
 or edx,4
.not_close158:
 cmp byte [input_shift],0
 je .not_shift161
 or edx,8
.not_shift161:
 cmp byte [input_ctrl],0
 je .not_ctrl198
 or edx,0x20
.not_ctrl198:
%endif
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
%if STAGE >= 30
 cmp byte [input_mouse_id],0
 je .three
 cmp esi,4
 jne .done
 jmp .packet_ready
.three:
%endif
 cmp esi,3
 jne .done
%if STAGE >= 30
.packet_ready:
%endif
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
%if STAGE >= 30
 cmp byte [input_mouse_id],0
 je .emit_mouse
 mov al,[input_packet+3]
 cmp byte [input_mouse_id],3
 je .wheel_sign
 ; Explorer protocol ID 4: low nibble = vertical wheel, upper bits
 ; are buttons (or horizontal wheel, which this driver ignores).
 test al,0x40
 jnz .emit_mouse
 shl al,4
 sar al,4
.wheel_sign:
 cmp al,0x80
 jne .wheel_neg
 mov al,0x81 ; saturate the asymmetric signed-byte endpoint
.wheel_neg:
 neg al ; PS/2 negative means wheel up; common event positive means up
 mov dh,al
.emit_mouse:
%endif
 mov eax,2
 call input_push
.done: ret
input_head dd 0
input_tail dd 0
input_dropped dd 0
input_shift db 0
input_extended db 0
%if STAGE >= 30
input_caps db 0
input_altgr db 0
input_left_alt db 0
input_ctrl db 0
input_pause263 db 0
input_altchars db 123,91,93,125
%endif
input_mouse_count db 0
%if STAGE >= 30
input_mouse_id db 0
input_packet times 4 db 0
%else
input_packet times 3 db 0
%endif
align 4
input_queue times 32*16 db 0
input_held194 times 256 db 0
align 4
input_pressed200 times 256 dd 0
