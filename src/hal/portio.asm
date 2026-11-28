; NT-style x86 stdcall adapters, privileged kernel only.
%macro PORT_READ 2
%1:
 mov edx,[esp+4]
 xor eax,eax
 in %2,dx
 ret 4
%endmacro
%macro PORT_WRITE 2
%1:
 mov edx,[esp+4]
 mov eax,[esp+8]
 out dx,%2
 ret 8
%endmacro
PORT_READ READ_PORT_UCHAR,al
PORT_READ READ_PORT_USHORT,ax
PORT_READ READ_PORT_ULONG,eax
PORT_WRITE WRITE_PORT_UCHAR,al
PORT_WRITE WRITE_PORT_USHORT,ax
PORT_WRITE WRITE_PORT_ULONG,eax
