; Private native API, appended after the Stage 29 Explorer entries.
; Network availability must not depend on FAT32/Registry native_ready.
net30_boot:
 pushad
 cmp dword [NATIVE_BASE],0x344e4452
 jne .done
 cmp dword [NATIVE_BASE+4],1
 jne .done
 cmp dword [NATIVE_BASE+0x48],0x3033544e
 jne .done
 cmp dword [NATIVE_BASE+0x40],0x40000
 jb .done
 cmp dword [NATIVE_BASE+0x40],0x50000
 jae .done
 cmp dword [NATIVE_BASE+0x44],0x40000
 jb .done
 cmp dword [NATIVE_BASE+0x44],0x50000
 jae .done
 NC_ENTER
 push dword [timer_ticks]
 call [NATIVE_BASE+0x40]
 NC_EXIT
 test eax,eax
 jnz .done
 mov byte [net30_enabled],1
.done:
 popad
 ret
net30_idle:
 cmp byte [net30_enabled],1
 jne .done
 NC_ENTER
 push dword [timer_ticks]
 call [NATIVE_BASE+0x44]
 NC_EXIT
 test eax,eax
 jz .done
 mov byte [net30_enabled],0
.done:
 ret
net30_enabled db 0
