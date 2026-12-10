; PIT channel 0, mode 2, approximately 100 Hz.
PIT_DIVISOR equ 11932

pit_init:
 push eax
 mov al,0x34
 out 0x43,al
 mov ax,PIT_DIVISOR
 out 0x40,al
 mov al,ah
 out 0x40,al
 pop eax
 ret
