; Trusted kernel buffers; x86 stdcall memory routines.
; RtlCopyMemory requires non-overlapping ranges. Move supports overlap.
RtlCopyMemory:
 push esi
 push edi
 mov edi,[esp+12]
 mov esi,[esp+16]
 mov ecx,[esp+20]
 cld
 rep movsb
 pop edi
 pop esi
 ret 12

RtlMoveMemory:
 push esi
 push edi
 mov edi,[esp+12]
 mov esi,[esp+16]
 mov ecx,[esp+20]
 cld
 test ecx,ecx
 jz .done
 cmp edi,esi
 jbe .forward
 mov eax,edi
 sub eax,esi
 cmp eax,ecx
 jae .forward
 lea edi,[edi+ecx-1]
 lea esi,[esi+ecx-1]
 std
 rep movsb
 cld
 jmp .done
.forward:
 rep movsb
.done:
 pop edi
 pop esi
 ret 12

RtlZeroMemory:
 push edi
 mov edi,[esp+8]
 mov ecx,[esp+12]
 xor eax,eax
 cld
 rep stosb
 pop edi
 ret 8

RtlFillMemory:
 push edi
 mov edi,[esp+8]
 mov ecx,[esp+12]
 mov eax,[esp+16]
 cld
 rep stosb
 pop edi
 ret 12
; Private literal logging, no printf format expansion. Return bytes or error.
RedeDebugString:
 push esi
 mov esi,[esp+8]
 test esi,esi
 jz .bad
 xor ecx,ecx
.scan:
 cmp ecx,256
 jae .bad
 cmp byte [esi+ecx],0
 je .emit
 inc ecx
 jmp .scan
.emit:
 push ecx
 cld
 call debug_string
 pop eax
 pop esi
 ret 4
.bad:
 mov eax,STATUS_INVALID_PARAMETER
 pop esi
 ret 4
