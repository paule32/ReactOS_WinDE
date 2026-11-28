; Called by IDT common handler with EBP pointing to PUSHAD frame.
; Only a deliberately armed supervisor not-present read may resume.
pagefault_probe_handler:
 cmp byte [pf_armed],1
 jne .bad
 cmp dword [ebp+36],0
 jne .bad
 cmp dword [ebp+40],pf_probe
 jne .bad
 mov eax,cr2
 cmp eax,VMM_ALIAS
 jne .bad
 mov dword [ebp+40],pf_resume
 mov byte [pf_seen],1
 clc
 ret
.bad:
 stc
 ret
pf_seen db 0
pf_armed db 0
