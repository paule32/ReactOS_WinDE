; HAL initialization and read-only hardware discovery.
hal_init:
 call pci_scan
 call rtc_read
 setnc byte [hal_rtc_valid]
 clc
 ret

hal_selftest:
 call hal_init
 ; PCI may be absent on older PCs. CI requires PCI separately.
 cmp dword [pci_count],0
 je .rtc
 mov eax,[pci_devices+4]
 call pci_find_device
 jc .bad
 mov ebx,eax
 call pci_read32
 jc .bad
 cmp eax,[pci_devices+4]
 jne .bad
 mov eax,ebx
 call pci_read16
 jc .bad
 movzx edx,word [pci_devices+4]
 cmp eax,edx
 jne .bad
 lea eax,[ebx+1]
 call pci_read8
 jc .bad
 movzx edx,byte [pci_devices+5]
 cmp eax,edx
 jne .bad
 ; Verify the NT-style PCI configuration read adapter against inventory.
 mov eax,ebx
 shr eax,11
 and eax,31
 mov edx,ebx
 shr edx,3
 and edx,0xe0
 or eax,edx
 mov edx,ebx
 shr edx,16
 push dword 4
 push dword hal_test_config
 push eax
 push edx
 push dword 4
 call HalGetBusData
 cmp eax,4
 jne .bad
 mov eax,[hal_test_config]
 cmp eax,[pci_devices+4]
 jne .bad
 ; Verify BAR access without changing PCI configuration.
 lea eax,[ebx+0x0e]
 call pci_read8
 and eax,0x7f
 cmp eax,1
 ja .port
 mov eax,ebx
 xor ecx,ecx
 call pci_get_bar
 jc .bad
 mov edx,eax
 lea eax,[ebx+0x10]
 call pci_read32
 jc .bad
 cmp eax,edx
 jne .bad
.port:
 push dword 0x21
 call READ_PORT_UCHAR
 cmp al,0xfe
 jne .bad
 mov esi,hal_pci_ok
 call debug_string
.rtc:
 cmp byte [hal_rtc_valid],1
 jne .skip_rtc
 mov esi,hal_rtc_ok
 call debug_string
.skip_rtc:
 mov esi,hal_ok
 call debug_string
 clc
 ret
.bad:
 mov esi,hal_error
 call debug_string
 stc
 ret
align 4
hal_test_config dd 0
hal_rtc_valid db 0
hal_pci_ok db 'HAL PCI OK',10,0
hal_rtc_ok db 'HAL RTC OK',10,0
hal_ok db 'HAL SELFTEST OK',10,0
hal_error db 'HAL SELFTEST ERROR',10,0
hal_pci_msg db 'PCI devices (hex): ',0
