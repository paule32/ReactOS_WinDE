; Native UHCI/HID module: no FAT mount or graphics dependency. Idle-only.
usb30_boot:
 pushad
 cmp dword [NATIVE_BASE],0x344e4452
 jne .done
 cmp dword [NATIVE_BASE+0x5c],0x31444948
 jne .done
 NC_ENTER
 push dword [timer_ticks]
 call [NATIVE_BASE+0x60]
 NC_EXIT
 test eax,eax
 jnz .done
 mov byte [usb30_enabled],1
.done: popad
 ret

usb30_idle:
 pushad
 cmp byte [usb30_enabled],1
 jne .done
 mov ebx,8
.loop:
 NC_ENTER
 push dword usb30_event
 push dword [timer_ticks]
 call [NATIVE_BASE+0x64]
 NC_EXIT
 test eax,eax
 js .failed
 jz .done
 ; The PS/2 IRQ handler is another producer: exclude IRQs while
 ; publishing a full 16-byte event to the existing common ring.
 pushfd
 cli
 push ebx
 mov eax,[usb30_event]
 mov ebx,[usb30_event+4]
 mov ecx,[usb30_event+8]
 mov edx,[usb30_event+12]
 call input_push
 pop ebx
 popfd
 cmp dword [usb30_event],2
 jne .keyboard
 cmp byte [usb30_mouse_seen],0
 jne .next
 mov byte [usb30_mouse_seen],1
 mov esi,usb30_mouse_msg
 call debug_string
 jmp .next
.keyboard:
 cmp dword [usb30_event+8],'z'
 jne .next
 mov esi,usb30_key_msg
 call debug_string
.next:
 dec ebx
 jnz .loop
 jmp .done
.failed: mov byte [usb30_enabled],0
.done: popad
 ret
usb30_mouse_msg db 'USB HID MOUSE EVENT OK',10,0
usb30_mouse_seen db 0
usb30_key_msg db 'USB HID KEY Z OK',10,0
usb30_enabled db 0
align 4
usb30_event times 4 dd 0
