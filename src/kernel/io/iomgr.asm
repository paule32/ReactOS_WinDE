; Serialized single CPU operations. Callbacks run with IF=0 and must not block.
; All public routines preserve GPRs except EAX; CF reports API failure.
%macro IO_ENTER 0
 OB_ENTER
%endmacro
%macro IO_OK 0
 OB_OK
%endmacro
%macro IO_BAD 0
 OB_BAD
%endmacro
; EAX object, EDI table, ECX count, EDX stride -> EDI record.
io_find:
 test eax,eax
 jz .bad
.loop:
 cmp [edi],eax
 je .ok
 add edi,edx
 loop .loop
.bad:
 stc
 ret
.ok:
 clc
 ret
; EDI table, ECX count, EDX stride -> free record.
io_slot:
.loop:
 cmp dword [edi],0
 je .ok
 add edi,edx
 loop .loop
 stc
 ret
.ok:
 clc
 ret
align 4
io_drivers: times IO_MAX*D_SIZE db 0
io_devices: times IO_MAX*V_SIZE db 0
io_irps: times IRP_MAX*I_SIZE db 0
io_busy: dd 0
