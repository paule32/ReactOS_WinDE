; AL = CMOS index, AL = value. This kernel keeps NMI enabled.
; Port 70h latch is not reliably readable, so no attempt to save it.
cmos_read:
 pushfd
 cli
 and al,0x7f
 out 0x70,al
 in al,0x71
 popfd
 ret
