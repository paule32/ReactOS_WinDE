; Stage 30 Fix 17: verify the CPU mode before entering either retro UI.
; All routines run in the existing kernel, not in BIOS real mode.
; Snapshot predicate: EAX=CR0, EDX=EFLAGS, ECX=LAR(CS), EBX=LAR(SS).
; CF clear only for protected + paged, non-v86, 32-bit ring-0 segments.
; Accessed and granularity bits are intentionally not tested.
retro_pm32_validate:
 and eax,0x80000001            ; PG | PE
 cmp eax,0x80000001
 jne .bad
 test edx,0x00020000           ; VM
 jnz .bad
 and ecx,0x0060fe00            ; D/B, L, P, DPL, S, type (without A)
 cmp ecx,0x00409a00            ; 32-bit present ring-0 readable code
 jne .bad
 and ebx,0x0060fe00
 cmp ebx,0x00409200            ; 32-bit present ring-0 writable data
 jne .bad
 clc
 ret
.bad:
 stc
 ret

; Hardware snapshot. No state changes. Preserves all general registers.
retro_pm32_check:
 pushad
 xor eax,eax
 mov ax,cs
 cmp ax,0x08
 jne .bad
 lar ecx,eax
 jnz .bad                      ; LAR success is ZF=1
 mov ax,ds
 cmp ax,0x10
 jne .bad
 mov ax,es
 cmp ax,0x10
 jne .bad
 mov ax,ss
 cmp ax,0x10
 jne .bad
 lar ebx,eax
 jnz .bad
 pushfd
 pop edx
 mov eax,cr0
 call retro_pm32_validate
 jc .bad
 popad
 clc
 ret
.bad:
 popad
 stc
 ret

; Called before either native or fallback retro renderer. CF failure is fatal.
retro_pm32_start:
 pushad
 call retro_pm32_check
 jc .bad
 mov esi,retro_pm32_c64_msg
 cmp dword [BI+BI_TARGET],BOOT_TARGET_C64
 je .report
 mov esi,retro_pm32_amiga_msg
 cmp dword [BI+BI_TARGET],BOOT_TARGET_AMIGA
 jne .bad
.report:
 call debug_string
 popad
 clc
 ret
.bad:
 mov esi,retro_pm32_error_msg
 call debug_string
 popad
 stc
 ret
retro_pm32_c64_msg db 'C64 PM32 PAGING OK',10,0
retro_pm32_amiga_msg db 'AMIGA PM32 PAGING OK',10,0
retro_pm32_error_msg db 'RETRO PM32 ERROR',10,0
