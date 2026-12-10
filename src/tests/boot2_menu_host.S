# x86-64 host bridge for the 16-bit VGA menu. BIOS/segments are simulated.
.text
mock_rtc:
 mov cx,word ptr [rtc_hm]
 mov dx,word ptr [rtc_s]
 cmp byte ptr [rtc_error],0
 jne .rtc_bad
 clc
 ret
.rtc_bad:
 stc
 ret

mock_key:
 cmp ah,1
 jne .read_key
 cmp byte ptr [key_pending],0
 ret
.read_key:
 mov ax,word ptr [key_value]
 mov byte ptr [key_pending],0
 ret

text_mode:
 mov byte ptr [chosen],1
 ret

desktop_mode:
 mov byte ptr [chosen],2
 ret

c64_mode:
 mov byte ptr [chosen],3
 ret

amiga_mode:
 mov byte ptr [chosen],4
 ret
.global run_boot_menu,run_menu_loop,run_menu_draw
run_boot_menu:
 lea rax,[rip+boot_menu]
 jmp run_common

run_menu_loop:
 lea rax,[rip+main_bootmenu_loop]
 jmp run_common

run_menu_draw:
 lea rax,[rip+boot_menu_draw]

run_common:
 push rbx
 push rbp
 push r15
 lea r15,[rip+screen]
 xor edi,edi
 xor esi,esi
 xor ecx,ecx
 call rax
 pop r15
 pop rbp
 pop rbx
 ret
.section .note.GNU-stack,"",@progbits
