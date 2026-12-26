; Single CPU compositor telemetry. Counters are modulo 2^64.
; Exclude boot RAM target. Timing includes optional hardware notification.
video292_record:
 pushfd
 cli
 pushad
 cmp dword [comp_hw_base],COMP353_BOOT
 je .done
 add dword [video292_stats+8],1
 adc dword [video292_stats+12],0
 cmp dword [comp_changed],0
 je .done
 add dword [video292_stats+16],1
 adc dword [video292_stats+20],0
 mov eax,[comp_changed]
 add [video292_stats+24],eax
 adc dword [video292_stats+28],0
 mov eax,[comp_written_bytes152]
 add [video292_stats+32],eax
 adc dword [video292_stats+36],0
 mov eax,[timer_ticks]
 sub eax,[video292_start]
 add [video292_stats+40],eax
 adc dword [video292_stats+44],0
 cmp eax,[video292_stats+48]
 jae .max
 mov [video292_stats+48],eax
.max:
 cmp eax,[video292_stats+52]
 jbe .done
 mov [video292_stats+52],eax
.done:
 popad
 popfd
 ret
; EDI = writable kernel buffer of 60 bytes. Preserve registers and flags.
video292_snapshot:
 pushfd
 cli
 pushad
 cld
 mov esi,video292_stats
 mov ecx,14
 rep movsd
 mov eax,[timer_ticks]
 stosd
 popad
 popfd
 ret
align 4
video292_start dd 0
video292_stats:
 dd 60,1
 times 10 dd 0
 dd -1,0
