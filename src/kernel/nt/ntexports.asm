; EAX import name RVA, EDX module RVA. Preserve EBX (descriptor).
nt_resolve_import:
 push ebx
 push ebp
 push edi
 mov ebp,eax
 mov edi,nt_export_table
.next:
 cmp dword [edi],0
 je .bad
 mov eax,edx
 mov esi,[edi]
 call pe_name
 jc .advance
 mov eax,ebp
 mov esi,[edi+4]
 call pe_name
 jc .advance
 mov eax,[edi+8]
 pop edi
 pop ebp
 pop ebx
 clc
 ret
.advance:
 add edi,12
 jmp .next
.bad:
 pop edi
 pop ebp
 pop ebx
 stc
 ret
nt_import_target dd 0
nt_hal_name db 'hal.dll',0
%macro NT_ENTRY 2
 dd %1,nt_name_%2,%2
%endmacro
nt_name_ExAllocatePoolWithTag db 'ExAllocatePoolWithTag',0
nt_name_ExFreePoolWithTag db 'ExFreePoolWithTag',0
nt_name_ExFreePool db 'ExFreePool',0
nt_name_ZwClose db 'ZwClose',0
nt_name_ObfDereferenceObject db 'ObfDereferenceObject',0
nt_name_RtlCompareMemory db 'RtlCompareMemory',0
nt_name_RtlInitAnsiString db 'RtlInitAnsiString',0
nt_name_RtlInitUnicodeString db 'RtlInitUnicodeString',0
nt_name_KeQueryTickCount db 'KeQueryTickCount',0
nt_name_HalGetBusData db 'HalGetBusData',0
nt_name_READ_PORT_UCHAR db 'READ_PORT_UCHAR',0
nt_name_READ_PORT_USHORT db 'READ_PORT_USHORT',0
nt_name_READ_PORT_ULONG db 'READ_PORT_ULONG',0
nt_name_WRITE_PORT_UCHAR db 'WRITE_PORT_UCHAR',0
nt_name_WRITE_PORT_USHORT db 'WRITE_PORT_USHORT',0
nt_name_WRITE_PORT_ULONG db 'WRITE_PORT_ULONG',0
%if STAGE >= 14
nt_name_RedeCompleteIrp db 'RedeCompleteIrp',0
%endif
align 4
nt_export_table:
 dd pe_dll_name,pe_import_name,pe_demo_add_one
 NT_ENTRY pe_dll_name,ExAllocatePoolWithTag
 NT_ENTRY pe_dll_name,ExFreePoolWithTag
 NT_ENTRY pe_dll_name,ExFreePool
 NT_ENTRY pe_dll_name,ZwClose
 NT_ENTRY pe_dll_name,ObfDereferenceObject
 NT_ENTRY pe_dll_name,RtlCompareMemory
 NT_ENTRY pe_dll_name,RtlInitAnsiString
 NT_ENTRY pe_dll_name,RtlInitUnicodeString
 NT_ENTRY pe_dll_name,KeQueryTickCount
 NT_ENTRY nt_hal_name,HalGetBusData
 NT_ENTRY nt_hal_name,READ_PORT_UCHAR
 NT_ENTRY nt_hal_name,READ_PORT_USHORT
 NT_ENTRY nt_hal_name,READ_PORT_ULONG
 NT_ENTRY nt_hal_name,WRITE_PORT_UCHAR
 NT_ENTRY nt_hal_name,WRITE_PORT_USHORT
 NT_ENTRY nt_hal_name,WRITE_PORT_ULONG
%if STAGE >= 14
 NT_ENTRY pe_dll_name,RedeCompleteIrp
%endif
 dd 0,0,0
