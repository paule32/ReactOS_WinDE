; Legacy 8042, single CPU. Init with IF=0, after all user tests.
; All polling bounded. No IRQ enabled until both devices acknowledge.
ps2_wait_in:
 mov ecx,100000
.loop:
 in al,0x64
 test al,2
 jz .ok
 loop .loop
 stc
 ret
.ok: clc
 ret

ps2_cmd:
 push eax
 call ps2_wait_in
 pop eax
 jc .bad
 out 0x64,al
 clc
.bad: ret

ps2_data:
 push eax
 call ps2_wait_in
 pop eax
 jc .bad
 out 0x60,al
 clc
.bad: ret

ps2_read:
 mov ecx,100000
.loop:
 in al,0x64
 test al,1
 jnz .ok
 loop .loop
 stc
 ret
.ok:
 in al,0x60
 clc
 ret

ps2_key_cmd:
 call ps2_data
 jc .bad
 call ps2_read
 jc .bad
 cmp al,0xfa
 jne .fail
 clc
.bad: ret
.fail: stc
 ret

ps2_mouse_cmd:
 push eax
 mov al,0xd4
 call ps2_cmd
 pop eax
 jc .bad
 call ps2_data
 jc .bad
 call ps2_read
 jc .bad
 cmp al,0xfa
 jne .fail
 clc
.bad: ret
.fail: stc
 ret

ps2_init:
 pushfd
 cli
 pushad
 mov al,0xad
 call ps2_cmd
 jc .fail
 mov al,0xa7
 call ps2_cmd
 jc .fail
 mov ecx,32
.flush:
 in al,0x64
 test al,1
 jz .config
 in al,0x60
 loop .flush
 jmp .fail
.config:
 mov al,0x20
 call ps2_cmd
 jc .fail
 call ps2_read
 jc .fail
 and al,0x8c ; IRQs and port-disable bits cleared, translation explicit below
 or al,0x70 ; translation on, both ports disabled while configuring
 mov [ps2_config],al
 mov al,0x60
 call ps2_cmd
 jc .fail
 mov al,[ps2_config]
 call ps2_data
 jc .fail
 mov al,0xae
 call ps2_cmd
 jc .fail
 mov al,0xf5
 call ps2_key_cmd
 jc .fail
 mov al,0xf0
 call ps2_key_cmd
 jc .fail
 mov al,2
 call ps2_key_cmd
 jc .fail
 mov al,0xf4
 call ps2_key_cmd
 jc .fail
 mov al,0xad
 call ps2_cmd
 jc .fail
 mov al,0xa8
 call ps2_cmd
 jc .fail
 mov al,0xf6
 call ps2_mouse_cmd
 jc .fail
%if STAGE >= 30
 ; dBASE, Windows and Amiga consume the common signed wheel event.
 ; Only C64 retains the legacy three-byte mouse packets.
 cmp dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI
 je .probe_wheel153
 cmp dword [BI+BI_TARGET],BOOT_TARGET_AMIGA
 je .probe_wheel153
 cmp dword [BI+BI_TARGET],BOOT_TARGET_DESKTOP
 jne .enable_mouse
.probe_wheel153:
 call ps2_wheel_probe
 jnc .enable_mouse
 ; Unsupported protocol: reset defaults and keep normal mouse input.
 mov byte [input_mouse_id],0
 mov al,0xf6
 call ps2_mouse_cmd
 jc .fail
.enable_mouse:
%endif
 mov al,0xf4
 call ps2_mouse_cmd
 jc .fail
 mov al,0xae
 call ps2_cmd
 jc .fail
 mov al,0x60
 call ps2_cmd
 jc .fail
 mov al,[ps2_config]
 and al,0xcf
 or al,3
 call ps2_data
 jc .fail
 in al,0xa1
 and al,0xef
 out 0xa1,al
 in al,0x21
 and al,0xf9
 out 0x21,al
 mov byte [ps2_ready200],1
 popad
 popfd
 clc
 ret
.fail:
 ; PIC remains masked for input. Timer unchanged.
 popad
 popfd
 stc
 ret
%if STAGE >= 30
ps2_wheel_probe:
 mov byte [input_mouse_id],0
 mov al,0xf3
 call ps2_mouse_cmd
 jc .bad
 mov al,200
 call ps2_mouse_cmd
 jc .bad
 mov al,0xf3
 call ps2_mouse_cmd
 jc .bad
 mov al,100
 call ps2_mouse_cmd
 jc .bad
 mov al,0xf3
 call ps2_mouse_cmd
 jc .bad
 mov al,80
 call ps2_mouse_cmd
 jc .bad
 mov al,0xf2
 call ps2_mouse_cmd
 jc .bad
 call ps2_read
 jc .bad
 cmp al,0
 je .ok
 cmp al,3
 je .wheel
 cmp al,4
 jne .bad
.wheel:
 mov [input_mouse_id],al
 mov esi,ps2_wheel_ready
 call debug_string
.ok: clc
 ret
.bad: stc
 ret
ps2_wheel_ready db 'PS2 WHEEL READY',10,0
%endif
ps2_config db 0
; IRQ1/12 share controller. Route by AUX status, not IRQ number.
ps2_irq:
 pushad
 mov ebp,32
.next:
 in al,0x64
 test al,1
 jz .done
 mov ah,al
 in al,0x60
 test ah,0xc0
 jnz .advance
 test ah,0x20
 jnz .mouse
 call input_key
 jmp .advance
.mouse:
 call input_mouse
.advance:
 dec ebp
 jnz .next
.done:
 popad
 ret

; Ring-3 SHELL32/EDIT calls mask IRQs for the duration of a dispatch.
; Read any pending controller bytes before the next queued event, including
; break sequences for which a second edge-triggered IRQ may have been lost.
ps2_poll200:
 cmp byte [ps2_ready200],1
 jne .done
 pushfd
 cli
 call ps2_irq
 popfd
.done: ret
ps2_ready200 db 0
