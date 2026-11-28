; Stage 18: two resident process descriptors, private CR3 and user mappings.
; All operations are boot-time, IF=0, no concurrent kernel mapping changes.
P_DIR equ 0
P_PID equ 4
P_TID equ 8
P_STATE equ 12
P_EXIT equ 16
P_SIZE equ 20
P_READY equ 1
P_RUNNING equ 2
P_EXITED equ 3

; EDI = empty descriptor, EDX = unique fixture PID/TID.
ps_create:
 pushad
 call alloc_page
 jc .bad
 mov [edi+P_DIR],eax
 mov [edi+P_PID],edx
 mov [edi+P_TID],edx
 mov dword [edi+P_STATE],P_READY
 mov esi,[ps_kernel_dir]
 push edi
 mov edi,eax
 mov ecx,1024
 cld
 rep movsd
 pop edi
 popad
 clc
 ret
.bad:
 popad
 stc
 ret

; EAX = directory physical address, shared supervisor mappings retained.
ps_switch:
 mov [page_directory],eax
 mov cr3,eax
 ret

; EDI = descriptor. Only destroy after switching back to bootstrap CR3.
ps_destroy:
 pushad
 mov eax,[edi+P_DIR]
 test eax,eax
 jz .ok
 cmp eax,[page_directory]
 je .bad
 cmp dword [eax+U_PDE],0
 jne .bad
 call free_page
 jc .bad
 mov ecx,P_SIZE/4
 xor eax,eax
 rep stosd
.ok:
 popad
 clc
 ret
.bad:
 popad
 stc
 ret

align 4
ps_kernel_dir dd 0
ps_before dd 0
ps_a: times P_SIZE db 0
ps_b: times P_SIZE db 0
