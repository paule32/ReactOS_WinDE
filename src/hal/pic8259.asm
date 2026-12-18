; Legacy dual 8259A, called with IF=0. Only IRQ0 is unmasked.
pic_wait:
 out 0x80,al
 ret

pic_init:
 push eax
 mov al,0xff
 out 0x21,al
 out 0xa1,al
 mov al,0x11
 out 0x20,al
 call pic_wait
 out 0xa0,al
 call pic_wait
%ifdef SHELL54
 ; Reserve 20h..2Fh for software gates (DOS21, NT2E).
 mov al,0x30
%else
 mov al,0x20
%endif
 out 0x21,al
 call pic_wait
%ifdef SHELL54
 mov al,0x38
%else
 mov al,0x28
%endif
 out 0xa1,al
 call pic_wait
 mov al,4
 out 0x21,al
 call pic_wait
 mov al,2
 out 0xa1,al
 call pic_wait
 mov al,1
 out 0x21,al
 call pic_wait
 out 0xa1,al
 call pic_wait
 mov al,0xff
 out 0x21,al
 out 0xa1,al
 pop eax
 ret

pic_enable_timer:
 mov al,0xfe
 out 0x21,al
 ret
