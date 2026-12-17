; Private IA-32 GMP32 Project 286 layout, NASM client declarations.
; All routines use cdecl. Register allocator callbacks before first init.
%ifndef REDE_GMP32_INC
%define REDE_GMP32_INC
struc GMP32_Z
    .capacity resd 1
    .used     resd 1
    .sign     resd 1
    .limbs    resd 1
endstruc
struc GMP32_Q
    .num      resb GMP32_Z_size
    .den      resb GMP32_Z_size
endstruc
struc GMP32_F
    .rational resb GMP32_Q_size
    .bits     resd 1
endstruc
%define GMP32_LIMB_BITS 32
%endif
