; Private Stage 14 ABI. Fixed offsets verified by make_sys.py.
bits 32
org 0x401000
; DriverEntry(context, RegistryPath), stdcall; context holds dispatch/unload.
DriverEntry:
 mov edx,[esp+4]
 mov dword [edx],0x401040
 mov dword [edx+4],0x401080
 push byte 41
 call [dword 0x402080]
 cmp eax,42
 jne .bad
 push byte 0x21
 call [dword 0x402090]
 xor eax,eax
 ret 8
.bad:
 mov eax,0xc000000d
 ret 8
 times 0x40-($-$$) db 0
; Dispatch(device, IRP), private stdcall; completion helper takes 3 args.
DriverDispatch:
 mov edx,[esp+8]
 xor ecx,ecx
 mov eax,0xc0000010
 cmp dword [edx+4],3
 jne .complete
 mov eax,0xc0000023
 cmp dword [edx+12],4
 jb .complete
 push edi
 mov edi,[edx+8]
 mov dword [edi],0x57444d31
 pop edi
 mov ecx,4
 xor eax,eax
.complete:
 push ecx
 push eax
 push edx
 call [dword 0x402084]
 ret 8
 times 0x80-($-$$) db 0
; DriverUnload(context)
DriverUnload:
 mov eax,[esp+4]
 mov dword [eax+8],1
 ret 4
