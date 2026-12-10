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
 cmp dword [NATIVE_BASE+0x40],NATIVE_LOAD_BASE
 jb .done
 cmp dword [NATIVE_BASE+0x40],NATIVE_CODE_END
 jae .done
 cmp dword [NATIVE_BASE+0x44],NATIVE_LOAD_BASE
 jb .done
 cmp dword [NATIVE_BASE+0x44],NATIVE_CODE_END
 jae .done
 cmp dword [NATIVE_BASE+0xb4],0x35314e54
 jne .legacy
 cmp dword [NATIVE_BASE+0xb8],NATIVE_LOAD_BASE
 jb .legacy
 cmp dword [NATIVE_BASE+0xb8],NATIVE_CODE_END
 jae .legacy
 NC_ENTER
 push dword free_pages105
 push dword alloc_pages105
 push dword [timer_ticks]
 call [NATIVE_BASE+0xb8]
 NC_EXIT
 jmp .started
.legacy:
 NC_ENTER
 push dword [timer_ticks]
 call [NATIVE_BASE+0x40]
 NC_EXIT
.started:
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

; PMM-owned contiguous 20 KiB audio region. No user mapping or pageable DMA.
audio_dma190_boot:
 pushad
 cmp dword [NATIVE_BASE],0x344e4452
 jne .done
 cmp dword [NATIVE_BASE+0xe4],NATIVE_LOAD_BASE
 jb .done
 cmp dword [NATIVE_BASE+0xe4],NATIVE_CODE_END
 jae .done
 NC_ENTER
 push dword 11
 call [NATIVE_BASE+0xe4]
 NC_EXIT
 cmp eax,NATIVE_LOAD_BASE
 jb .done
 cmp eax,NATIVE_CODE_END
 jae .done
 mov ebx,eax
 push dword 5
 call alloc_pages105
 add esp,4
 test eax,eax
 jz .done
 mov esi,eax
 mov edi,eax
 xor eax,eax
 mov ecx,5120
 rep stosd
 NC_ENTER
 push esi
 call ebx
 NC_EXIT
 test eax,eax
 jz .done
 push dword 5
 push esi
 call free_pages105
 add esp,8
.done:
 popad
 ret
