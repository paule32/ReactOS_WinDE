; GMP32 Project 286: standalone IA-32, cdecl, no CRT imports.
; Derived from reference286.c. Normal build: NASM -f win32.
; Independent GMP-shaped API subset; not GNU GMP or its binary ABI.
bits 32
section .text code align=16

global _mp_set_memory_functions
align 16, db 0x90
_mp_set_memory_functions:
    mov	eax, dword [esp + 12]
    mov	ecx, dword [esp + 8]
    mov	edx, dword [esp + 4]
    mov	dword [_allocfn], edx
    mov	dword [_resizefn], ecx
    mov	dword [_freefn], eax
    ret
; -- End function

global _mpz_init
align 16, db 0x90
_mpz_init:
    mov	eax, dword [esp + 4]
    mov	dword [eax + 4], 0
    mov	dword [eax], 0
    mov	dword [eax + 8], 0
    mov	dword [eax + 12], 0
    ret
; -- End function

global _mpz_clear
align 16, db 0x90
_mpz_clear:
    push	esi
    mov	esi, dword [esp + 8]
    mov	eax, dword [esi + 12]
    test	eax, eax
    je	LBB2_2
    mov	ecx, dword [esi]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB2_2:
    mov	dword [esi + 4], 0
    mov	dword [esi], 0
    mov	dword [esi + 8], 0
    mov	dword [esi + 12], 0
    pop	esi
    ret
; -- End function

global _mpz_set
align 16, db 0x90
_mpz_set:
    push	ebx
    push	edi
    push	esi
    mov	edi, dword [esp + 20]
    mov	esi, dword [esp + 16]
    cmp	esi, edi
    je	LBB3_17
    mov	ebx, dword [edi + 4]
    mov	eax, dword [esi]
    cmp	eax, ebx
    jae	LBB3_13
    cmp	ebx, 67108864
    jae	LBB3_18
    cmp	eax, 33554432
    setb	cl
    mov	edx, eax
    shl	edx, cl
    cmp	ebx, edx
    ja	LBB3_5
    mov	ebx, edx
LBB3_5:
    cmp	ebx, 3
    jae	LBB3_7
    mov	ebx, 2
LBB3_7:
    mov	ecx, dword [esi + 12]
    test	ecx, ecx
    je	LBB3_9
    lea	edx, [4*ebx]
    shl	eax, 2
    push	edx
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB3_11
LBB3_9:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB3_18
    lea	ecx, [4*ebx]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB3_18
LBB3_11:
    test	eax, eax
    je	LBB3_18
    mov	dword [esi + 12], eax
    mov	dword [esi], ebx
LBB3_13:
    mov	ecx, dword [edi + 4]
    test	ecx, ecx
    je	LBB3_16
    xor	eax, eax
align 16, db 0x90
LBB3_15:
    mov	ecx, dword [edi + 12]
    mov	ecx, dword [ecx + 4*eax]
    mov	edx, dword [esi + 12]
    mov	dword [edx + 4*eax], ecx
    inc	eax
    mov	ecx, dword [edi + 4]
    cmp	eax, ecx
    jb	LBB3_15
LBB3_16:
    mov	dword [esi + 4], ecx
    mov	eax, dword [edi + 8]
    mov	dword [esi + 8], eax
LBB3_17:
    pop	esi
    pop	edi
    pop	ebx
    ret
LBB3_18:
    ud2
; -- End function

global _mpz_set_ui
align 16, db 0x90
_mpz_set_ui:
    push	esi
    mov	esi, dword [esp + 8]
    mov	eax, dword [esi]
    cmp	eax, 1
    ja	LBB4_7
    mov	ecx, dword [esi + 12]
    test	ecx, ecx
    je	LBB4_3
    shl	eax, 2
    push	8
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB4_5
LBB4_3:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB4_10
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB4_10
LBB4_5:
    test	eax, eax
    je	LBB4_10
    mov	dword [esi + 12], eax
    mov	dword [esi], 2
LBB4_7:
    mov	ecx, dword [esp + 12]
    mov	eax, dword [esi + 12]
    mov	dword [eax], ecx
    mov	eax, dword [esi + 12]
    mov	dword [eax + 4], 0
    mov	edx, dword [esi + 12]
    xor	eax, eax
    test	ecx, ecx
    setne	al
    cmp	dword [edx + 4], 0
    mov	ecx, eax
    je	LBB4_9
    mov	ecx, 2
LBB4_9:
    mov	dword [esi + 4], ecx
    mov	dword [esi + 8], eax
    pop	esi
    ret
LBB4_10:
    ud2
; -- End function

global _mpz_set_si
align 16, db 0x90
_mpz_set_si:
    push	esi
    mov	esi, dword [esp + 8]
    mov	eax, dword [esi]
    cmp	eax, 1
    ja	LBB5_7
    mov	ecx, dword [esi + 12]
    test	ecx, ecx
    je	LBB5_3
    shl	eax, 2
    push	8
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB5_5
LBB5_3:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB5_12
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB5_12
LBB5_5:
    test	eax, eax
    je	LBB5_12
    mov	dword [esi + 12], eax
    mov	dword [esi], 2
LBB5_7:
    mov	ecx, dword [esp + 12]
    mov	eax, ecx
    sar	eax, 31
    mov	edx, ecx
    xor	edx, eax
    sub	edx, eax
    mov	eax, dword [esi + 12]
    mov	dword [eax], edx
    mov	eax, dword [esi + 12]
    mov	dword [eax + 4], 0
    mov	edx, dword [esi + 12]
    xor	eax, eax
    test	ecx, ecx
    setne	al
    mov	ecx, eax
    jns	LBB5_9
    mov	ecx, -1
LBB5_9:
    cmp	dword [edx + 4], 0
    je	LBB5_11
    mov	eax, 2
LBB5_11:
    mov	dword [esi + 4], eax
    mov	dword [esi + 8], ecx
    pop	esi
    ret
LBB5_12:
    ud2
; -- End function

global _mpz_cmp
align 16, db 0x90
_mpz_cmp:
    push	ebp
    push	ebx
    push	edi
    push	esi
    mov	eax, dword [esp + 24]
    mov	edx, dword [esp + 20]
    mov	ecx, dword [edx + 8]
    cmp	ecx, dword [eax + 8]
    jne	LBB6_1
    mov	esi, dword [edx + 4]
    mov	edi, dword [eax + 4]
    cmp	esi, edi
    jne	LBB6_11
    mov	edi, esi
align 16, db 0x90
LBB6_4:
    sub	edi, 1
    jb	LBB6_5
    mov	ebx, dword [edx + 12]
    mov	ebx, dword [ebx + 4*esi - 4]
    mov	ebp, dword [eax + 12]
    mov	ebp, dword [ebp + 4*esi - 4]
    cmp	ebx, ebp
    mov	esi, edi
    je	LBB6_4
    xor	eax, eax
    cmp	ebp, ebx
    jmp	LBB6_8
LBB6_1:
    setg	al
    movzx	eax, al
    lea	eax, [eax + eax - 1]
    jmp	LBB6_10
LBB6_11:
    xor	eax, eax
    cmp	edi, esi
LBB6_8:
    adc	eax, -1
    or	eax, 1
    jmp	LBB6_9
LBB6_5:
    xor	eax, eax
LBB6_9:
    imul	eax, ecx
LBB6_10:
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
; -- End function

global _mpz_cmp_ui
align 16, db 0x90
_mpz_cmp_ui:
    push	ebp
    push	ebx
    push	edi
    push	esi
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB7_13
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB7_13
    mov	ecx, dword [esp + 24]
    mov	edx, dword [esp + 20]
    mov	dword [eax], ecx
    mov	dword [eax + 4], 0
    xor	ebx, ebx
    test	ecx, ecx
    setne	bl
    mov	ecx, dword [edx + 8]
    cmp	ecx, ebx
    jne	LBB7_3
    mov	edi, dword [edx + 4]
    cmp	edi, ebx
    jne	LBB7_14
    mov	esi, edi
align 16, db 0x90
LBB7_6:
    sub	esi, 1
    jb	LBB7_7
    mov	ebx, dword [edx + 12]
    mov	ebx, dword [ebx + 4*edi - 4]
    mov	ebp, dword [eax + 4*edi - 4]
    cmp	ebx, ebp
    mov	edi, esi
    je	LBB7_6
    xor	esi, esi
    cmp	ebp, ebx
    jmp	LBB7_10
LBB7_3:
    setg	cl
    movzx	ecx, cl
    lea	esi, [ecx + ecx - 1]
    jmp	LBB7_12
LBB7_14:
    xor	esi, esi
    cmp	ebx, edi
LBB7_10:
    adc	esi, -1
    or	esi, 1
    jmp	LBB7_11
LBB7_7:
    xor	esi, esi
LBB7_11:
    imul	esi, ecx
LBB7_12:
    push	8
    push	eax
    call	dword [_freefn]
    add	esp, 8
    mov	eax, esi
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB7_13:
    ud2
; -- End function

global _mpz_cmp_si
align 16, db 0x90
_mpz_cmp_si:
    push	ebp
    push	ebx
    push	edi
    push	esi
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB8_15
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB8_15
    mov	ecx, dword [esp + 24]
    mov	edx, dword [esp + 20]
    mov	esi, ecx
    sar	esi, 31
    mov	edi, ecx
    xor	edi, esi
    sub	edi, esi
    mov	dword [eax], edi
    mov	dword [eax + 4], 0
    xor	ebx, ebx
    test	ecx, ecx
    setne	bl
    mov	esi, ebx
    jns	LBB8_4
    mov	esi, -1
LBB8_4:
    mov	ecx, dword [edx + 8]
    cmp	ecx, esi
    jne	LBB8_5
    mov	edi, dword [edx + 4]
    cmp	edi, ebx
    jne	LBB8_16
    mov	esi, edi
align 16, db 0x90
LBB8_8:
    sub	esi, 1
    jb	LBB8_9
    mov	ebx, dword [edx + 12]
    mov	ebx, dword [ebx + 4*edi - 4]
    mov	ebp, dword [eax + 4*edi - 4]
    cmp	ebx, ebp
    mov	edi, esi
    je	LBB8_8
    xor	esi, esi
    cmp	ebp, ebx
    jmp	LBB8_12
LBB8_5:
    setg	cl
    movzx	ecx, cl
    lea	esi, [ecx + ecx - 1]
    jmp	LBB8_14
LBB8_16:
    xor	esi, esi
    cmp	ebx, edi
LBB8_12:
    adc	esi, -1
    or	esi, 1
    jmp	LBB8_13
LBB8_9:
    xor	esi, esi
LBB8_13:
    imul	esi, ecx
LBB8_14:
    push	8
    push	eax
    call	dword [_freefn]
    add	esp, 8
    mov	eax, esi
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB8_15:
    ud2
; -- End function

global _mpz_neg
align 16, db 0x90
_mpz_neg:
    push	esi
    mov	esi, dword [esp + 8]
    push	dword [esp + 12]
    push	esi
    call	_mpz_set
    add	esp, 8
    neg	dword [esi + 8]
    pop	esi
    ret
; -- End function

global _mpz_add
align 16, db 0x90
_mpz_add:
    mov	ecx, dword [esp + 4]
    mov	edx, dword [esp + 8]
    mov	eax, dword [esp + 12]
    push	dword [eax + 8]
    push	eax
    call	_signedadd
    add	esp, 8
    ret
; -- End function
align 16, db 0x90
_signedadd:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 12
    mov	ebx, ecx
    mov	ecx, dword [esp + 36]
    mov	ebp, dword [esp + 32]
    mov	eax, dword [edx + 8]
    test	eax, eax
    je	LBB11_1
    test	ecx, ecx
    je	LBB11_3
    mov	dword [esp], eax
    cmp	eax, ecx
    jne	LBB11_28
    mov	eax, dword [ebp + 4]
    mov	ebp, dword [edx + 4]
    cmp	ebp, eax
    ja	LBB11_7
    mov	ebp, eax
LBB11_7:
    lea	edi, [ebp + 1]
    mov	eax, dword [ebx]
    cmp	eax, edi
    jae	LBB11_19
    cmp	edi, 67108864
    jae	LBB11_40
    cmp	eax, 33554432
    setb	cl
    mov	esi, eax
    shl	esi, cl
    cmp	edi, esi
    ja	LBB11_11
    mov	edi, esi
LBB11_11:
    cmp	edi, 3
    jae	LBB11_13
    mov	edi, 2
LBB11_13:
    mov	esi, ebx
    mov	ecx, dword [ebx + 12]
    test	ecx, ecx
    je	LBB11_15
    mov	ebx, edx
    lea	edx, [4*edi]
    shl	eax, 2
    push	edx
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB11_17
LBB11_1:
    push	ebp
    push	ebx
    mov	esi, ecx
    call	_mpz_set
    add	esp, 8
    mov	dword [ebx + 8], esi
    jmp	LBB11_38
LBB11_3:
    push	edx
    push	ebx
    call	_mpz_set
    add	esp, 20
    jmp	LBB11_39
LBB11_28:
    mov	eax, dword [edx + 4]
    cmp	eax, dword [ebp + 4]
    jne	LBB11_32
    mov	ecx, eax
align 16, db 0x90
LBB11_30:
    sub	ecx, 1
    jb	LBB11_33
    mov	esi, dword [edx + 12]
    mov	edi, dword [ebp + 12]
    mov	edi, dword [edi + 4*eax - 4]
    cmp	dword [esi + 4*eax - 4], edi
    mov	eax, ecx
    je	LBB11_30
LBB11_32:
    seta	al
    test	al, al
    je	LBB11_35
LBB11_33:
    mov	ecx, ebx
    push	ebp
    call	_subabs
    add	esp, 4
    cmp	dword [ebx + 4], 0
    je	LBB11_38
    mov	eax, dword [esp]
    jmp	LBB11_37
LBB11_35:
    mov	ecx, ebx
    mov	eax, edx
    mov	edx, ebp
    push	eax
    call	_subabs
    add	esp, 4
    cmp	dword [ebx + 4], 0
    je	LBB11_38
    mov	eax, dword [esp + 36]
LBB11_37:
    mov	dword [ebx + 8], eax
    jmp	LBB11_38
LBB11_15:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB11_40
    mov	ebx, edx
    lea	ecx, [4*edi]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB11_40
LBB11_17:
    test	eax, eax
    je	LBB11_40
    mov	edx, ebx
    mov	ebx, esi
    mov	dword [esi + 12], eax
    mov	dword [esi], edi
LBB11_19:
    mov	dword [esp + 4], ebx
    test	ebp, ebp
    je	LBB11_20
    mov	dword [esp + 8], edx
    xor	eax, eax
    xor	ecx, ecx
    xor	esi, esi
    jmp	LBB11_22
align 16, db 0x90
LBB11_26:
    add	ecx, edi
    adc	esi, 0
    add	ecx, ebp
    mov	edi, esi
    adc	edi, 0
    mov	esi, dword [esp + 4]
    mov	esi, dword [esi + 12]
    mov	dword [esi + 4*eax], ecx
    inc	eax
    mov	ebp, ebx
    cmp	ebx, eax
    mov	ecx, edi
    mov	esi, 0
    je	LBB11_27
LBB11_22:
    mov	ebx, ebp
    mov	edx, dword [esp + 8]
    cmp	eax, dword [edx + 4]
    mov	edi, 0
    jae	LBB11_24
    mov	edi, dword [edx + 12]
    mov	edi, dword [edi + 4*eax]
LBB11_24:
    xor	edx, edx
    mov	ebp, dword [esp + 32]
    cmp	eax, dword [ebp + 4]
    mov	ebp, 0
    jae	LBB11_26
    mov	ebp, dword [esp + 32]
    mov	ebp, dword [ebp + 12]
    mov	ebp, dword [ebp + 4*eax]
    jmp	LBB11_26
LBB11_20:
    xor	edi, edi
    xor	edx, edx
LBB11_27:
    mov	ecx, dword [esp + 4]
    mov	eax, dword [ecx + 12]
    mov	dword [eax + 4*ebp], edi
    xor	eax, eax
    or	edx, edi
    setne	al
    add	eax, ebp
    mov	dword [ecx + 4], eax
    mov	eax, dword [esp]
    mov	dword [ecx + 8], eax
LBB11_38:
    add	esp, 12
LBB11_39:
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB11_40:
    ud2
; -- End function

global _mpz_sub
align 16, db 0x90
_mpz_sub:
    push	esi
    mov	ecx, dword [esp + 8]
    mov	edx, dword [esp + 12]
    mov	eax, dword [esp + 16]
    xor	esi, esi
    sub	esi, dword [eax + 8]
    push	esi
    push	eax
    call	_signedadd
    add	esp, 8
    pop	esi
    ret
; -- End function

global _mpz_mul
align 16, db 0x90
_mpz_mul:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 20
    mov	ebx, dword [esp + 44]
    mov	ecx, dword [esp + 40]
    mov	eax, dword [ebx + 4]
    test	eax, eax
    je	LBB13_2
    mov	ebp, dword [esp + 48]
    mov	edx, dword [ebp + 4]
    test	edx, edx
    je	LBB13_2
    add	edx, eax
    je	LBB13_6
    cmp	edx, 67108864
    jae	LBB13_36
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB13_36
    cmp	edx, 3
    mov	esi, edx
    mov	edi, edx
    jae	LBB13_11
    mov	edi, 2
LBB13_11:
    lea	ecx, [4*edi]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    mov	dword [esp], eax
    test	eax, eax
    mov	edx, esi
    jne	LBB13_12
LBB13_36:
    ud2
LBB13_2:
    mov	dword [ecx + 4], 0
    mov	dword [ecx + 8], 0
LBB13_3:
    add	esp, 20
    jmp	LBB13_4
LBB13_6:
    mov	dword [esp], 0
    xor	edi, edi
LBB13_12:
    mov	dword [esp + 4], edi
    test	edx, edx
    je	LBB13_15
    mov	esi, dword [esp]
    mov	ecx, edx
align 16, db 0x90
LBB13_14:
    mov	dword [esi], 0
    add	esi, 4
    dec	ecx
    jne	LBB13_14
LBB13_15:
    mov	dword [esp + 12], edx
    mov	eax, ebx
    cmp	dword [ebx + 4], 0
    mov	esi, ebp
    je	LBB13_22
    xor	edi, edi
    mov	ecx, dword [esp]
    jmp	LBB13_17
align 16, db 0x90
LBB13_21:
    mov	edi, dword [esp + 8]
    mov	dword [esp], edx
    lea	edx, [edx + 4*edi]
    mov	dword [edx + 4*ebp], ebx
    inc	edi
    add	ecx, 4
    cmp	edi, dword [eax + 4]
    jae	LBB13_22
LBB13_17:
    mov	dword [esp + 8], edi
    mov	ebp, dword [esi + 4]
    test	ebp, ebp
    mov	ebx, 0
    mov	edx, dword [esp]
    je	LBB13_21
    mov	dword [esp + 16], 0
    xor	edi, edi
    xor	ebx, ebx
align 16, db 0x90
LBB13_19:
    mov	eax, dword [esp + 44]
    mov	edx, dword [eax + 12]
    mov	eax, dword [esi + 12]
    mov	eax, dword [eax + 4*edi]
    mov	ebp, dword [esp + 8]
    mul	dword [edx + 4*ebp]
    add	ebx, dword [ecx + 4*edi]
    mov	ebp, dword [esp + 16]
    adc	ebp, 0
    add	ebx, eax
    mov	dword [ecx + 4*edi], ebx
    mov	ebx, ebp
    adc	ebx, edx
    inc	edi
    mov	ebp, dword [esi + 4]
    cmp	edi, ebp
    jb	LBB13_19
    mov	edx, dword [esp]
    mov	eax, dword [esp + 44]
    jmp	LBB13_21
LBB13_22:
    mov	edx, dword [esp + 12]
    test	edx, edx
    je	LBB13_23
    mov	ecx, dword [esi + 8]
    imul	ecx, dword [eax + 8]
    xor	ebp, ebp
    mov	eax, dword [esp]
    cmp	dword [eax + 4*edx - 4], 0
    je	LBB13_29
    xor	ebx, ebx
    jmp	LBB13_26
LBB13_23:
    xor	ebp, ebp
    mov	esi, dword [esp + 40]
    mov	edi, edx
    jmp	LBB13_34
LBB13_29:
    mov	esi, edx
    mov	eax, dword [esp]
align 16, db 0x90
LBB13_31:
    cmp	esi, 1
    sete	bl
    je	LBB13_32
    lea	edx, [esi - 1]
    cmp	dword [eax + 4*esi - 8], 0
    mov	esi, edx
    je	LBB13_31
LBB13_26:
    test	bl, bl
    jne	LBB13_28
    cmp	ecx, 1
    adc	ecx, 0
    mov	ebp, ecx
LBB13_28:
    mov	edi, edx
LBB13_33:
    mov	esi, dword [esp + 40]
LBB13_34:
    mov	ebx, dword [esp + 4]
    mov	edx, dword [esi]
    mov	ecx, dword [esi + 12]
    mov	dword [esi], ebx
    mov	dword [esi + 4], edi
    mov	dword [esi + 8], ebp
    mov	eax, dword [esp]
    mov	dword [esi + 12], eax
    test	ecx, ecx
    je	LBB13_3
    shl	edx, 2
    push	edx
    push	ecx
    call	dword [_freefn]
    add	esp, 28
LBB13_4:
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB13_32:
    xor	ebp, ebp
    xor	edi, edi
    jmp	LBB13_33
; -- End function

global _mpz_mul_ui
align 16, db 0x90
_mpz_mul_ui:
    push	ebx
    push	esi
    sub	esp, 16
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB14_3
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB14_3
    mov	esi, eax
    mov	edx, dword [esp + 36]
    mov	ecx, dword [esp + 32]
    mov	eax, dword [esp + 28]
    mov	dword [esp + 12], esi
    mov	dword [esp], 2
    mov	dword [esi], edx
    mov	dword [esi + 4], 0
    xor	ebx, ebx
    test	edx, edx
    setne	bl
    mov	dword [esp + 4], ebx
    mov	dword [esp + 8], ebx
    mov	edx, esp
    push	edx
    push	ecx
    push	eax
    call	_mpz_mul
    add	esp, 12
    mov	eax, dword [esp]
    shl	eax, 2
    push	eax
    push	esi
    call	dword [_freefn]
    add	esp, 24
    pop	esi
    pop	ebx
    ret
LBB14_3:
    ud2
; -- End function

global _mpz_add_ui
align 16, db 0x90
_mpz_add_ui:
    push	edi
    push	esi
    sub	esp, 16
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB15_7
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB15_7
    mov	esi, dword [esp + 36]
    mov	edx, dword [esp + 32]
    mov	ecx, dword [esp + 28]
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], esi
    mov	eax, dword [esp + 12]
    mov	dword [eax + 4], 0
    mov	edi, dword [esp + 12]
    xor	eax, eax
    test	esi, esi
    setne	al
    cmp	dword [edi + 4], 0
    mov	esi, eax
    je	LBB15_4
    mov	esi, 2
LBB15_4:
    mov	dword [esp + 4], esi
    mov	dword [esp + 8], eax
    mov	esi, esp
    push	eax
    push	esi
    call	_signedadd
    add	esp, 8
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB15_6
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB15_6:
    add	esp, 16
    pop	esi
    pop	edi
    ret
LBB15_7:
    ud2
; -- End function

global _mpz_tdiv_q
align 16, db 0x90
_mpz_tdiv_q:
    mov	ecx, dword [esp + 4]
    xor	edx, edx
    push	dword [esp + 12]
    push	dword [esp + 12]
    call	_divrem
    add	esp, 8
    ret
; -- End function
align 16, db 0x90
_divrem:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 84
    mov	esi, dword [esp + 108]
    cmp	dword [esi + 4], 0
    je	LBB17_61
    mov	ebx, edx
    mov	ebp, ecx
    mov	edi, dword [esp + 104]
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 20], 0
    mov	dword [esp + 28], 0
    mov	dword [esp + 32], 0
    mov	eax, esp
    push	edi
    push	eax
    call	_mpz_set
    add	esp, 8
    mov	ecx, dword [esp + 4]
    test	ecx, ecx
    je	LBB17_3
    mov	dword [esp + 8], 1
LBB17_3:
    mov	dword [esp + 60], ebp
    mov	dword [esp + 64], ebx
    mov	eax, dword [edi + 8]
    mov	edx, dword [esi + 8]
    mov	dword [esp + 56], eax
    imul	edx, eax
    mov	dword [esp + 52], edx
    mov	eax, dword [esi + 4]
    cmp	ecx, eax
    jne	LBB17_7
    mov	edx, dword [esp + 12]
    mov	ebx, ecx
    mov	edi, ecx
align 16, db 0x90
LBB17_5:
    sub	edi, 1
    jb	LBB17_8
    mov	ebp, dword [esi + 12]
    mov	ebp, dword [ebp + 4*ebx - 4]
    cmp	dword [edx + 4*ebx - 4], ebp
    mov	ebx, edi
    je	LBB17_5
LBB17_7:
    seta	dl
    xor	ebp, ebp
    test	dl, dl
    mov	edx, 0
    mov	edi, 0
    mov	ebx, 0
    je	LBB17_46
LBB17_8:
    xor	ebx, ebx
    test	ecx, ecx
    mov	edx, 0
    je	LBB17_10
    mov	edi, dword [esp + 12]
    lea	edx, [ecx - 1]
    shl	edx, 5
    bsr	ecx, dword [edi + 4*ecx - 4]
    xor	ecx, 31
    sub	edx, ecx
    add	edx, 32
LBB17_10:
    test	eax, eax
    je	LBB17_12
    mov	ecx, dword [esi + 12]
    bsr	ebx, dword [ecx + 4*eax - 4]
    dec	eax
    xor	ebx, 31
    shl	eax, 5
    sub	ebx, eax
    add	ebx, -32
LBB17_12:
    add	ebx, edx
    lea	ecx, [esp + 20]
    mov	edx, esi
    push	ebx
    call	_lshift
    add	esp, 4
    mov	dword [esp + 28], 1
    cmp	ebx, 2147483616
    jae	LBB17_61
    mov	edi, ebx
    shr	edi, 5
    lea	esi, [edi + 1]
    cmp	esi, 3
    mov	dword [esp + 16], esi
    jae	LBB17_15
    mov	esi, 2
LBB17_15:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB17_61
    lea	ecx, [4*esi]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB17_61
    mov	dword [esp + 48], edi
    mov	dword [esp + 36], esi
    xor	ecx, ecx
    mov	edx, dword [esp + 16]
align 16, db 0x90
LBB17_18:
    mov	dword [eax + 4*ecx], 0
    inc	ecx
    cmp	edx, ecx
    jne	LBB17_18
    mov	dword [esp + 40], eax
    mov	ebp, dword [esp + 24]
    mov	eax, dword [esp + 28]
    mov	dword [esp + 44], eax
    mov	esi, dword [esp + 32]
    jmp	LBB17_20
LBB17_34:
    mov	dword [esp + 24], 0
    xor	ebp, ebp
align 16, db 0x90
LBB17_35:
    xor	eax, eax
LBB17_38:
    mov	dword [esp + 44], eax
    mov	dword [esp + 28], eax
LBB17_20:
    mov	eax, dword [esp + 4]
    cmp	eax, ebp
    jne	LBB17_24
    mov	ecx, dword [esp + 12]
    mov	edx, eax
align 16, db 0x90
LBB17_22:
    sub	edx, 1
    jb	LBB17_25
    mov	edi, dword [esi + 4*eax - 4]
    cmp	dword [ecx + 4*eax - 4], edi
    mov	eax, edx
    je	LBB17_22
LBB17_24:
    seta	al
    test	al, al
    je	LBB17_26
LBB17_25:
    mov	ecx, esp
    mov	edx, ecx
    lea	eax, [esp + 20]
    push	eax
    call	_subabs
    add	esp, 4
    mov	eax, 1
    mov	ecx, ebx
    shl	eax, cl
    mov	ecx, ebx
    shr	ecx, 5
    mov	edx, dword [esp + 40]
    or	dword [edx + 4*ecx], eax
LBB17_26:
    sub	ebx, 1
    jb	LBB17_39
    test	ebp, ebp
    je	LBB17_35
    xor	ecx, ecx
    mov	eax, ebp
align 16, db 0x90
LBB17_29:
    mov	edx, dword [esi + 4*eax - 4]
    mov	edi, edx
    shr	edi, 1
    or	edi, ecx
    shl	edx, 31
    mov	dword [esi + 4*eax - 4], edi
    dec	eax
    mov	ecx, edx
    jne	LBB17_29
    test	ebp, ebp
    je	LBB17_35
    cmp	dword [esi + 4*ebp - 4], 0
    jne	LBB17_37
align 16, db 0x90
LBB17_33:
    cmp	ebp, 1
    je	LBB17_34
    lea	eax, [ebp - 1]
    cmp	dword [esi + 4*ebp - 8], 0
    mov	ebp, eax
    je	LBB17_33
    mov	dword [esp + 24], eax
    mov	ebp, eax
LBB17_37:
    mov	eax, dword [esp + 44]
    cmp	eax, 1
    adc	eax, 0
    jmp	LBB17_38
LBB17_39:
    mov	edx, 1
    mov	ebp, dword [esp + 40]
    mov	eax, dword [esp + 48]
    cmp	dword [ebp + 4*eax], 0
    je	LBB17_41
    mov	ebx, dword [esp + 36]
    mov	edi, dword [esp + 16]
    jmp	LBB17_46
LBB17_41:
    mov	ebx, dword [esp + 36]
    mov	ecx, dword [esp + 16]
align 16, db 0x90
LBB17_43:
    cmp	ecx, 1
    je	LBB17_44
    mov	eax, ecx
    dec	ecx
    cmp	dword [ebp + 4*eax - 8], 0
    je	LBB17_43
    xor	edx, edx
    cmp	eax, 1
    setne	dl
    mov	edi, ecx
    jmp	LBB17_46
LBB17_44:
    xor	edx, edx
    xor	edi, edi
LBB17_46:
    mov	dword [esp + 16], edi
    test	edi, edi
    je	LBB17_48
    mov	edx, dword [esp + 52]
LBB17_48:
    cmp	dword [esp + 4], 0
    mov	esi, dword [esp + 64]
    mov	edi, dword [esp + 60]
    je	LBB17_50
    mov	eax, dword [esp + 56]
    mov	dword [esp + 8], eax
LBB17_50:
    test	edi, edi
    je	LBB17_52
    mov	eax, dword [edi]
    mov	ecx, dword [edi + 12]
    mov	dword [edi], ebx
    mov	ebx, dword [esp + 16]
    mov	dword [edi + 4], ebx
    mov	dword [edi + 8], edx
    mov	dword [edi + 12], ebp
    mov	ebp, ecx
    mov	ebx, eax
LBB17_52:
    test	esi, esi
    je	LBB17_54
    mov	eax, dword [esi + 12]
    mov	dword [esp + 80], eax
    mov	eax, dword [esi + 8]
    mov	dword [esp + 76], eax
    mov	eax, dword [esi]
    mov	ecx, dword [esi + 4]
    mov	dword [esp + 72], ecx
    mov	dword [esp + 68], eax
    mov	eax, dword [esp + 12]
    mov	dword [esi + 12], eax
    mov	eax, dword [esp + 8]
    mov	dword [esi + 8], eax
    mov	eax, dword [esp]
    mov	ecx, dword [esp + 4]
    mov	dword [esi + 4], ecx
    mov	dword [esi], eax
    mov	eax, dword [esp + 80]
    mov	dword [esp + 12], eax
    mov	eax, dword [esp + 76]
    mov	dword [esp + 8], eax
    mov	eax, dword [esp + 68]
    mov	ecx, dword [esp + 72]
    mov	dword [esp + 4], ecx
    mov	dword [esp], eax
LBB17_54:
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB17_56
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB17_56:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [esp + 32]
    test	eax, eax
    je	LBB17_58
    mov	ecx, dword [esp + 20]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB17_58:
    mov	dword [esp + 24], 0
    mov	dword [esp + 20], 0
    mov	dword [esp + 28], 0
    mov	dword [esp + 32], 0
    test	ebp, ebp
    je	LBB17_60
    shl	ebx, 2
    push	ebx
    push	ebp
    call	dword [_freefn]
    add	esp, 8
LBB17_60:
    add	esp, 84
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB17_61:
    ud2
; -- End function

global _mpz_tdiv_q_ui
align 16, db 0x90
_mpz_tdiv_q_ui:
    mov	ecx, dword [esp + 4]
    mov	edx, dword [esp + 8]
    push	dword [esp + 12]
    call	_small_div
    add	esp, 4
    ret
; -- End function
align 16, db 0x90
_small_div:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 12
    mov	esi, ecx
    mov	ecx, dword [esp + 32]
    test	ecx, ecx
    je	LBB19_26
    mov	edi, edx
    mov	ebx, dword [edx + 4]
    mov	ebp, dword [edx + 8]
    mov	eax, dword [esi]
    cmp	eax, ebx
    mov	dword [esp + 8], ebp
    jae	LBB19_13
    cmp	ebx, 67108864
    jae	LBB19_26
    cmp	eax, 33554432
    setb	cl
    mov	edx, eax
    shl	edx, cl
    cmp	ebx, edx
    mov	ecx, ebx
    ja	LBB19_5
    mov	ecx, edx
LBB19_5:
    cmp	ecx, 3
    jae	LBB19_7
    mov	ecx, 2
LBB19_7:
    mov	ebp, ecx
    mov	ecx, dword [esi + 12]
    test	ecx, ecx
    je	LBB19_9
    lea	edx, [4*ebp]
    shl	eax, 2
    push	edx
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB19_11
LBB19_9:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB19_26
    lea	ecx, [4*ebp]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB19_26
LBB19_11:
    test	eax, eax
    mov	ecx, dword [esp + 32]
    je	LBB19_26
    mov	dword [esi + 12], eax
    mov	dword [esi], ebp
LBB19_13:
    mov	dword [esp], 0
    mov	dword [esp + 4], ebx
    test	ebx, ebx
    mov	edx, 0
    mov	ebx, esi
    je	LBB19_16
    xor	edx, edx
    mov	ebp, dword [esp + 4]
align 16, db 0x90
LBB19_15:
    mov	eax, dword [edi + 12]
    mov	eax, dword [eax + 4*ebp - 4]
    div	ecx
    mov	esi, edi
    mov	edi, ecx
    mov	ecx, dword [ebx + 12]
    mov	dword [ecx + 4*ebp - 4], eax
    mov	ecx, edi
    mov	edi, esi
    dec	ebp
    jne	LBB19_15
LBB19_16:
    mov	edi, dword [esp + 4]
    mov	dword [ebx + 4], edi
    mov	ecx, dword [esp + 8]
    mov	dword [ebx + 8], ecx
    test	edi, edi
    mov	esi, ebx
    je	LBB19_24
    mov	eax, dword [esi + 12]
    cmp	dword [eax + 4*edi - 4], 0
    je	LBB19_18
LBB19_22:
    test	ecx, ecx
    jne	LBB19_25
    mov	dword [esp], 1
LBB19_24:
    mov	eax, dword [esp]
    mov	dword [esi + 8], eax
LBB19_25:
    mov	eax, edx
    add	esp, 12
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB19_18:
    mov	ebx, edi
    dec	ebx
align 16, db 0x90
LBB19_20:
    mov	edi, ebx
    mov	dword [esi + 4], ebx
    sub	ebx, 1
    jb	LBB19_24
    cmp	dword [eax + 4*edi - 4], 0
    je	LBB19_20
    test	edi, edi
    jne	LBB19_22
    jmp	LBB19_24
LBB19_26:
    ud2
; -- End function

global _mpz_pow_ui
align 16, db 0x90
_mpz_pow_ui:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 48
    mov	eax, dword [esp + 72]
    mov	dword [esp + 20], 0
    mov	dword [esp + 16], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 28], 0
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    lea	esi, [esp + 16]
    push	eax
    push	esi
    call	_mpz_set
    add	esp, 8
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB20_14
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB20_14
    mov	ebx, dword [esp + 76]
    mov	edi, dword [esp + 68]
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], 1
    mov	dword [eax + 4], 0
    mov	dword [esp + 4], 1
    mov	dword [esp + 8], 1
    test	ebx, ebx
    je	LBB20_9
    mov	ebp, esp
    jmp	LBB20_4
align 16, db 0x90
LBB20_8:
    mov	eax, ebx
    shr	eax, 1
    cmp	ebx, 1
    mov	ebx, eax
    jbe	LBB20_9
LBB20_4:
    test	bl, 1
    je	LBB20_6
    push	esi
    push	ebp
    push	ebp
    call	_mpz_mul
    add	esp, 12
LBB20_6:
    cmp	ebx, 1
    je	LBB20_8
    push	esi
    push	esi
    push	esi
    call	_mpz_mul
    add	esp, 12
    jmp	LBB20_8
LBB20_9:
    mov	eax, dword [edi + 12]
    mov	dword [esp + 44], eax
    mov	eax, dword [edi + 8]
    mov	dword [esp + 40], eax
    mov	eax, dword [edi]
    mov	ecx, dword [edi + 4]
    mov	dword [esp + 36], ecx
    mov	dword [esp + 32], eax
    mov	eax, dword [esp + 12]
    mov	dword [edi + 12], eax
    mov	eax, dword [esp + 8]
    mov	dword [edi + 8], eax
    mov	eax, dword [esp]
    mov	ecx, dword [esp + 4]
    mov	dword [edi + 4], ecx
    mov	dword [edi], eax
    mov	eax, dword [esp + 44]
    mov	dword [esp + 12], eax
    mov	eax, dword [esp + 40]
    mov	dword [esp + 8], eax
    mov	eax, dword [esp + 32]
    mov	ecx, dword [esp + 36]
    mov	dword [esp + 4], ecx
    mov	dword [esp], eax
    mov	eax, dword [esp + 28]
    test	eax, eax
    je	LBB20_11
    mov	ecx, dword [esp + 16]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB20_11:
    mov	dword [esp + 20], 0
    mov	dword [esp + 16], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 28], 0
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB20_13
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB20_13:
    add	esp, 48
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB20_14:
    ud2
; -- End function

global _mpz_ui_pow_ui
align 16, db 0x90
_mpz_ui_pow_ui:
    push	edi
    push	esi
    sub	esp, 16
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB21_7
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB21_7
    mov	edx, dword [esp + 36]
    mov	esi, dword [esp + 32]
    mov	ecx, dword [esp + 28]
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], esi
    mov	eax, dword [esp + 12]
    mov	dword [eax + 4], 0
    mov	edi, dword [esp + 12]
    xor	eax, eax
    test	esi, esi
    setne	al
    cmp	dword [edi + 4], 0
    mov	esi, eax
    je	LBB21_4
    mov	esi, 2
LBB21_4:
    mov	dword [esp + 4], esi
    mov	dword [esp + 8], eax
    mov	eax, esp
    push	edx
    push	eax
    push	ecx
    call	_mpz_pow_ui
    add	esp, 12
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB21_6
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB21_6:
    add	esp, 16
    pop	esi
    pop	edi
    ret
LBB21_7:
    ud2
; -- End function

global _mpz_set_str
align 16, db 0x90
_mpz_set_str:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 36
    mov	eax, -1
    cmp	dword [esp + 64], 10
    jne	LBB22_26
    mov	ebp, dword [esp + 60]
    mov	dword [esp + 24], 0
    mov	dword [esp + 20], 0
    mov	dword [esp + 28], 0
    mov	dword [esp + 32], 0
    movzx	eax, byte [ebp]
    cmp	eax, 45
    je	LBB22_3
    mov	byte [esp + 3], 1
    cmp	eax, 43
    jne	LBB22_4
LBB22_3:
    inc	ebp
    cmp	al, 45
    setne	byte [esp + 3]
LBB22_4:
    cmp	byte [ebp], 0
    je	LBB22_5
    movzx	eax, byte [ebp]
    test	al, al
    je	LBB22_20
    inc	ebp
    lea	esi, [esp + 4]
    jmp	LBB22_8
align 16, db 0x90
LBB22_19:
    movzx	eax, byte [ebp]
    inc	ebp
    test	al, al
    je	LBB22_20
LBB22_8:
    add	al, -58
    cmp	al, -11
    jbe	LBB22_9
    mov	dword [esp + 8], 0
    mov	dword [esp + 4], 0
    mov	dword [esp + 12], 0
    mov	dword [esp + 16], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB22_27
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB22_27
    mov	edi, eax
    mov	dword [esp + 16], eax
    mov	dword [esp + 4], 2
    mov	dword [eax], 10
    mov	dword [eax + 4], 0
    mov	dword [esp + 8], 1
    mov	dword [esp + 12], 1
    push	esi
    lea	eax, [esp + 24]
    push	eax
    push	eax
    call	_mpz_mul
    add	esp, 12
    push	8
    push	edi
    call	dword [_freefn]
    add	esp, 8
    movsx	edi, byte [ebp - 1]
    mov	dword [esp + 8], 0
    mov	dword [esp + 4], 0
    mov	dword [esp + 12], 0
    mov	dword [esp + 16], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB22_27
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB22_27
    xor	ebx, ebx
    add	edi, -48
    mov	dword [esp + 16], eax
    mov	dword [esp + 4], 2
    mov	dword [eax], edi
    mov	eax, dword [esp + 16]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 16]
    setne	bl
    cmp	dword [eax + 4], 0
    mov	eax, ebx
    je	LBB22_17
    mov	eax, 2
LBB22_17:
    mov	dword [esp + 8], eax
    mov	dword [esp + 12], ebx
    lea	ecx, [esp + 20]
    mov	edx, ecx
    push	ebx
    push	esi
    call	_signedadd
    add	esp, 8
    mov	eax, dword [esp + 16]
    test	eax, eax
    je	LBB22_19
    mov	ecx, dword [esp + 4]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
    jmp	LBB22_19
LBB22_20:
    mov	eax, dword [esp + 56]
    cmp	byte [esp + 3], 0
    jne	LBB22_22
    neg	dword [esp + 28]
LBB22_22:
    mov	ecx, dword [esp + 32]
    mov	dword [esp + 16], ecx
    mov	edx, dword [esp + 28]
    mov	dword [esp + 12], edx
    mov	esi, dword [esp + 20]
    mov	edi, dword [esp + 24]
    mov	dword [esp + 8], edi
    mov	dword [esp + 4], esi
    mov	ebx, dword [eax + 12]
    mov	dword [esp + 32], ebx
    mov	ebx, dword [eax + 8]
    mov	dword [esp + 28], ebx
    mov	ebx, dword [eax]
    mov	ebp, dword [eax + 4]
    mov	dword [esp + 24], ebp
    mov	dword [esp + 20], ebx
    mov	dword [eax + 12], ecx
    mov	dword [eax + 8], edx
    mov	dword [eax + 4], edi
    mov	dword [eax], esi
    mov	ecx, dword [esp + 32]
    xor	eax, eax
    test	ecx, ecx
    je	LBB22_25
    mov	eax, dword [esp + 20]
    shl	eax, 2
    push	eax
    push	ecx
    call	dword [_freefn]
    xor	eax, eax
    jmp	LBB22_24
LBB22_5:
    mov	eax, -1
    jmp	LBB22_26
LBB22_9:
    mov	ecx, dword [esp + 32]
    mov	eax, -1
    test	ecx, ecx
    je	LBB22_25
    mov	eax, dword [esp + 20]
    shl	eax, 2
    push	eax
    push	ecx
    call	dword [_freefn]
    mov	eax, -1
LBB22_24:
    add	esp, 8
LBB22_25:
    mov	dword [esp + 24], 0
    mov	dword [esp + 20], 0
    mov	dword [esp + 28], 0
    mov	dword [esp + 32], 0
LBB22_26:
    add	esp, 36
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB22_27:
    ud2
; -- End function

global _mpz_get_str
align 16, db 0x90
_mpz_get_str:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 16
    xor	esi, esi
    cmp	dword [esp + 40], 10
    jne	LBB23_16
    mov	ebx, dword [esp + 44]
    mov	esi, dword [esp + 36]
    mov	ecx, dword [ebx + 4]
    test	ecx, ecx
    je	LBB23_2
    mov	edx, dword [ebx + 12]
    lea	eax, [ecx - 1]
    shl	eax, 5
    bsr	ecx, dword [edx + 4*ecx - 4]
    xor	ecx, 31
    sub	eax, ecx
    add	eax, 32
    mov	ecx, -1431655765
    mul	ecx
    shr	edx, 1
    add	edx, 4
    test	esi, esi
    jne	LBB23_7
    jmp	LBB23_5
LBB23_2:
    mov	edx, 4
    test	esi, esi
    jne	LBB23_7
LBB23_5:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB23_17
    push	edx
    call	eax
    add	esp, 4
    mov	esi, eax
    test	eax, eax
    je	LBB23_17
LBB23_7:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	edi, esp
    push	ebx
    push	edi
    call	_mpz_set
    add	esp, 8
    xor	ebp, ebp
align 16, db 0x90
LBB23_8:
    mov	ecx, edi
    mov	edx, edi
    push	10
    call	_small_div
    add	esp, 4
    add	al, 48
    mov	byte [esi + ebp], al
    inc	ebp
    cmp	dword [esp + 4], 0
    jne	LBB23_8
    cmp	dword [ebx + 8], 0
    js	LBB23_10
    cmp	ebp, 2
    jae	LBB23_12
    jmp	LBB23_14
LBB23_10:
    mov	byte [esi + ebp], 45
    inc	ebp
    cmp	ebp, 2
    jb	LBB23_14
LBB23_12:
    mov	eax, ebp
    shr	eax, 1
    lea	ecx, [ebp + esi - 1]
    mov	edx, esi
align 16, db 0x90
LBB23_13:
    movzx	ebx, byte [edx]
    mov	bh, byte [ecx]
    mov	byte [edx], bh
    mov	byte [ecx], bl
    inc	edx
    dec	ecx
    dec	eax
    jne	LBB23_13
LBB23_14:
    mov	byte [esi + ebp], 0
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB23_16
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB23_16:
    mov	eax, esi
    add	esp, 16
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB23_17:
    ud2
; -- End function

global _mpz_sizeinbase
align 16, db 0x90
_mpz_sizeinbase:
    push	edi
    push	esi
    sub	esp, 16
    mov	ecx, dword [esp + 32]
    mov	eax, dword [esp + 28]
    cmp	ecx, 10
    je	LBB24_8
    xor	esi, esi
    cmp	ecx, 2
    jne	LBB24_12
    mov	ecx, dword [eax + 4]
    test	ecx, ecx
    je	LBB24_3
    mov	edx, dword [eax + 12]
    lea	esi, [ecx - 1]
    shl	esi, 5
    add	esi, 32
    bsr	edx, dword [edx + 4*ecx - 4]
    xor	edx, 31
    cmp	esi, edx
    sete	dl
    jmp	LBB24_5
LBB24_8:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	edi, esp
    push	eax
    push	edi
    call	_mpz_set
    add	esp, 8
    xor	esi, esi
align 16, db 0x90
LBB24_9:
    mov	ecx, edi
    mov	edx, edi
    push	10
    call	_small_div
    add	esp, 4
    inc	esi
    cmp	dword [esp + 4], 0
    jne	LBB24_9
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB24_12
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
    jmp	LBB24_12
LBB24_3:
    mov	dl, 1
LBB24_5:
    test	ecx, ecx
    movzx	esi, dl
    je	LBB24_12
    test	dl, dl
    jne	LBB24_12
    mov	eax, dword [eax + 12]
    lea	esi, [ecx - 1]
    shl	esi, 5
    bsr	eax, dword [eax + 4*ecx - 4]
    xor	eax, 31
    sub	esi, eax
    add	esi, 32
LBB24_12:
    mov	eax, esi
    add	esp, 16
    pop	esi
    pop	edi
    ret
; -- End function

global _mpz_sqrt
align 16, db 0x90
_mpz_sqrt:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 64
    mov	ebp, dword [esp + 88]
    cmp	dword [ebp + 8], 0
    js	LBB25_43
    mov	edx, dword [esp + 84]
    cmp	dword [ebp + 4], 0
    je	LBB25_2
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	dword [esp + 20], 0
    mov	dword [esp + 16], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 28], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB25_43
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB25_43
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], 1
    mov	eax, dword [esp + 12]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 12]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esp + 4], eax
    mov	dword [esp + 8], 1
    mov	ecx, dword [ebp + 4]
    xor	eax, eax
    test	ecx, ecx
    je	LBB25_14
    mov	edx, dword [ebp + 12]
    lea	eax, [ecx - 1]
    shl	eax, 5
    bsr	ecx, dword [edx + 4*ecx - 4]
    xor	ecx, 31
    sub	eax, ecx
    add	eax, 33
    shr	eax, 1
LBB25_14:
    mov	ecx, esp
    mov	edx, ecx
    push	eax
    call	_lshift
    add	esp, 4
align 16, db 0x90
LBB25_15:
    lea	edi, [esp + 16]
    mov	ecx, edi
    xor	edx, edx
    mov	esi, esp
    push	esi
    push	ebp
    call	_divrem
    add	esp, 8
    mov	ecx, edi
    mov	edx, edi
    push	dword [esp + 8]
    push	esi
    call	_signedadd
    add	esp, 8
    mov	eax, dword [esp + 20]
    test	eax, eax
    je	LBB25_18
    xor	ecx, ecx
align 16, db 0x90
LBB25_17:
    mov	edx, dword [esp + 28]
    mov	esi, dword [edx + 4*eax - 4]
    mov	edi, esi
    shr	edi, 1
    or	edi, ecx
    shl	esi, 31
    mov	dword [edx + 4*eax - 4], edi
    dec	eax
    mov	ecx, esi
    jne	LBB25_17
LBB25_18:
    mov	ecx, dword [esp + 20]
    xor	eax, eax
    test	ecx, ecx
    je	LBB25_25
    mov	edx, dword [esp + 28]
    cmp	dword [edx + 4*ecx - 4], 0
    jne	LBB25_23
    dec	ecx
    mov	ebx, ecx
align 16, db 0x90
LBB25_22:
    mov	dword [esp + 20], ecx
    sub	ebx, 1
    jb	LBB25_25
    cmp	dword [edx + 4*ecx - 4], 0
    mov	ecx, ebx
    je	LBB25_22
LBB25_23:
    cmp	dword [esp + 24], 0
    jne	LBB25_26
    mov	eax, 1
LBB25_25:
    mov	dword [esp + 24], eax
LBB25_26:
    mov	eax, dword [esp + 24]
    cmp	eax, dword [esp + 8]
    jne	LBB25_27
    mov	ebp, dword [esp + 20]
    mov	ecx, dword [esp + 4]
    cmp	ebp, ecx
    jne	LBB25_44
    mov	edx, dword [esp + 28]
    mov	ebx, dword [esp + 12]
    mov	ecx, ebp
align 16, db 0x90
LBB25_30:
    sub	ecx, 1
    jb	LBB25_31
    mov	esi, dword [edx + 4*ebp - 4]
    mov	edi, dword [ebx + 4*ebp - 4]
    cmp	esi, edi
    mov	ebp, ecx
    je	LBB25_30
    cmp	edi, esi
    jmp	LBB25_34
align 16, db 0x90
LBB25_27:
    setg	al
    test	al, al
    je	LBB25_37
    jmp	LBB25_38
align 16, db 0x90
LBB25_44:
    cmp	ecx, ebp
LBB25_34:
    mov	ecx, 0
    adc	ecx, -1
    or	ecx, 1
    jmp	LBB25_35
LBB25_31:
    xor	ecx, ecx
LBB25_35:
    imul	ecx, eax
    test	ecx, ecx
    setns	al
    mov	ebp, dword [esp + 88]
    test	al, al
    jne	LBB25_38
LBB25_37:
    mov	eax, dword [esp + 12]
    mov	ecx, dword [esp + 8]
    mov	edx, dword [esp]
    mov	esi, dword [esp + 4]
    mov	edi, dword [esp + 16]
    mov	ebx, dword [esp + 20]
    mov	dword [esp], edi
    mov	dword [esp + 4], ebx
    mov	edi, dword [esp + 24]
    mov	dword [esp + 8], edi
    mov	edi, dword [esp + 28]
    mov	dword [esp + 12], edi
    mov	dword [esp + 16], edx
    mov	dword [esp + 20], esi
    mov	dword [esp + 24], ecx
    mov	dword [esp + 28], eax
    jmp	LBB25_15
LBB25_38:
    mov	edx, dword [esp + 84]
    mov	eax, dword [edx + 12]
    mov	dword [esp + 44], eax
    mov	eax, dword [edx + 8]
    mov	dword [esp + 40], eax
    mov	eax, dword [edx]
    mov	ecx, dword [edx + 4]
    mov	dword [esp + 36], ecx
    mov	dword [esp + 32], eax
    mov	eax, dword [esp + 12]
    mov	dword [edx + 12], eax
    mov	eax, dword [esp + 8]
    mov	dword [edx + 8], eax
    mov	eax, dword [esp]
    mov	ecx, dword [esp + 4]
    mov	dword [edx + 4], ecx
    mov	dword [edx], eax
    mov	eax, dword [esp + 44]
    mov	dword [esp + 12], eax
    mov	ecx, dword [esp + 40]
    mov	dword [esp + 8], ecx
    mov	ecx, dword [esp + 32]
    mov	edx, dword [esp + 36]
    mov	dword [esp + 4], edx
    mov	dword [esp], ecx
    test	eax, eax
    je	LBB25_40
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB25_40:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [esp + 28]
    test	eax, eax
    je	LBB25_42
    mov	ecx, dword [esp + 16]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
    jmp	LBB25_42
LBB25_2:
    mov	eax, dword [edx]
    cmp	eax, 1
    ja	LBB25_9
    mov	esi, edx
    mov	ecx, dword [edx + 12]
    test	ecx, ecx
    je	LBB25_5
    shl	eax, 2
    push	8
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB25_7
LBB25_5:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB25_43
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB25_43
LBB25_7:
    test	eax, eax
    je	LBB25_43
    mov	edx, esi
    mov	dword [esi + 12], eax
    mov	dword [esi], 2
LBB25_9:
    mov	eax, dword [edx + 12]
    mov	dword [eax], 0
    mov	eax, dword [edx + 12]
    mov	dword [eax + 4], 0
    mov	eax, dword [edx + 12]
    xor	ecx, ecx
    cmp	dword [eax + 4], 0
    setne	cl
    add	ecx, ecx
    mov	dword [edx + 4], ecx
    mov	dword [edx + 8], 0
LBB25_42:
    add	esp, 64
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB25_43:
    ud2
; -- End function
align 16, db 0x90
_lshift:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 24
    mov	eax, dword [edx + 4]
    test	eax, eax
    je	LBB26_1
    mov	ebx, dword [esp + 44]
    mov	esi, ebx
    shr	esi, 5
    add	eax, esi
    mov	dword [esp], 0
    mov	dword [esp + 16], eax
    inc	eax
    mov	dword [esp + 4], eax
    mov	ebp, 0
    je	LBB26_9
    cmp	dword [esp + 4], 67108864
    jae	LBB26_28
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB26_28
    mov	ebx, ecx
    mov	edi, edx
    mov	ebp, dword [esp + 4]
    cmp	ebp, 3
    jae	LBB26_8
    mov	ebp, 2
LBB26_8:
    lea	ecx, [4*ebp]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    mov	dword [esp], eax
    test	eax, eax
    mov	edx, edi
    mov	ecx, ebx
    mov	ebx, dword [esp + 44]
    je	LBB26_28
LBB26_9:
    mov	dword [esp + 8], ebp
    mov	dword [esp + 12], ecx
    cmp	ebx, 32
    jb	LBB26_12
    mov	ecx, dword [esp]
    mov	edi, esi
align 16, db 0x90
LBB26_11:
    mov	dword [ecx], 0
    add	ecx, 4
    dec	edi
    jne	LBB26_11
LBB26_12:
    cmp	dword [edx + 4], 0
    mov	ebp, 0
    je	LBB26_15
    and	ebx, 31
    mov	eax, dword [esp]
    lea	eax, [eax + 4*esi]
    mov	dword [esp + 20], eax
    xor	edi, edi
    mov	ch, bl
    not	ch
    xor	ebp, ebp
    mov	eax, ebx
align 16, db 0x90
LBB26_14:
    mov	ebx, ebp
    mov	ebp, dword [edx + 12]
    mov	esi, dword [ebp + 4*edi]
    mov	ebp, esi
    shr	ebp, 1
    mov	cl, ch
    shr	ebp, cl
    mov	cl, al
    shl	esi, cl
    or	esi, ebx
    mov	ebx, dword [esp + 20]
    mov	dword [ebx + 4*edi], esi
    inc	edi
    cmp	edi, dword [edx + 4]
    jb	LBB26_14
LBB26_15:
    mov	eax, dword [esp]
    mov	ecx, dword [esp + 16]
    mov	dword [eax + 4*ecx], ebp
    mov	ebp, eax
    mov	esi, dword [esp + 4]
    test	esi, esi
    je	LBB26_16
    mov	edx, dword [edx + 8]
    cmp	dword [ebp + 4*ecx], 0
    mov	eax, dword [esp + 12]
    mov	edi, dword [esp + 8]
    je	LBB26_22
    mov	ecx, esi
    xor	ebx, ebx
LBB26_19:
    test	bl, bl
    je	LBB26_24
    xor	ebx, ebx
    jmp	LBB26_25
align 16, db 0x90
LBB26_21:
    lea	ecx, [esi - 1]
    cmp	dword [ebp + 4*esi - 8], 0
    mov	esi, ecx
    jne	LBB26_19
LBB26_22:
    cmp	esi, 1
    sete	bl
    jne	LBB26_21
    xor	ebx, ebx
    xor	ecx, ecx
    jmp	LBB26_25
LBB26_1:
    mov	dword [ecx + 4], 0
    mov	dword [ecx + 8], 0
    jmp	LBB26_2
LBB26_16:
    mov	ecx, esi
    mov	eax, dword [esp + 12]
    mov	edi, dword [esp + 8]
    xor	ebx, ebx
    jmp	LBB26_25
LBB26_24:
    cmp	edx, 1
    adc	edx, 0
    mov	ebx, edx
LBB26_25:
    mov	esi, dword [eax]
    mov	edx, dword [eax + 12]
    mov	dword [eax], edi
    mov	dword [eax + 4], ecx
    mov	dword [eax + 8], ebx
    mov	dword [eax + 12], ebp
    test	edx, edx
    je	LBB26_2
    shl	esi, 2
    push	esi
    push	edx
    call	dword [_freefn]
    add	esp, 32
    jmp	LBB26_27
LBB26_2:
    add	esp, 24
LBB26_27:
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB26_28:
    ud2
; -- End function

global _mpz_perfect_square_p
align 16, db 0x90
_mpz_perfect_square_p:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 16
    mov	edi, dword [esp + 36]
    cmp	dword [edi + 8], 0
    js	LBB27_1
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	esi, esp
    push	edi
    push	esi
    call	_mpz_sqrt
    add	esp, 8
    push	esi
    push	esi
    push	esi
    call	_mpz_mul
    add	esp, 12
    mov	eax, dword [esp + 8]
    xor	esi, esi
    cmp	eax, dword [edi + 8]
    jne	LBB27_11
    mov	ecx, dword [esp + 4]
    mov	esi, dword [edi + 4]
    cmp	ecx, esi
    jne	LBB27_14
    mov	edx, dword [esp + 12]
    mov	esi, ecx
align 16, db 0x90
LBB27_5:
    sub	esi, 1
    jb	LBB27_6
    mov	ebx, dword [edx + 4*ecx - 4]
    mov	ebp, dword [edi + 12]
    mov	ebp, dword [ebp + 4*ecx - 4]
    cmp	ebx, ebp
    mov	ecx, esi
    je	LBB27_5
    xor	edx, edx
    cmp	ebp, ebx
    jmp	LBB27_9
LBB27_1:
    xor	esi, esi
    jmp	LBB27_13
LBB27_14:
    xor	edx, edx
    cmp	esi, ecx
LBB27_9:
    adc	edx, -1
    or	edx, 1
    jmp	LBB27_10
LBB27_6:
    xor	edx, edx
LBB27_10:
    test	eax, eax
    sete	al
    test	edx, edx
    sete	cl
    or	cl, al
    movzx	esi, cl
LBB27_11:
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB27_13
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB27_13:
    mov	eax, esi
    add	esp, 16
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
; -- End function

global _mpq_init
align 16, db 0x90
_mpq_init:
    push	esi
    mov	esi, dword [esp + 8]
    mov	dword [esi + 4], 0
    mov	dword [esi], 0
    mov	dword [esi + 8], 0
    mov	dword [esi + 12], 0
    mov	dword [esi + 20], 0
    mov	dword [esi + 16], 0
    mov	dword [esi + 24], 0
    mov	dword [esi + 28], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB28_3
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB28_3
    mov	dword [esi + 28], eax
    mov	dword [esi + 16], 2
    mov	dword [eax], 1
    mov	eax, dword [esi + 28]
    mov	dword [eax + 4], 0
    mov	eax, dword [esi + 28]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esi + 20], eax
    mov	dword [esi + 24], 1
    pop	esi
    ret
LBB28_3:
    ud2
; -- End function

global _mpq_clear
align 16, db 0x90
_mpq_clear:
    push	esi
    mov	esi, dword [esp + 8]
    mov	eax, dword [esi + 12]
    test	eax, eax
    je	LBB29_2
    mov	ecx, dword [esi]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB29_2:
    mov	dword [esi + 4], 0
    mov	dword [esi], 0
    mov	dword [esi + 8], 0
    mov	dword [esi + 12], 0
    mov	eax, dword [esi + 28]
    test	eax, eax
    je	LBB29_4
    mov	ecx, dword [esi + 16]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB29_4:
    mov	dword [esi + 20], 0
    mov	dword [esi + 16], 0
    mov	dword [esi + 24], 0
    mov	dword [esi + 28], 0
    pop	esi
    ret
; -- End function

global _mpq_set
align 16, db 0x90
_mpq_set:
    push	edi
    push	esi
    mov	esi, dword [esp + 12]
    mov	edi, dword [esp + 16]
    push	edi
    push	esi
    call	_mpz_set
    add	esp, 8
    add	edi, 16
    add	esi, 16
    push	edi
    push	esi
    call	_mpz_set
    add	esp, 8
    pop	esi
    pop	edi
    ret
; -- End function

global _mpq_canonicalize
align 16, db 0x90
_mpq_canonicalize:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 56
    mov	esi, dword [esp + 76]
    mov	eax, dword [esi + 20]
    test	eax, eax
    je	LBB31_25
    lea	edi, [esi + 16]
    cmp	dword [esi + 4], 0
    je	LBB31_2
    cmp	dword [esi + 24], 0
    js	LBB31_11
    cmp	eax, 1
    je	LBB31_13
    jmp	LBB31_14
LBB31_2:
    mov	eax, dword [edi]
    cmp	eax, 1
    ja	LBB31_9
    mov	ecx, dword [esi + 28]
    test	ecx, ecx
    je	LBB31_5
    shl	eax, 2
    push	8
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB31_7
LBB31_11:
    mov	dword [esi + 24], 1
    neg	dword [esi + 8]
    cmp	eax, 1
    jne	LBB31_14
LBB31_13:
    mov	eax, dword [esi + 28]
    cmp	dword [eax], 1
    je	LBB31_24
LBB31_14:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	dword [esp + 20], 0
    mov	dword [esp + 16], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 28], 0
    mov	ebx, esp
    push	esi
    push	ebx
    call	_mpz_set
    add	esp, 8
    mov	dword [esp + 8], 1
    lea	esi, [esp + 16]
    mov	dword [esp + 32], edi
    push	edi
    push	esi
    call	_mpz_set
    add	esp, 8
    cmp	dword [esp + 20], 0
    je	LBB31_17
align 16, db 0x90
LBB31_15:
    xor	ecx, ecx
    mov	edx, ebx
    push	esi
    push	ebx
    call	_divrem
    add	esp, 8
    mov	eax, dword [esp + 12]
    mov	dword [esp + 36], eax
    mov	ecx, dword [esp + 8]
    mov	edx, dword [esp]
    mov	edi, dword [esp + 4]
    mov	eax, ebx
    mov	ebx, esi
    mov	esi, dword [esp + 16]
    mov	ebp, dword [esp + 20]
    mov	dword [esp], esi
    mov	dword [esp + 4], ebp
    mov	esi, dword [esp + 24]
    mov	dword [esp + 8], esi
    mov	esi, dword [esp + 28]
    mov	dword [esp + 12], esi
    mov	esi, ebx
    mov	ebx, eax
    mov	dword [esp + 16], edx
    mov	dword [esp + 20], edi
    mov	dword [esp + 24], ecx
    mov	eax, dword [esp + 36]
    mov	dword [esp + 28], eax
    cmp	dword [esp + 20], 0
    jne	LBB31_15
LBB31_17:
    cmp	dword [esp + 4], 1
    jne	LBB31_19
    mov	eax, dword [esp + 12]
    cmp	dword [eax], 1
    je	LBB31_20
LBB31_19:
    mov	ecx, dword [esp + 76]
    xor	edx, edx
    push	ebx
    push	ecx
    call	_divrem
    add	esp, 8
    mov	ecx, dword [esp + 32]
    xor	edx, edx
    push	ebx
    push	ecx
    call	_divrem
    add	esp, 8
LBB31_20:
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB31_22
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB31_22:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [esp + 28]
    test	eax, eax
    je	LBB31_24
    mov	ecx, dword [esp + 16]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
    jmp	LBB31_24
LBB31_5:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB31_25
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB31_25
LBB31_7:
    test	eax, eax
    je	LBB31_25
    mov	dword [esi + 28], eax
    mov	dword [esi + 16], 2
LBB31_9:
    mov	eax, dword [esi + 28]
    mov	dword [eax], 1
    mov	eax, dword [esi + 28]
    mov	dword [eax + 4], 0
    mov	eax, dword [esi + 28]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esi + 20], eax
    mov	dword [esi + 24], 1
LBB31_24:
    add	esp, 56
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB31_25:
    ud2
; -- End function

global _mpq_set_ui
align 16, db 0x90
_mpq_set_ui:
    push	ebx
    push	edi
    push	esi
    mov	edi, dword [esp + 24]
    mov	ebx, dword [esp + 20]
    mov	esi, dword [esp + 16]
    mov	eax, dword [esi]
    cmp	eax, 1
    ja	LBB32_7
    mov	ecx, dword [esi + 12]
    test	ecx, ecx
    je	LBB32_3
    shl	eax, 2
    push	8
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB32_5
LBB32_3:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB32_19
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB32_19
LBB32_5:
    test	eax, eax
    je	LBB32_19
    mov	dword [esi + 12], eax
    mov	dword [esi], 2
LBB32_7:
    mov	eax, dword [esi + 12]
    mov	dword [eax], ebx
    mov	eax, dword [esi + 12]
    mov	dword [eax + 4], 0
    xor	ecx, ecx
    test	ebx, ebx
    setne	cl
    mov	edx, dword [esi + 12]
    mov	eax, dword [esi + 16]
    cmp	dword [edx + 4], 0
    mov	edx, ecx
    je	LBB32_9
    mov	edx, 2
LBB32_9:
    mov	dword [esi + 4], edx
    mov	dword [esi + 8], ecx
    cmp	eax, 1
    ja	LBB32_16
    mov	ecx, dword [esi + 28]
    test	ecx, ecx
    je	LBB32_12
    shl	eax, 2
    push	8
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB32_14
LBB32_12:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB32_19
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB32_19
LBB32_14:
    test	eax, eax
    je	LBB32_19
    mov	dword [esi + 28], eax
    mov	dword [esi + 16], 2
LBB32_16:
    mov	eax, dword [esi + 28]
    mov	dword [eax], edi
    mov	eax, dword [esi + 28]
    mov	dword [eax + 4], 0
    mov	ecx, dword [esi + 28]
    xor	eax, eax
    test	edi, edi
    setne	al
    cmp	dword [ecx + 4], 0
    mov	ecx, eax
    je	LBB32_18
    mov	ecx, 2
LBB32_18:
    mov	dword [esi + 20], ecx
    mov	dword [esi + 24], eax
    pop	esi
    pop	edi
    pop	ebx
    jmp	_mpq_canonicalize
LBB32_19:
    ud2
; -- End function

global _mpq_neg
align 16, db 0x90
_mpq_neg:
    push	edi
    push	esi
    mov	esi, dword [esp + 12]
    mov	edi, dword [esp + 16]
    push	edi
    push	esi
    call	_mpz_set
    add	esp, 8
    add	edi, 16
    lea	eax, [esi + 16]
    push	edi
    push	eax
    call	_mpz_set
    add	esp, 8
    neg	dword [esi + 8]
    pop	esi
    pop	edi
    ret
; -- End function

global _mpq_inv
align 16, db 0x90
_mpq_inv:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 48
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	dword [esp + 20], 0
    mov	dword [esp + 16], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 28], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB34_7
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB34_7
    mov	ebx, dword [esp + 72]
    mov	edi, dword [esp + 68]
    lea	esi, [esp + 16]
    mov	dword [esp + 28], eax
    mov	dword [esp + 16], 2
    mov	dword [eax], 1
    mov	eax, dword [esp + 28]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 28]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esp + 20], eax
    mov	dword [esp + 24], 1
    lea	eax, [ebx + 16]
    mov	ebp, esp
    push	eax
    push	ebp
    call	_mpz_set
    add	esp, 8
    push	ebx
    push	esi
    call	_mpz_set
    add	esp, 8
    push	ebp
    call	_mpq_canonicalize
    add	esp, 4
    mov	eax, dword [edi + 12]
    mov	dword [esp + 44], eax
    mov	eax, dword [edi + 8]
    mov	dword [esp + 40], eax
    mov	eax, dword [edi]
    mov	ecx, dword [edi + 4]
    mov	dword [esp + 36], ecx
    mov	dword [esp + 32], eax
    mov	eax, dword [esp + 12]
    mov	dword [edi + 12], eax
    mov	eax, dword [esp + 8]
    mov	dword [edi + 8], eax
    mov	eax, dword [esp]
    mov	ecx, dword [esp + 4]
    mov	dword [edi + 4], ecx
    mov	dword [edi], eax
    mov	eax, dword [esp + 44]
    mov	dword [esp + 12], eax
    mov	eax, dword [esp + 40]
    mov	dword [esp + 8], eax
    mov	eax, dword [esp + 32]
    mov	ecx, dword [esp + 36]
    mov	dword [esp + 4], ecx
    mov	dword [esp], eax
    mov	eax, dword [edi + 28]
    mov	dword [esp + 44], eax
    mov	eax, dword [edi + 24]
    mov	dword [esp + 40], eax
    mov	eax, dword [edi + 16]
    mov	ecx, dword [edi + 20]
    mov	dword [esp + 36], ecx
    mov	dword [esp + 32], eax
    mov	eax, dword [esi + 12]
    mov	dword [edi + 28], eax
    mov	eax, dword [esi + 8]
    mov	dword [edi + 24], eax
    mov	eax, dword [esi]
    mov	ecx, dword [esi + 4]
    mov	dword [edi + 20], ecx
    mov	dword [edi + 16], eax
    mov	eax, dword [esp + 44]
    mov	dword [esi + 12], eax
    mov	eax, dword [esp + 40]
    mov	dword [esi + 8], eax
    mov	eax, dword [esp + 32]
    mov	ecx, dword [esp + 36]
    mov	dword [esi + 4], ecx
    mov	dword [esi], eax
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB34_4
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB34_4:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [esp + 28]
    test	eax, eax
    je	LBB34_6
    mov	ecx, dword [esp + 16]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB34_6:
    add	esp, 48
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB34_7:
    ud2
; -- End function

global _mpq_add
align 16, db 0x90
_mpq_add:
    mov	ecx, dword [esp + 4]
    mov	edx, dword [esp + 8]
    push	0
    push	dword [esp + 16]
    call	_qbinary
    add	esp, 8
    ret
; -- End function
align 16, db 0x90
_qbinary:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 60
    mov	dword [esp + 32], 0
    mov	dword [esp + 28], 0
    mov	dword [esp + 36], 0
    mov	dword [esp + 40], 0
    mov	dword [esp + 48], 0
    mov	dword [esp + 44], 0
    mov	dword [esp + 52], 0
    mov	dword [esp + 56], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB36_17
    mov	edi, edx
    mov	esi, ecx
    mov	dword [esp], 8
    call	eax
    test	eax, eax
    je	LBB36_17
    mov	ecx, dword [esp + 84]
    mov	edx, dword [esp + 80]
    lea	ebp, [esp + 44]
    mov	dword [esp + 56], eax
    mov	dword [esp + 44], 2
    mov	dword [eax], 1
    mov	eax, dword [esp + 56]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 56]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esp + 48], eax
    mov	dword [esp + 52], 1
    cmp	ecx, 1
    ja	LBB36_7
    mov	dword [esp + 16], 0
    mov	dword [esp + 12], 0
    mov	dword [esp + 20], 0
    mov	dword [esp + 24], 0
    lea	ebx, [edx + 16]
    mov	dword [esp + 8], ebx
    mov	dword [esp + 4], edi
    lea	eax, [esp + 28]
    mov	dword [esp], eax
    call	_mpz_mul
    add	edi, 16
    mov	dword [esp + 8], edi
    mov	eax, dword [esp + 80]
    mov	dword [esp + 4], eax
    lea	eax, [esp + 12]
    mov	dword [esp], eax
    call	_mpz_mul
    mov	eax, dword [esp + 20]
    cmp	dword [esp + 84], 0
    je	LBB36_5
    neg	eax
LBB36_5:
    mov	dword [esp + 4], eax
    lea	eax, [esp + 12]
    mov	dword [esp], eax
    lea	ecx, [esp + 28]
    mov	edx, ecx
    call	_signedadd
    mov	dword [esp + 8], ebx
    mov	dword [esp + 4], edi
    mov	dword [esp], ebp
    call	_mpz_mul
    mov	eax, dword [esp + 24]
    test	eax, eax
    je	LBB36_12
    mov	ecx, dword [esp + 12]
    shl	ecx, 2
    mov	dword [esp + 4], ecx
    mov	dword [esp], eax
    call	dword [_freefn]
    jmp	LBB36_12
LBB36_7:
    lea	ebx, [edx + 16]
    cmp	ecx, 2
    mov	eax, edx
    je	LBB36_9
    mov	eax, ebx
LBB36_9:
    mov	dword [esp + 4], edi
    lea	ecx, [esp + 28]
    mov	dword [esp], ecx
    mov	dword [esp + 8], eax
    je	LBB36_11
    mov	ebx, edx
LBB36_11:
    call	_mpz_mul
    add	edi, 16
    mov	dword [esp + 8], ebx
    mov	dword [esp + 4], edi
    mov	dword [esp], ebp
    call	_mpz_mul
LBB36_12:
    lea	eax, [esp + 28]
    mov	dword [esp], eax
    call	_mpq_canonicalize
    mov	eax, dword [esi + 12]
    mov	dword [esp + 24], eax
    mov	eax, dword [esi + 8]
    mov	dword [esp + 20], eax
    mov	eax, dword [esi]
    mov	ecx, dword [esi + 4]
    mov	dword [esp + 16], ecx
    mov	dword [esp + 12], eax
    mov	eax, dword [esp + 40]
    mov	dword [esi + 12], eax
    mov	eax, dword [esp + 36]
    mov	dword [esi + 8], eax
    mov	eax, dword [esp + 28]
    mov	ecx, dword [esp + 32]
    mov	dword [esi + 4], ecx
    mov	dword [esi], eax
    mov	eax, dword [esp + 24]
    mov	dword [esp + 40], eax
    mov	eax, dword [esp + 20]
    mov	dword [esp + 36], eax
    mov	eax, dword [esp + 12]
    mov	ecx, dword [esp + 16]
    mov	dword [esp + 32], ecx
    mov	dword [esp + 28], eax
    mov	eax, dword [esi + 28]
    mov	dword [esp + 24], eax
    mov	eax, dword [esi + 24]
    mov	dword [esp + 20], eax
    mov	eax, dword [esi + 16]
    mov	ecx, dword [esi + 20]
    mov	dword [esp + 16], ecx
    mov	dword [esp + 12], eax
    mov	eax, dword [ebp + 12]
    mov	dword [esi + 28], eax
    mov	eax, dword [ebp + 8]
    mov	dword [esi + 24], eax
    mov	eax, dword [ebp]
    mov	ecx, dword [ebp + 4]
    mov	dword [esi + 20], ecx
    mov	dword [esi + 16], eax
    mov	eax, dword [esp + 24]
    mov	dword [ebp + 12], eax
    mov	eax, dword [esp + 20]
    mov	dword [ebp + 8], eax
    mov	eax, dword [esp + 12]
    mov	ecx, dword [esp + 16]
    mov	dword [ebp + 4], ecx
    mov	dword [ebp], eax
    mov	eax, dword [esp + 40]
    test	eax, eax
    je	LBB36_14
    mov	ecx, dword [esp + 28]
    shl	ecx, 2
    mov	dword [esp + 4], ecx
    mov	dword [esp], eax
    call	dword [_freefn]
LBB36_14:
    mov	dword [esp + 32], 0
    mov	dword [esp + 28], 0
    mov	dword [esp + 36], 0
    mov	dword [esp + 40], 0
    mov	eax, dword [esp + 56]
    test	eax, eax
    je	LBB36_16
    mov	ecx, dword [esp + 44]
    shl	ecx, 2
    mov	dword [esp + 4], ecx
    mov	dword [esp], eax
    call	dword [_freefn]
LBB36_16:
    add	esp, 60
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB36_17:
    ud2
; -- End function

global _mpq_sub
align 16, db 0x90
_mpq_sub:
    mov	ecx, dword [esp + 4]
    mov	edx, dword [esp + 8]
    push	1
    push	dword [esp + 16]
    call	_qbinary
    add	esp, 8
    ret
; -- End function

global _mpq_mul
align 16, db 0x90
_mpq_mul:
    mov	ecx, dword [esp + 4]
    mov	edx, dword [esp + 8]
    push	2
    push	dword [esp + 16]
    call	_qbinary
    add	esp, 8
    ret
; -- End function

global _mpq_div
align 16, db 0x90
_mpq_div:
    mov	ecx, dword [esp + 4]
    mov	edx, dword [esp + 8]
    push	3
    push	dword [esp + 16]
    call	_qbinary
    add	esp, 8
    ret
; -- End function

global _mpf_init2
align 16, db 0x90
_mpf_init2:
    push	esi
    mov	eax, dword [esp + 12]
    cmp	eax, 2147483617
    jae	LBB40_6
    mov	esi, dword [esp + 8]
    cmp	eax, 2
    mov	ecx, 32
    jb	LBB40_3
    add	eax, 31
    and	eax, -32
    mov	ecx, eax
LBB40_3:
    mov	dword [esi + 32], ecx
    mov	dword [esi + 4], 0
    mov	dword [esi], 0
    mov	dword [esi + 8], 0
    mov	dword [esi + 12], 0
    mov	dword [esi + 20], 0
    mov	dword [esi + 16], 0
    mov	dword [esi + 24], 0
    mov	dword [esi + 28], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB40_6
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB40_6
    mov	dword [esi + 28], eax
    mov	dword [esi + 16], 2
    mov	dword [eax], 1
    mov	eax, dword [esi + 28]
    mov	dword [eax + 4], 0
    mov	eax, dword [esi + 28]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esi + 20], eax
    mov	dword [esi + 24], 1
    pop	esi
    ret
LBB40_6:
    ud2
; -- End function

global _mpf_clear
align 16, db 0x90
_mpf_clear:
    push	esi
    mov	esi, dword [esp + 8]
    mov	eax, dword [esi + 12]
    test	eax, eax
    je	LBB41_2
    mov	ecx, dword [esi]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB41_2:
    mov	dword [esi + 4], 0
    mov	dword [esi], 0
    mov	dword [esi + 8], 0
    mov	dword [esi + 12], 0
    mov	eax, dword [esi + 28]
    test	eax, eax
    je	LBB41_4
    mov	ecx, dword [esi + 16]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB41_4:
    mov	dword [esi + 20], 0
    mov	dword [esi + 16], 0
    mov	dword [esi + 24], 0
    mov	dword [esi + 28], 0
    mov	dword [esi + 32], 0
    pop	esi
    ret
; -- End function

global _mpf_get_prec
align 16, db 0x90
_mpf_get_prec:
    mov	eax, dword [esp + 4]
    mov	eax, dword [eax + 32]
    ret
; -- End function

global _mpf_set_q
align 16, db 0x90
_mpf_set_q:
    push	edi
    push	esi
    mov	esi, dword [esp + 12]
    mov	edi, dword [esp + 16]
    push	edi
    push	esi
    call	_mpz_set
    add	esp, 8
    add	edi, 16
    lea	eax, [esi + 16]
    push	edi
    push	eax
    call	_mpz_set
    add	esp, 8
    mov	ecx, esi
    pop	esi
    pop	edi
    jmp	_quant
; -- End function
align 16, db 0x90
_quant:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 16
    cmp	dword [ecx + 4], 0
    je	LBB44_22
    mov	esi, ecx
    mov	ebx, dword [ecx + 32]
    call	_bexp
    mov	edi, eax
    not	edi
    mov	eax, edi
    sar	eax, 31
    add	edi, ebx
    adc	eax, 0
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    js	LBB44_11
    cmp	edi, 2147483633
    sbb	eax, 0
    jae	LBB44_23
    mov	ebp, esp
    mov	ecx, ebp
    mov	edx, esi
    push	edi
    call	_lshift
    add	esp, 4
    lea	ebx, [esi + 16]
    mov	ecx, esi
    xor	edx, edx
    push	ebx
    push	ebp
    call	_divrem
    add	esp, 8
    mov	eax, dword [esi + 16]
    cmp	eax, 1
    ja	LBB44_10
    mov	ecx, dword [esi + 28]
    test	ecx, ecx
    je	LBB44_6
    shl	eax, 2
    push	8
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB44_8
LBB44_11:
    xor	ecx, ecx
    neg	edi
    sbb	ecx, eax
    cmp	edi, 2147483633
    sbb	ecx, 0
    jae	LBB44_23
    lea	edx, [esi + 16]
    mov	ebx, esp
    mov	ecx, ebx
    push	edi
    call	_lshift
    add	esp, 4
    mov	ecx, esi
    xor	edx, edx
    push	ebx
    push	esi
    call	_divrem
    add	esp, 8
    mov	ecx, esi
    mov	edx, esi
    push	edi
    call	_lshift
    add	esp, 4
    mov	eax, dword [esi + 16]
    cmp	eax, 1
    ja	LBB44_19
    mov	ecx, dword [esi + 28]
    test	ecx, ecx
    je	LBB44_15
    shl	eax, 2
    push	8
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB44_17
LBB44_6:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB44_23
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB44_23
LBB44_8:
    test	eax, eax
    je	LBB44_23
    mov	dword [esi + 28], eax
    mov	dword [esi + 16], 2
LBB44_10:
    mov	eax, dword [esi + 28]
    mov	dword [eax], 1
    mov	eax, dword [esi + 28]
    mov	dword [eax + 4], 0
    mov	eax, dword [esi + 28]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esi + 20], eax
    mov	dword [esi + 24], 1
    mov	ecx, ebx
    mov	edx, ebx
    push	edi
    call	_lshift
    add	esp, 4
    jmp	LBB44_20
LBB44_15:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB44_23
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB44_23
LBB44_17:
    test	eax, eax
    je	LBB44_23
    mov	dword [esi + 28], eax
    mov	dword [esi + 16], 2
LBB44_19:
    mov	eax, dword [esi + 28]
    mov	dword [eax], 1
    mov	eax, dword [esi + 28]
    mov	dword [eax + 4], 0
    mov	eax, dword [esi + 28]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esi + 20], eax
    mov	dword [esi + 24], 1
LBB44_20:
    push	esi
    call	_mpq_canonicalize
    add	esp, 4
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB44_22
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB44_22:
    add	esp, 16
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB44_23:
    ud2
; -- End function

global _mpf_set
align 16, db 0x90
_mpf_set:
    push	edi
    push	esi
    mov	esi, dword [esp + 12]
    mov	edi, dword [esp + 16]
    push	edi
    push	esi
    call	_mpz_set
    add	esp, 8
    add	edi, 16
    lea	eax, [esi + 16]
    push	edi
    push	eax
    call	_mpz_set
    add	esp, 8
    mov	ecx, esi
    pop	esi
    pop	edi
    jmp	_quant
; -- End function

global _mpf_set_z
align 16, db 0x90
_mpf_set_z:
    push	esi
    mov	esi, dword [esp + 8]
    push	dword [esp + 12]
    push	esi
    call	_mpz_set
    add	esp, 8
    mov	eax, dword [esi + 16]
    cmp	eax, 1
    ja	LBB46_7
    mov	ecx, dword [esi + 28]
    test	ecx, ecx
    je	LBB46_3
    shl	eax, 2
    push	8
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB46_5
LBB46_3:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB46_8
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB46_8
LBB46_5:
    test	eax, eax
    je	LBB46_8
    mov	dword [esi + 28], eax
    mov	dword [esi + 16], 2
LBB46_7:
    mov	eax, dword [esi + 28]
    mov	dword [eax], 1
    mov	eax, dword [esi + 28]
    mov	dword [eax + 4], 0
    mov	eax, dword [esi + 28]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esi + 20], eax
    mov	dword [esi + 24], 1
    mov	ecx, esi
    pop	esi
    jmp	_quant
LBB46_8:
    ud2
; -- End function

global _mpf_set_si
align 16, db 0x90
_mpf_set_si:
    push	edi
    push	esi
    mov	edi, dword [esp + 16]
    mov	esi, dword [esp + 12]
    mov	eax, dword [esi]
    cmp	eax, 1
    ja	LBB47_7
    mov	ecx, dword [esi + 12]
    test	ecx, ecx
    je	LBB47_3
    shl	eax, 2
    push	8
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB47_5
LBB47_3:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB47_19
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB47_19
LBB47_5:
    test	eax, eax
    je	LBB47_19
    mov	dword [esi + 12], eax
    mov	dword [esi], 2
LBB47_7:
    mov	eax, edi
    sar	eax, 31
    mov	ecx, edi
    xor	ecx, eax
    sub	ecx, eax
    mov	eax, dword [esi + 12]
    mov	dword [eax], ecx
    mov	eax, dword [esi + 12]
    mov	dword [eax + 4], 0
    xor	ecx, ecx
    test	edi, edi
    setne	cl
    mov	edx, ecx
    jns	LBB47_9
    mov	edx, -1
LBB47_9:
    mov	edi, dword [esi + 12]
    mov	eax, dword [esi + 16]
    cmp	dword [edi + 4], 0
    je	LBB47_11
    mov	ecx, 2
LBB47_11:
    mov	dword [esi + 4], ecx
    mov	dword [esi + 8], edx
    cmp	eax, 1
    ja	LBB47_18
    mov	ecx, dword [esi + 28]
    test	ecx, ecx
    je	LBB47_14
    shl	eax, 2
    push	8
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB47_16
LBB47_14:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB47_19
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB47_19
LBB47_16:
    test	eax, eax
    je	LBB47_19
    mov	dword [esi + 28], eax
    mov	dword [esi + 16], 2
LBB47_18:
    mov	eax, dword [esi + 28]
    mov	dword [eax], 1
    mov	eax, dword [esi + 28]
    mov	dword [eax + 4], 0
    mov	eax, dword [esi + 28]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esi + 20], eax
    mov	dword [esi + 24], 1
    mov	ecx, esi
    pop	esi
    pop	edi
    jmp	_quant
LBB47_19:
    ud2
; -- End function

global _mpz_set_f
align 16, db 0x90
_mpz_set_f:
    push	esi
    mov	ecx, dword [esp + 8]
    mov	eax, dword [esp + 12]
    lea	esi, [eax + 16]
    xor	edx, edx
    push	esi
    push	eax
    call	_divrem
    add	esp, 8
    pop	esi
    ret
; -- End function

global _mpq_set_f
align 16, db 0x90
_mpq_set_f:
    push	edi
    push	esi
    mov	esi, dword [esp + 12]
    mov	edi, dword [esp + 16]
    push	edi
    push	esi
    call	_mpz_set
    add	esp, 8
    add	edi, 16
    add	esi, 16
    push	edi
    push	esi
    call	_mpz_set
    add	esp, 8
    pop	esi
    pop	edi
    ret
; -- End function

global _mpf_cmp
align 16, db 0x90
_mpf_cmp:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 32
    mov	edi, dword [esp + 52]
    mov	esi, dword [esp + 56]
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	dword [esp + 20], 0
    mov	dword [esp + 16], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 28], 0
    lea	eax, [esi + 16]
    mov	ecx, esp
    push	eax
    push	edi
    push	ecx
    call	_mpz_mul
    add	esp, 12
    add	edi, 16
    lea	eax, [esp + 16]
    push	edi
    push	esi
    push	eax
    call	_mpz_mul
    add	esp, 12
    mov	eax, dword [esp + 8]
    cmp	eax, dword [esp + 24]
    jne	LBB50_1
    mov	ecx, dword [esp + 4]
    mov	edx, dword [esp + 20]
    cmp	ecx, edx
    jne	LBB50_15
    mov	edx, dword [esp + 12]
    mov	esi, dword [esp + 28]
    mov	edi, ecx
align 16, db 0x90
LBB50_4:
    sub	edi, 1
    jb	LBB50_5
    mov	ebx, dword [edx + 4*ecx - 4]
    mov	ebp, dword [esi + 4*ecx - 4]
    cmp	ebx, ebp
    mov	ecx, edi
    je	LBB50_4
    xor	esi, esi
    cmp	ebp, ebx
    jmp	LBB50_8
LBB50_1:
    setg	al
    movzx	eax, al
    lea	esi, [eax + eax - 1]
    jmp	LBB50_10
LBB50_15:
    xor	esi, esi
    cmp	edx, ecx
LBB50_8:
    adc	esi, -1
    or	esi, 1
    jmp	LBB50_9
LBB50_5:
    xor	esi, esi
LBB50_9:
    imul	esi, eax
LBB50_10:
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB50_12
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB50_12:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [esp + 28]
    test	eax, eax
    je	LBB50_14
    mov	ecx, dword [esp + 16]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB50_14:
    mov	eax, esi
    add	esp, 32
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
; -- End function

global _mpf_cmp_z
align 16, db 0x90
_mpf_cmp_z:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 16
    mov	esi, dword [esp + 36]
    mov	eax, dword [esp + 40]
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    lea	ecx, [esi + 16]
    mov	edx, esp
    push	ecx
    push	eax
    push	edx
    call	_mpz_mul
    add	esp, 12
    mov	eax, dword [esi + 8]
    cmp	eax, dword [esp + 8]
    jne	LBB51_1
    mov	ecx, dword [esi + 4]
    mov	edx, dword [esp + 4]
    cmp	ecx, edx
    jne	LBB51_13
    mov	edx, dword [esp + 12]
    mov	edi, ecx
align 16, db 0x90
LBB51_4:
    sub	edi, 1
    jb	LBB51_5
    mov	ebx, dword [esi + 12]
    mov	ebx, dword [ebx + 4*ecx - 4]
    mov	ebp, dword [edx + 4*ecx - 4]
    cmp	ebx, ebp
    mov	ecx, edi
    je	LBB51_4
    xor	esi, esi
    cmp	ebp, ebx
    jmp	LBB51_8
LBB51_1:
    setg	al
    movzx	eax, al
    lea	esi, [eax + eax - 1]
    jmp	LBB51_10
LBB51_13:
    xor	esi, esi
    cmp	edx, ecx
LBB51_8:
    adc	esi, -1
    or	esi, 1
    jmp	LBB51_9
LBB51_5:
    xor	esi, esi
LBB51_9:
    imul	esi, eax
LBB51_10:
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB51_12
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB51_12:
    mov	eax, esi
    add	esp, 16
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
; -- End function

global _mpf_cmp_si
align 16, db 0x90
_mpf_cmp_si:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 36
    mov	dword [esp + 8], 0
    mov	dword [esp + 4], 0
    mov	dword [esp + 12], 0
    mov	dword [esp + 16], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB52_17
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB52_17
    mov	esi, eax
    mov	ecx, dword [esp + 60]
    mov	edi, dword [esp + 56]
    mov	dword [esp + 16], eax
    mov	dword [esp + 4], 2
    mov	eax, ecx
    sar	eax, 31
    mov	edx, ecx
    xor	edx, eax
    sub	edx, eax
    mov	dword [esi], edx
    mov	dword [esi + 4], 0
    xor	eax, eax
    test	ecx, ecx
    setne	al
    mov	dword [esp + 8], eax
    jns	LBB52_4
    mov	eax, -1
LBB52_4:
    mov	dword [esp + 12], eax
    mov	dword [esp + 24], 0
    mov	dword [esp + 20], 0
    mov	dword [esp + 28], 0
    mov	dword [esp + 32], 0
    lea	eax, [edi + 16]
    lea	ecx, [esp + 4]
    lea	edx, [esp + 20]
    push	eax
    push	ecx
    push	edx
    call	_mpz_mul
    add	esp, 12
    mov	edx, dword [edi + 8]
    cmp	edx, dword [esp + 28]
    jne	LBB52_5
    mov	ecx, dword [edi + 4]
    mov	eax, dword [esp + 24]
    cmp	ecx, eax
    jne	LBB52_18
    mov	dword [esp], edx
    mov	edx, dword [esp + 32]
    mov	ebx, ecx
align 16, db 0x90
LBB52_8:
    sub	ebx, 1
    jb	LBB52_9
    mov	eax, dword [edi + 12]
    mov	ebp, dword [eax + 4*ecx - 4]
    mov	eax, dword [edx + 4*ecx - 4]
    cmp	ebp, eax
    mov	ecx, ebx
    je	LBB52_8
    xor	edi, edi
    cmp	eax, ebp
    adc	edi, -1
    or	edi, 1
    jmp	LBB52_12
LBB52_5:
    setg	al
    movzx	eax, al
    lea	edi, [eax + eax - 1]
    jmp	LBB52_14
LBB52_18:
    xor	edi, edi
    cmp	eax, ecx
    adc	edi, -1
    or	edi, 1
    jmp	LBB52_13
LBB52_9:
    xor	edi, edi
LBB52_12:
    mov	edx, dword [esp]
LBB52_13:
    imul	edi, edx
LBB52_14:
    mov	eax, dword [esp + 32]
    test	eax, eax
    je	LBB52_16
    mov	ecx, dword [esp + 20]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB52_16:
    mov	eax, dword [esp + 4]
    shl	eax, 2
    push	eax
    push	esi
    call	dword [_freefn]
    add	esp, 8
    mov	eax, edi
    add	esp, 36
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB52_17:
    ud2
; -- End function

global _mpf_add
align 16, db 0x90
_mpf_add:
    push	esi
    mov	esi, dword [esp + 8]
    mov	edx, dword [esp + 12]
    mov	ecx, esi
    push	0
    push	dword [esp + 20]
    call	_qbinary
    add	esp, 8
    mov	ecx, esi
    pop	esi
    jmp	_quant
; -- End function

global _mpf_sub
align 16, db 0x90
_mpf_sub:
    push	esi
    mov	esi, dword [esp + 8]
    mov	edx, dword [esp + 12]
    mov	ecx, esi
    push	1
    push	dword [esp + 20]
    call	_qbinary
    add	esp, 8
    mov	ecx, esi
    pop	esi
    jmp	_quant
; -- End function

global _mpf_mul
align 16, db 0x90
_mpf_mul:
    push	esi
    mov	esi, dword [esp + 8]
    mov	edx, dword [esp + 12]
    mov	ecx, esi
    push	2
    push	dword [esp + 20]
    call	_qbinary
    add	esp, 8
    mov	ecx, esi
    pop	esi
    jmp	_quant
; -- End function

global _mpf_div
align 16, db 0x90
_mpf_div:
    push	esi
    mov	esi, dword [esp + 8]
    mov	edx, dword [esp + 12]
    mov	ecx, esi
    push	3
    push	dword [esp + 20]
    call	_qbinary
    add	esp, 8
    mov	ecx, esi
    pop	esi
    jmp	_quant
; -- End function

global _mpf_pow_ui
align 16, db 0x90
_mpf_pow_ui:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 72
    mov	esi, dword [esp + 92]
    mov	eax, dword [esi + 32]
    cmp	eax, 2147483617
    jae	LBB57_60
    cmp	eax, 2
    mov	ecx, 32
    jb	LBB57_3
    add	eax, 31
    and	eax, -32
    mov	ecx, eax
LBB57_3:
    mov	dword [esp + 68], ecx
    mov	dword [esp + 40], 0
    mov	dword [esp + 36], 0
    mov	dword [esp + 44], 0
    mov	dword [esp + 48], 0
    mov	dword [esp + 56], 0
    mov	dword [esp + 52], 0
    mov	dword [esp + 60], 0
    mov	dword [esp + 64], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB57_60
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB57_60
    mov	dword [esp + 64], eax
    mov	dword [esp + 52], 2
    mov	dword [eax], 1
    mov	eax, dword [esp + 64]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 64]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esp + 56], eax
    mov	dword [esp + 60], 1
    mov	eax, dword [esi + 32]
    cmp	eax, 2147483617
    jae	LBB57_60
    cmp	eax, 2
    mov	ecx, 32
    jb	LBB57_8
    add	eax, 31
    and	eax, -32
    mov	ecx, eax
LBB57_8:
    mov	dword [esp + 32], ecx
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	dword [esp + 20], 0
    mov	dword [esp + 16], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 28], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB57_60
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB57_60
    mov	ebx, dword [esp + 100]
    mov	ebp, dword [esp + 96]
    mov	dword [esp + 28], eax
    mov	dword [esp + 16], 2
    mov	dword [eax], 1
    mov	eax, dword [esp + 28]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 28]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esp + 20], eax
    mov	dword [esp + 24], 1
    lea	edi, [esp + 36]
    push	ebp
    push	edi
    call	_mpz_set
    add	esp, 8
    add	ebp, 16
    push	ebp
    lea	eax, [esp + 56]
    push	eax
    call	_mpz_set
    add	esp, 8
    mov	ecx, edi
    call	_quant
    mov	eax, esp
    push	1
    push	eax
    call	_mpf_set_si
    add	esp, 8
    test	ebx, ebx
    je	LBB57_17
    mov	ebp, esp
    jmp	LBB57_12
align 16, db 0x90
LBB57_16:
    mov	eax, ebx
    shr	eax, 1
    cmp	ebx, 1
    mov	ebx, eax
    jbe	LBB57_17
LBB57_12:
    test	bl, 1
    je	LBB57_14
    mov	ecx, ebp
    mov	edx, ebp
    push	2
    push	edi
    call	_qbinary
    add	esp, 8
    mov	ecx, ebp
    call	_quant
LBB57_14:
    cmp	ebx, 1
    je	LBB57_16
    mov	ecx, edi
    mov	edx, edi
    push	2
    push	edi
    call	_qbinary
    add	esp, 8
    mov	ecx, edi
    call	_quant
    jmp	LBB57_16
LBB57_17:
    mov	ebx, esp
    cmp	ebx, esi
    je	LBB57_34
    mov	edi, dword [esp + 4]
    mov	eax, dword [esi]
    cmp	eax, edi
    jae	LBB57_30
    cmp	edi, 67108864
    jae	LBB57_60
    cmp	eax, 33554432
    setb	cl
    mov	edx, eax
    shl	edx, cl
    cmp	edi, edx
    ja	LBB57_22
    mov	edi, edx
LBB57_22:
    cmp	edi, 3
    jae	LBB57_24
    mov	edi, 2
LBB57_24:
    mov	ecx, dword [esi + 12]
    test	ecx, ecx
    je	LBB57_26
    lea	edx, [4*edi]
    shl	eax, 2
    push	edx
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB57_28
LBB57_26:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB57_60
    lea	ecx, [4*edi]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB57_60
LBB57_28:
    test	eax, eax
    je	LBB57_60
    mov	dword [esi + 12], eax
    mov	dword [esi], edi
LBB57_30:
    mov	ecx, dword [esp + 4]
    test	ecx, ecx
    je	LBB57_33
    xor	eax, eax
align 16, db 0x90
LBB57_32:
    mov	ecx, dword [esp + 12]
    mov	ecx, dword [ecx + 4*eax]
    mov	edx, dword [esi + 12]
    mov	dword [edx + 4*eax], ecx
    inc	eax
    mov	ecx, dword [esp + 4]
    cmp	eax, ecx
    jb	LBB57_32
LBB57_33:
    mov	dword [esi + 4], ecx
    mov	eax, dword [esp + 8]
    mov	dword [esi + 8], eax
LBB57_34:
    cmp	ebx, esi
    je	LBB57_51
    mov	edi, dword [esp + 20]
    mov	eax, dword [esi + 16]
    cmp	eax, edi
    jae	LBB57_47
    cmp	edi, 67108864
    jae	LBB57_60
    cmp	eax, 33554432
    setb	cl
    mov	edx, eax
    shl	edx, cl
    cmp	edi, edx
    ja	LBB57_39
    mov	edi, edx
LBB57_39:
    cmp	edi, 3
    jae	LBB57_41
    mov	edi, 2
LBB57_41:
    mov	ecx, dword [esi + 28]
    test	ecx, ecx
    je	LBB57_43
    lea	edx, [4*edi]
    shl	eax, 2
    push	edx
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB57_45
LBB57_43:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB57_60
    lea	ecx, [4*edi]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB57_60
LBB57_45:
    test	eax, eax
    je	LBB57_60
    mov	dword [esi + 28], eax
    mov	dword [esi + 16], edi
LBB57_47:
    mov	ecx, dword [esp + 20]
    test	ecx, ecx
    je	LBB57_50
    xor	eax, eax
align 16, db 0x90
LBB57_49:
    mov	ecx, dword [esp + 28]
    mov	ecx, dword [ecx + 4*eax]
    mov	edx, dword [esi + 28]
    mov	dword [edx + 4*eax], ecx
    inc	eax
    mov	ecx, dword [esp + 20]
    cmp	eax, ecx
    jb	LBB57_49
LBB57_50:
    mov	dword [esi + 20], ecx
    mov	eax, dword [esp + 24]
    mov	dword [esi + 24], eax
LBB57_51:
    mov	ecx, esi
    call	_quant
    mov	eax, dword [esp + 48]
    test	eax, eax
    je	LBB57_53
    mov	ecx, dword [esp + 36]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB57_53:
    mov	dword [esp + 40], 0
    mov	dword [esp + 36], 0
    mov	dword [esp + 44], 0
    mov	dword [esp + 48], 0
    mov	eax, dword [esp + 64]
    test	eax, eax
    je	LBB57_55
    mov	ecx, dword [esp + 52]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB57_55:
    mov	dword [esp + 56], 0
    mov	dword [esp + 52], 0
    mov	dword [esp + 60], 0
    mov	dword [esp + 64], 0
    mov	dword [esp + 68], 0
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB57_57
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB57_57:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [esp + 28]
    test	eax, eax
    je	LBB57_59
    mov	ecx, dword [esp + 16]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB57_59:
    add	esp, 72
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB57_60:
    ud2
; -- End function

global _mpf_sqrt
align 16, db 0x90
_mpf_sqrt:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 48
    mov	ebx, dword [esp + 72]
    cmp	dword [ebx + 8], 0
    js	LBB58_29
    mov	ebp, dword [esp + 68]
    cmp	dword [ebx + 4], 0
    je	LBB58_2
    mov	ecx, ebx
    call	_bexp
    mov	esi, eax
    mov	eax, dword [ebp + 32]
    test	esi, esi
    js	LBB58_5
    shr	esi, 1
    jmp	LBB58_6
LBB58_2:
    push	0
    push	ebp
    call	_mpf_set_si
    add	esp, 56
    jmp	LBB58_28
LBB58_5:
    lea	ecx, [esi - 1]
    shr	ecx, 31
    lea	esi, [esi + ecx - 1]
    sar	esi, 1
LBB58_6:
    not	esi
    mov	edi, esi
    sar	edi, 31
    add	esi, eax
    adc	edi, 0
    mov	dword [esp + 20], 0
    mov	dword [esp + 16], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 28], 0
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    lea	eax, [esp + 16]
    push	ebx
    push	eax
    call	_mpz_set
    add	esp, 8
    add	ebx, 16
    mov	eax, esp
    push	ebx
    push	eax
    call	_mpz_set
    add	esp, 8
    test	edi, edi
    js	LBB58_9
    cmp	esi, 1073741817
    mov	eax, edi
    sbb	eax, 0
    jae	LBB58_29
    lea	eax, [esi + esi]
    lea	ecx, [esp + 16]
    jmp	LBB58_11
LBB58_9:
    mov	ecx, edi
    shld	ecx, esi, 1
    lea	eax, [esi + esi]
    xor	edx, edx
    neg	eax
    sbb	edx, ecx
    cmp	eax, 2147483633
    sbb	edx, 0
    jae	LBB58_29
    mov	ecx, esp
LBB58_11:
    mov	edx, ecx
    push	eax
    call	_lshift
    add	esp, 4
    lea	ebx, [esp + 16]
    mov	ecx, ebx
    xor	edx, edx
    mov	eax, esp
    push	eax
    push	ebx
    call	_divrem
    add	esp, 8
    push	ebx
    push	ebx
    call	_mpz_sqrt
    add	esp, 8
    mov	eax, dword [esp]
    cmp	eax, 1
    ja	LBB58_18
    mov	ecx, dword [esp + 12]
    test	ecx, ecx
    je	LBB58_14
    shl	eax, 2
    push	8
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB58_16
LBB58_14:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB58_29
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB58_29
LBB58_16:
    test	eax, eax
    je	LBB58_29
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
LBB58_18:
    mov	eax, dword [esp + 12]
    mov	dword [eax], 1
    mov	eax, dword [esp + 12]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 12]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    test	edi, edi
    mov	dword [esp + 4], eax
    mov	dword [esp + 8], 1
    js	LBB58_21
    cmp	esi, 2147483633
    sbb	edi, 0
    jae	LBB58_29
    mov	ecx, esp
    jmp	LBB58_23
LBB58_21:
    xor	eax, eax
    neg	esi
    sbb	eax, edi
    cmp	esi, 2147483633
    sbb	eax, 0
    jae	LBB58_29
    lea	ecx, [esp + 16]
LBB58_23:
    mov	edx, ecx
    push	esi
    call	_lshift
    add	esp, 4
    mov	eax, dword [ebp + 12]
    mov	dword [esp + 44], eax
    mov	eax, dword [ebp + 8]
    mov	dword [esp + 40], eax
    mov	eax, dword [ebp]
    mov	ecx, dword [ebp + 4]
    mov	dword [esp + 36], ecx
    mov	dword [esp + 32], eax
    mov	eax, dword [esp + 28]
    mov	dword [ebp + 12], eax
    mov	eax, dword [esp + 24]
    mov	dword [ebp + 8], eax
    mov	eax, dword [esp + 16]
    mov	ecx, dword [esp + 20]
    mov	dword [ebp + 4], ecx
    mov	dword [ebp], eax
    mov	eax, dword [esp + 44]
    mov	dword [esp + 28], eax
    mov	eax, dword [esp + 40]
    mov	dword [esp + 24], eax
    mov	eax, dword [esp + 32]
    mov	ecx, dword [esp + 36]
    mov	dword [esp + 20], ecx
    mov	dword [esp + 16], eax
    mov	eax, dword [ebp + 28]
    mov	dword [esp + 44], eax
    mov	eax, dword [ebp + 24]
    mov	dword [esp + 40], eax
    mov	eax, dword [ebp + 16]
    mov	ecx, dword [ebp + 20]
    mov	dword [esp + 36], ecx
    mov	dword [esp + 32], eax
    mov	eax, dword [esp + 12]
    mov	dword [ebp + 28], eax
    mov	eax, dword [esp + 8]
    mov	dword [ebp + 24], eax
    mov	eax, dword [esp]
    mov	ecx, dword [esp + 4]
    mov	dword [ebp + 20], ecx
    mov	dword [ebp + 16], eax
    mov	eax, dword [esp + 44]
    mov	dword [esp + 12], eax
    mov	eax, dword [esp + 40]
    mov	dword [esp + 8], eax
    mov	eax, dword [esp + 32]
    mov	ecx, dword [esp + 36]
    mov	dword [esp + 4], ecx
    mov	dword [esp], eax
    push	ebp
    call	_mpq_canonicalize
    add	esp, 4
    mov	eax, dword [esp + 28]
    test	eax, eax
    je	LBB58_25
    mov	ecx, dword [esp + 16]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB58_25:
    mov	dword [esp + 20], 0
    mov	dword [esp + 16], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 28], 0
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB58_27
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB58_27:
    add	esp, 48
LBB58_28:
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB58_29:
    ud2
; -- End function
align 16, db 0x90
_bexp:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 16
    mov	esi, ecx
    mov	ecx, dword [ecx + 4]
    xor	edi, edi
    test	ecx, ecx
    mov	eax, 0
    je	LBB59_2
    mov	edx, dword [esi + 12]
    lea	eax, [ecx - 1]
    shl	eax, 5
    bsr	ecx, dword [edx + 4*ecx - 4]
    xor	ecx, 31
    sub	eax, ecx
    add	eax, 32
LBB59_2:
    mov	ecx, dword [esi + 20]
    test	ecx, ecx
    je	LBB59_4
    mov	edx, dword [esi + 28]
    bsr	edi, dword [edx + 4*ecx - 4]
    dec	ecx
    xor	edi, 31
    shl	ecx, 5
    sub	edi, ecx
    add	edi, -32
LBB59_4:
    add	edi, eax
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    js	LBB59_9
    lea	edx, [esi + 16]
    mov	ecx, esp
    push	edi
    call	_lshift
    add	esp, 4
    mov	eax, dword [esi + 4]
    mov	ecx, dword [esp + 4]
    cmp	eax, ecx
    jne	LBB59_14
    mov	ecx, dword [esp + 12]
    mov	edx, eax
align 16, db 0x90
LBB59_7:
    sub	edx, 1
    jb	LBB59_20
    mov	ebx, dword [esi + 12]
    mov	ebx, dword [ebx + 4*eax - 4]
    mov	ebp, dword [ecx + 4*eax - 4]
    cmp	ebx, ebp
    mov	eax, edx
    je	LBB59_7
    jmp	LBB59_13
LBB59_9:
    mov	eax, edi
    neg	eax
    mov	ecx, esp
    mov	edx, esi
    push	eax
    call	_lshift
    add	esp, 4
    mov	eax, dword [esp + 4]
    mov	ecx, dword [esi + 20]
    cmp	eax, ecx
    jne	LBB59_14
    mov	ecx, dword [esp + 12]
    mov	edx, eax
align 16, db 0x90
LBB59_11:
    sub	edx, 1
    jb	LBB59_20
    mov	ebx, dword [ecx + 4*eax - 4]
    mov	ebp, dword [esi + 28]
    mov	ebp, dword [ebp + 4*eax - 4]
    cmp	ebx, ebp
    mov	eax, edx
    je	LBB59_11
LBB59_13:
    xor	esi, esi
    cmp	ebp, ebx
    jmp	LBB59_15
LBB59_14:
    xor	esi, esi
    cmp	ecx, eax
LBB59_15:
    adc	esi, -1
    or	esi, 1
    jmp	LBB59_16
LBB59_20:
    xor	esi, esi
LBB59_16:
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB59_18
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB59_18:
    sar	esi, 31
    add	esi, edi
    mov	eax, esi
    add	esp, 16
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
; -- End function

global _mpf_set_str
align 16, db 0x90
_mpf_set_str:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 76
    mov	eax, -1
    cmp	dword [esp + 104], 10
    jne	LBB60_108
    mov	dword [esp + 28], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 32], 0
    mov	dword [esp + 36], 0
    mov	dword [esp + 44], 0
    mov	dword [esp + 40], 0
    mov	dword [esp + 48], 0
    mov	dword [esp + 52], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB60_109
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB60_109
    mov	esi, dword [esp + 100]
    mov	dword [esp + 52], eax
    mov	dword [esp + 40], 2
    mov	dword [eax], 1
    mov	eax, dword [esp + 52]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 52]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esp + 44], eax
    mov	dword [esp + 48], 1
    movzx	eax, byte [esi]
    cmp	eax, 45
    je	LBB60_5
    mov	byte [esp + 19], 1
    cmp	eax, 43
    jne	LBB60_6
LBB60_5:
    inc	esi
    cmp	al, 45
    setne	byte [esp + 19]
LBB60_6:
    xor	ebx, ebx
    xor	eax, eax
    mov	dword [esp + 56], 0
LBB60_7:
    inc	esi
    mov	ecx, ebx
    xor	cl, 1
    mov	byte [esp + 20], cl
    jmp	LBB60_8
align 16, db 0x90
LBB60_31:
    inc	esi
    mov	eax, 1
    mov	ebx, ebp
LBB60_8:
    movzx	ecx, byte [esi - 1]
    movzx	edi, cl
    mov	dl, 1
    cmp	edi, 68
    jg	LBB60_11
    test	edi, edi
    je	LBB60_17
    cmp	edi, 64
    jne	LBB60_13
    jmp	LBB60_17
align 16, db 0x90
LBB60_11:
    cmp	edi, 69
    je	LBB60_17
    cmp	edi, 101
    je	LBB60_17
LBB60_13:
    cmp	cl, 46
    sete	dl
    test	byte [esp + 20], dl
    jne	LBB60_14
    mov	edx, ecx
    add	dl, -58
    cmp	dl, -10
    jb	LBB60_16
    test	bl, 1
    je	LBB60_23
    mov	eax, dword [esp + 56]
    cmp	eax, 2147483647
    je	LBB60_21
    inc	eax
    mov	dword [esp + 56], eax
LBB60_23:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB60_109
    mov	ebp, ebx
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB60_109
    mov	ebx, eax
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], 10
    mov	dword [eax + 4], 0
    mov	dword [esp + 4], 1
    mov	dword [esp + 8], 1
    mov	eax, esp
    push	eax
    lea	eax, [esp + 28]
    push	eax
    push	eax
    call	_mpz_mul
    add	esp, 12
    push	8
    push	ebx
    call	dword [_freefn]
    add	esp, 8
    movsx	edi, byte [esi - 1]
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB60_109
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB60_109
    xor	ebx, ebx
    add	edi, -48
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], edi
    mov	eax, dword [esp + 12]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 12]
    setne	bl
    cmp	dword [eax + 4], 0
    mov	eax, ebx
    je	LBB60_29
    mov	eax, 2
LBB60_29:
    mov	dword [esp + 4], eax
    mov	dword [esp + 8], ebx
    lea	ecx, [esp + 24]
    mov	edx, ecx
    push	ebx
    lea	eax, [esp + 4]
    push	eax
    call	_signedadd
    add	esp, 8
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB60_31
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
    jmp	LBB60_31
LBB60_14:
    mov	bl, 1
    jmp	LBB60_7
LBB60_21:
    mov	eax, 1
LBB60_16:
    xor	edx, edx
LBB60_17:
    test	dl, dl
    je	LBB60_18
    xor	ebx, ebx
    test	cl, cl
    je	LBB60_33
    movzx	ecx, byte [esi]
    cmp	ecx, 43
    je	LBB60_37
    cmp	ecx, 45
    jne	LBB60_36
LBB60_37:
    inc	esi
    xor	edx, edx
    cmp	cl, 45
    sete	dl
    mov	dword [esp + 20], edx
    jmp	LBB60_38
LBB60_18:
    xor	edx, edx
    mov	cl, 1
    xor	ebx, ebx
    jmp	LBB60_49
LBB60_33:
    xor	ecx, ecx
    xor	edx, edx
    jmp	LBB60_49
LBB60_36:
    mov	dword [esp + 20], 0
LBB60_38:
    movzx	edx, byte [esi]
    test	dl, dl
    sete	cl
    je	LBB60_48
    sete	cl
    movzx	edi, cl
    inc	esi
    xor	ebx, ebx
align 16, db 0x90
LBB60_40:
    mov	ebp, 1
    cmp	dl, 48
    jl	LBB60_47
    cmp	ebx, 214748364
    ja	LBB60_47
    cmp	dl, 57
    jg	LBB60_47
    lea	ecx, [ebx + 4*ebx]
    add	ecx, ecx
    add	dl, -48
    movsx	ebx, dl
    add	ebx, ecx
    js	LBB60_45
    mov	ebp, edi
LBB60_45:
    movzx	edx, byte [esi]
    test	dl, dl
    je	LBB60_47
    inc	esi
    test	ebp, ebp
    mov	edi, ebp
    je	LBB60_40
LBB60_47:
    test	ebp, ebp
    setne	cl
LBB60_48:
    mov	edx, dword [esp + 20]
LBB60_49:
    test	eax, eax
    sete	al
    or	al, cl
    mov	byte [esp + 20], al
    jne	LBB60_103
    cmp	byte [esp + 19], 0
    jne	LBB60_52
    neg	dword [esp + 32]
LBB60_52:
    xor	eax, eax
    mov	ecx, ebx
    neg	ecx
    sbb	eax, eax
    test	edx, edx
    je	LBB60_54
    mov	ebx, ecx
    mov	edx, eax
LBB60_54:
    sub	ebx, dword [esp + 56]
    sbb	edx, 0
    js	LBB60_62
    mov	dword [esp + 64], 0
    mov	dword [esp + 60], 0
    mov	dword [esp + 68], 0
    mov	dword [esp + 72], 0
    cmp	ebx, 2147483633
    sbb	edx, 0
    jae	LBB60_109
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB60_109
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB60_109
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], 10
    mov	eax, dword [esp + 12]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 12]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esp + 4], eax
    mov	dword [esp + 8], 1
    lea	esi, [esp + 60]
    push	ebx
    lea	eax, [esp + 4]
    push	eax
    push	esi
    call	_mpz_pow_ui
    add	esp, 12
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB60_60
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB60_60:
    push	esi
    lea	eax, [esp + 28]
    push	eax
    push	eax
    call	_mpz_mul
    add	esp, 12
    mov	eax, dword [esp + 72]
    test	eax, eax
    mov	edi, dword [esp + 96]
    je	LBB60_68
    mov	ecx, dword [esp + 60]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
    jmp	LBB60_68
LBB60_62:
    xor	eax, eax
    neg	ebx
    sbb	eax, edx
    cmp	ebx, 2147483633
    sbb	eax, 0
    jae	LBB60_109
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB60_109
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB60_109
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], 10
    mov	eax, dword [esp + 12]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 12]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esp + 4], eax
    mov	dword [esp + 8], 1
    push	ebx
    lea	eax, [esp + 4]
    push	eax
    lea	eax, [esp + 48]
    push	eax
    call	_mpz_pow_ui
    add	esp, 12
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB60_67
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB60_67:
    mov	edi, dword [esp + 96]
LBB60_68:
    lea	esi, [esp + 24]
    push	esi
    call	_mpq_canonicalize
    add	esp, 4
    cmp	esi, edi
    je	LBB60_85
    mov	esi, dword [esp + 28]
    mov	eax, dword [edi]
    cmp	eax, esi
    jae	LBB60_81
    cmp	esi, 67108864
    jae	LBB60_109
    cmp	eax, 33554432
    setb	cl
    mov	edx, eax
    shl	edx, cl
    cmp	esi, edx
    ja	LBB60_73
    mov	esi, edx
LBB60_73:
    cmp	esi, 3
    jae	LBB60_75
    mov	esi, 2
LBB60_75:
    mov	ecx, dword [edi + 12]
    test	ecx, ecx
    je	LBB60_77
    lea	edx, [4*esi]
    shl	eax, 2
    push	edx
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB60_79
LBB60_77:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB60_109
    lea	ecx, [4*esi]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB60_109
LBB60_79:
    test	eax, eax
    je	LBB60_109
    mov	dword [edi + 12], eax
    mov	dword [edi], esi
LBB60_81:
    mov	ecx, dword [esp + 28]
    test	ecx, ecx
    je	LBB60_84
    xor	eax, eax
align 16, db 0x90
LBB60_83:
    mov	ecx, dword [esp + 36]
    mov	ecx, dword [ecx + 4*eax]
    mov	edx, dword [edi + 12]
    mov	dword [edx + 4*eax], ecx
    inc	eax
    mov	ecx, dword [esp + 28]
    cmp	eax, ecx
    jb	LBB60_83
LBB60_84:
    mov	dword [edi + 4], ecx
    mov	eax, dword [esp + 32]
    mov	dword [edi + 8], eax
LBB60_85:
    lea	eax, [esp + 24]
    cmp	eax, edi
    je	LBB60_102
    mov	esi, dword [esp + 44]
    mov	eax, dword [edi + 16]
    cmp	eax, esi
    jae	LBB60_98
    cmp	esi, 67108864
    jae	LBB60_109
    cmp	eax, 33554432
    setb	cl
    mov	edx, eax
    shl	edx, cl
    cmp	esi, edx
    ja	LBB60_90
    mov	esi, edx
LBB60_90:
    cmp	esi, 3
    jae	LBB60_92
    mov	esi, 2
LBB60_92:
    mov	ecx, dword [edi + 28]
    test	ecx, ecx
    je	LBB60_94
    lea	edx, [4*esi]
    shl	eax, 2
    push	edx
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB60_96
LBB60_94:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB60_109
    lea	ecx, [4*esi]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB60_109
LBB60_96:
    test	eax, eax
    je	LBB60_109
    mov	dword [edi + 28], eax
    mov	dword [edi + 16], esi
LBB60_98:
    mov	ecx, dword [esp + 44]
    test	ecx, ecx
    je	LBB60_101
    xor	eax, eax
align 16, db 0x90
LBB60_100:
    mov	ecx, dword [esp + 52]
    mov	ecx, dword [ecx + 4*eax]
    mov	edx, dword [edi + 28]
    mov	dword [edx + 4*eax], ecx
    inc	eax
    mov	ecx, dword [esp + 44]
    cmp	eax, ecx
    jb	LBB60_100
LBB60_101:
    mov	dword [edi + 20], ecx
    mov	eax, dword [esp + 48]
    mov	dword [edi + 24], eax
LBB60_102:
    mov	ecx, edi
    call	_quant
LBB60_103:
    mov	eax, dword [esp + 36]
    test	eax, eax
    je	LBB60_105
    mov	ecx, dword [esp + 24]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB60_105:
    mov	dword [esp + 28], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 32], 0
    mov	dword [esp + 36], 0
    mov	eax, dword [esp + 52]
    test	eax, eax
    je	LBB60_107
    mov	ecx, dword [esp + 40]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB60_107:
    movzx	eax, byte [esp + 20]
    neg	eax
LBB60_108:
    add	esp, 76
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB60_109:
    ud2
; -- End function

global _mpf_get_str
align 16, db 0x90
_mpf_get_str:
    push	ebp
    push	ebx
    push	edi
    push	esi
    sub	esp, 92
    xor	ebp, ebp
    cmp	dword [esp + 120], 10
    jne	LBB61_115
    mov	ebx, dword [esp + 128]
    mov	esi, dword [esp + 116]
    mov	ebp, dword [esp + 112]
    cmp	dword [ebx + 4], 0
    je	LBB61_43
    mov	eax, dword [esp + 124]
    test	eax, eax
    jne	LBB61_4
    mov	esi, dword [ebx + 32]
    mov	eax, esi
    shr	eax, 5
    mov	ecx, 175921861
    mul	ecx
    shr	edx, 7
    imul	edi, edx, 30103
    imul	eax, edx, 100000
    sub	esi, eax
    imul	eax, esi, 30103
    shr	eax, 5
    mul	ecx
    shr	edx, 7
    lea	eax, [edi + edx + 1]
LBB61_4:
    mov	dword [esp + 20], eax
    cmp	eax, 2147483633
    jae	LBB61_117
    mov	dword [esp + 44], 0
    mov	dword [esp + 40], 0
    mov	dword [esp + 48], 0
    mov	dword [esp + 52], 0
    mov	dword [esp + 28], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 32], 0
    mov	dword [esp + 36], 0
    mov	dword [esp + 60], 0
    mov	dword [esp + 56], 0
    mov	dword [esp + 64], 0
    mov	dword [esp + 68], 0
    mov	dword [esp + 80], 0
    mov	dword [esp + 76], 0
    mov	dword [esp + 84], 0
    mov	dword [esp + 88], 0
    lea	eax, [esp + 40]
    push	ebx
    push	eax
    call	_mpz_set
    add	esp, 8
    mov	dword [esp + 48], 1
    lea	eax, [ebx + 16]
    lea	ecx, [esp + 24]
    push	eax
    push	ecx
    call	_mpz_set
    add	esp, 8
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	esi, dword [esp + 44]
    test	esi, esi
    je	LBB61_12
    cmp	esi, 67108864
    jae	LBB61_117
    cmp	esi, 3
    jae	LBB61_9
    mov	esi, 2
LBB61_9:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB61_117
    lea	ecx, [4*esi]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB61_117
    mov	dword [esp + 12], eax
    mov	dword [esp], esi
LBB61_12:
    mov	edx, dword [esp + 44]
    test	edx, edx
    je	LBB61_15
    xor	eax, eax
    mov	ecx, dword [esp + 12]
align 16, db 0x90
LBB61_14:
    mov	edx, dword [esp + 52]
    mov	edx, dword [edx + 4*eax]
    mov	dword [ecx + 4*eax], edx
    inc	eax
    mov	edx, dword [esp + 44]
    cmp	eax, edx
    jb	LBB61_14
LBB61_15:
    mov	dword [esp + 4], edx
    mov	eax, dword [esp + 48]
    mov	dword [esp + 8], eax
    xor	ebp, ebp
    mov	edi, esp
align 16, db 0x90
LBB61_16:
    mov	ecx, edi
    mov	edx, edi
    push	10
    call	_small_div
    add	esp, 4
    inc	ebp
    cmp	dword [esp + 4], 0
    jne	LBB61_16
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB61_19
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB61_19:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	esi, dword [esp + 28]
    test	esi, esi
    lea	edi, [esp + 40]
    je	LBB61_26
    cmp	esi, 67108864
    jae	LBB61_117
    cmp	esi, 3
    jae	LBB61_23
    mov	esi, 2
LBB61_23:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB61_117
    lea	ecx, [4*esi]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB61_117
    mov	dword [esp + 12], eax
    mov	dword [esp], esi
LBB61_26:
    mov	edx, dword [esp + 28]
    test	edx, edx
    je	LBB61_29
    xor	eax, eax
    mov	ecx, dword [esp + 12]
align 16, db 0x90
LBB61_28:
    mov	edx, dword [esp + 36]
    mov	edx, dword [edx + 4*eax]
    mov	dword [ecx + 4*eax], edx
    inc	eax
    mov	edx, dword [esp + 28]
    cmp	eax, edx
    jb	LBB61_28
LBB61_29:
    lea	esi, [ebp + 1]
    mov	dword [esp + 4], edx
    mov	eax, dword [esp + 32]
    mov	dword [esp + 8], eax
    neg	ebp
    mov	ebx, esp
align 16, db 0x90
LBB61_30:
    mov	ecx, ebx
    mov	edx, ebx
    push	10
    call	_small_div
    add	esp, 4
    dec	esi
    inc	ebp
    cmp	dword [esp + 4], 0
    jne	LBB61_30
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB61_33
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB61_33:
    mov	ebx, ebp
    neg	ebx
    js	LBB61_47
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB61_117
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB61_117
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], 10
    mov	eax, dword [esp + 12]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 12]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esp + 4], eax
    mov	dword [esp + 8], 1
    lea	ebp, [esp + 56]
    push	ebx
    lea	eax, [esp + 4]
    push	eax
    push	ebp
    call	_mpz_pow_ui
    add	esp, 12
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB61_38
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB61_38:
    lea	eax, [esp + 24]
    push	eax
    push	ebp
    push	ebp
    call	_mpz_mul
    add	esp, 12
    mov	ebx, dword [esp + 48]
    cmp	ebx, dword [esp + 64]
    jne	LBB61_57
    mov	ecx, dword [esp + 44]
    mov	eax, dword [esp + 60]
    cmp	ecx, eax
    jne	LBB61_58
    mov	dword [esp + 16], ebx
    mov	edx, dword [esp + 52]
    mov	ebx, dword [esp + 68]
    mov	ebp, ecx
align 16, db 0x90
LBB61_41:
    sub	ebp, 1
    jb	LBB61_60
    mov	eax, dword [edx + 4*ecx - 4]
    mov	edi, dword [ebx + 4*ecx - 4]
    cmp	eax, edi
    mov	ecx, ebp
    je	LBB61_41
    jmp	LBB61_56
LBB61_43:
    test	ebp, ebp
    jne	LBB61_46
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB61_117
    push	1
    call	eax
    add	esp, 4
    mov	ebp, eax
    test	eax, eax
    je	LBB61_117
LBB61_46:
    mov	byte [ebp], 0
    mov	dword [esi], 0
    jmp	LBB61_115
LBB61_47:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB61_117
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB61_117
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], 10
    mov	eax, dword [esp + 12]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 12]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esp + 4], eax
    mov	dword [esp + 8], 1
    lea	ebx, [esp + 56]
    push	ebp
    lea	eax, [esp + 4]
    push	eax
    push	ebx
    call	_mpz_pow_ui
    add	esp, 12
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB61_51
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB61_51:
    push	edi
    push	ebx
    push	ebx
    call	_mpz_mul
    add	esp, 12
    mov	ebx, dword [esp + 64]
    cmp	ebx, dword [esp + 32]
    jne	LBB61_57
    mov	ecx, dword [esp + 60]
    mov	eax, dword [esp + 28]
    cmp	ecx, eax
    jne	LBB61_58
    mov	dword [esp + 16], ebx
    mov	edx, dword [esp + 68]
    mov	ebx, dword [esp + 36]
    mov	ebp, ecx
align 16, db 0x90
LBB61_54:
    sub	ebp, 1
    jb	LBB61_60
    mov	eax, dword [edx + 4*ecx - 4]
    mov	edi, dword [ebx + 4*ecx - 4]
    cmp	eax, edi
    mov	ecx, ebp
    je	LBB61_54
LBB61_56:
    xor	edx, edx
    cmp	edi, eax
    adc	edx, -1
    or	edx, 1
    jmp	LBB61_61
LBB61_57:
    setg	al
    movzx	eax, al
    lea	edx, [eax + eax - 1]
    jmp	LBB61_63
LBB61_58:
    xor	edx, edx
    cmp	eax, ecx
    adc	edx, -1
    or	edx, 1
    jmp	LBB61_62
LBB61_60:
    xor	edx, edx
LBB61_61:
    lea	edi, [esp + 40]
    mov	ebx, dword [esp + 16]
LBB61_62:
    imul	edx, ebx
LBB61_63:
    mov	eax, dword [esp + 20]
    sar	edx, 31
    lea	ebp, [edx + esi]
    neg	ebp
    mov	ebx, ebp
    sar	ebx, 31
    add	ebp, eax
    adc	ebx, 0
    mov	eax, ebx
    sar	eax, 31
    mov	ecx, ebx
    xor	ecx, eax
    xor	ebp, eax
    sub	ebp, eax
    sbb	ecx, eax
    cmp	ebp, 2147483633
    sbb	ecx, 0
    jae	LBB61_117
    mov	dword [esp + 16], edx
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB61_117
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB61_117
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], 10
    mov	eax, dword [esp + 12]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 12]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esp + 4], eax
    mov	dword [esp + 8], 1
    lea	eax, [esp + 56]
    push	ebp
    mov	ebp, eax
    lea	eax, [esp + 4]
    push	eax
    push	ebp
    call	_mpz_pow_ui
    add	esp, 12
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB61_68
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB61_68:
    test	ebx, ebx
    js	LBB61_70
    push	ebp
    push	edi
    push	edi
    call	_mpz_mul
    add	esp, 12
    lea	ebx, [esp + 24]
    jmp	LBB61_71
LBB61_70:
    push	ebp
    lea	ebx, [esp + 28]
    push	ebx
    push	ebx
    call	_mpz_mul
    add	esp, 12
LBB61_71:
    lea	ecx, [esp + 56]
    lea	ebp, [esp + 76]
    mov	edx, ebp
    push	ebx
    push	edi
    call	_divrem
    add	esp, 8
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB61_117
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB61_117
    mov	ebx, eax
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], 2
    mov	dword [eax + 4], 0
    mov	dword [esp + 4], 1
    mov	dword [esp + 8], 1
    mov	eax, esp
    push	eax
    push	ebp
    push	ebp
    call	_mpz_mul
    add	esp, 12
    push	8
    push	ebx
    call	dword [_freefn]
    add	esp, 8
    mov	ebx, dword [esp + 84]
    cmp	ebx, dword [esp + 32]
    jne	LBB61_79
    mov	ecx, dword [esp + 80]
    mov	eax, dword [esp + 28]
    cmp	ecx, eax
    jne	LBB61_80
    mov	dword [esp + 72], ebx
    mov	edx, dword [esp + 88]
    mov	ebx, dword [esp + 36]
    mov	ebp, ecx
align 16, db 0x90
LBB61_76:
    sub	ebp, 1
    jb	LBB61_81
    mov	eax, dword [edx + 4*ecx - 4]
    mov	edi, dword [ebx + 4*ecx - 4]
    cmp	eax, edi
    mov	ecx, ebp
    je	LBB61_76
    xor	edx, edx
    cmp	edi, eax
    adc	edx, -1
    or	edx, 1
    jmp	LBB61_82
LBB61_79:
    setg	al
    mov	ebp, dword [esp + 112]
    mov	edi, esp
    test	al, al
    jne	LBB61_84
    jmp	LBB61_88
LBB61_80:
    xor	edx, edx
    cmp	eax, ecx
    adc	edx, -1
    or	edx, 1
    mov	ebp, dword [esp + 112]
    mov	edi, esp
    jmp	LBB61_83
LBB61_81:
    xor	edx, edx
LBB61_82:
    mov	ebp, dword [esp + 112]
    mov	edi, esp
    mov	ebx, dword [esp + 72]
LBB61_83:
    imul	edx, ebx
    test	edx, edx
    setns	al
    test	al, al
    je	LBB61_88
LBB61_84:
    mov	dword [esp + 4], 0
    mov	dword [esp], 0
    mov	dword [esp + 8], 0
    mov	dword [esp + 12], 0
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB61_117
    push	8
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB61_117
    mov	dword [esp + 12], eax
    mov	dword [esp], 2
    mov	dword [eax], 1
    mov	eax, dword [esp + 12]
    mov	dword [eax + 4], 0
    mov	eax, dword [esp + 12]
    cmp	dword [eax + 4], 1
    mov	eax, 2
    sbb	eax, 0
    mov	dword [esp + 4], eax
    mov	dword [esp + 8], 1
    lea	ecx, [esp + 56]
    mov	edx, ecx
    push	1
    push	edi
    call	_signedadd
    add	esp, 8
    mov	eax, dword [esp + 12]
    test	eax, eax
    je	LBB61_88
    mov	ecx, dword [esp]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB61_88:
    mov	ebx, -1
    lea	eax, [esp + 56]
    push	eax
    push	10
    push	0
    call	_mpz_get_str
    add	esp, 12
    mov	edi, eax
align 16, db 0x90
LBB61_89:
    cmp	byte [edi + ebx + 1], 0
    lea	ebx, [ebx + 1]
    jne	LBB61_89
    xor	edx, edx
    mov	eax, dword [esp + 20]
    cmp	ebx, eax
    seta	byte [esp + 72]
    jb	LBB61_92
    mov	ebx, eax
LBB61_92:
    cmp	ebx, 2
    jb	LBB61_96
align 16, db 0x90
LBB61_93:
    cmp	byte [edi + ebx - 1], 48
    jne	LBB61_96
    dec	ebx
    cmp	ebx, 1
    ja	LBB61_93
    mov	ebx, 1
LBB61_96:
    test	ebp, ebp
    jne	LBB61_99
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB61_117
    lea	ecx, [ebx + 2]
    cmp	ecx, 1
    mov	ecx, ebx
    adc	ecx, 2
    push	ecx
    call	eax
    add	esp, 4
    mov	ebp, eax
    test	eax, eax
    mov	edx, 0
    je	LBB61_117
LBB61_99:
    xor	eax, eax
    mov	ecx, dword [esp + 128]
    cmp	dword [ecx + 8], 0
    jns	LBB61_101
    mov	byte [ebp], 45
    mov	eax, 1
LBB61_101:
    movzx	ecx, byte [esp + 72]
    mov	dl, cl
    mov	dword [esp + 20], edx
    test	ebx, ebx
    je	LBB61_104
    mov	ecx, edi
align 16, db 0x90
LBB61_103:
    movzx	edx, byte [ecx]
    mov	byte [ebp + eax], dl
    inc	eax
    inc	ecx
    dec	ebx
    jne	LBB61_103
LBB61_104:
    mov	byte [ebp + eax], 0
    mov	ecx, dword [esp + 16]
    add	ecx, dword [esp + 20]
    add	ecx, esi
    mov	eax, dword [esp + 116]
    mov	dword [eax], ecx
    mov	ecx, dword [esp + 60]
    test	ecx, ecx
    je	LBB61_116
    mov	edx, dword [esp + 68]
    lea	eax, [ecx - 1]
    shl	eax, 5
    bsr	ecx, dword [edx + 4*ecx - 4]
    xor	ecx, 31
    sub	eax, ecx
    add	eax, 32
    mov	ecx, -1431655765
    mul	ecx
    shr	edx, 1
    add	edx, 4
    test	edi, edi
    je	LBB61_107
LBB61_106:
    push	edx
    push	edi
    call	dword [_freefn]
    add	esp, 8
LBB61_107:
    mov	eax, dword [esp + 52]
    test	eax, eax
    je	LBB61_109
    mov	ecx, dword [esp + 40]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB61_109:
    mov	dword [esp + 44], 0
    mov	dword [esp + 40], 0
    mov	dword [esp + 48], 0
    mov	dword [esp + 52], 0
    mov	eax, dword [esp + 36]
    test	eax, eax
    je	LBB61_111
    mov	ecx, dword [esp + 24]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB61_111:
    mov	dword [esp + 28], 0
    mov	dword [esp + 24], 0
    mov	dword [esp + 32], 0
    mov	dword [esp + 36], 0
    mov	eax, dword [esp + 68]
    test	eax, eax
    je	LBB61_113
    mov	ecx, dword [esp + 56]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB61_113:
    mov	dword [esp + 60], 0
    mov	dword [esp + 56], 0
    mov	dword [esp + 64], 0
    mov	dword [esp + 68], 0
    mov	eax, dword [esp + 88]
    test	eax, eax
    je	LBB61_115
    mov	ecx, dword [esp + 76]
    shl	ecx, 2
    push	ecx
    push	eax
    call	dword [_freefn]
    add	esp, 8
LBB61_115:
    mov	eax, ebp
    add	esp, 92
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB61_116:
    mov	edx, 4
    test	edi, edi
    jne	LBB61_106
    jmp	LBB61_107
LBB61_117:
    ud2
; -- End function
align 16, db 0x90
_subabs:
    push	ebp
    push	ebx
    push	edi
    push	esi
    push	eax
    mov	esi, ecx
    mov	dword [esp], edx
    mov	ebx, dword [edx + 4]
    mov	eax, dword [ecx]
    cmp	eax, ebx
    jae	LBB62_12
    cmp	ebx, 67108864
    jae	LBB62_25
    cmp	eax, 33554432
    setb	cl
    mov	edx, eax
    shl	edx, cl
    cmp	ebx, edx
    mov	ebp, ebx
    ja	LBB62_4
    mov	ebp, edx
LBB62_4:
    cmp	ebp, 3
    jae	LBB62_6
    mov	ebp, 2
LBB62_6:
    mov	ecx, dword [esi + 12]
    test	ecx, ecx
    je	LBB62_8
    lea	edx, [4*ebp]
    shl	eax, 2
    push	edx
    push	eax
    push	ecx
    call	dword [_resizefn]
    add	esp, 12
    jmp	LBB62_10
LBB62_8:
    mov	eax, dword [_allocfn]
    test	eax, eax
    je	LBB62_25
    lea	ecx, [4*ebp]
    cmp	ecx, 1
    adc	ecx, 0
    push	ecx
    call	eax
    add	esp, 4
    test	eax, eax
    je	LBB62_25
LBB62_10:
    test	eax, eax
    je	LBB62_25
    mov	dword [esi + 12], eax
    mov	dword [esi], ebp
LBB62_12:
    test	ebx, ebx
    je	LBB62_17
    mov	eax, dword [esp + 24]
    xor	edx, edx
    xor	ebp, ebp
    xor	ecx, ecx
    jmp	LBB62_14
align 16, db 0x90
LBB62_16:
    add	edx, edi
    mov	edi, dword [esp]
    mov	edi, dword [edi + 12]
    mov	edi, dword [edi + 4*ecx]
    adc	ebp, 0
    sub	edi, edx
    mov	edx, dword [esi + 12]
    mov	dword [edx + 4*ecx], edi
    mov	edx, 0
    sbb	edx, ebp
    setb	dl
    movzx	edx, dl
    inc	ecx
    cmp	ebx, ecx
    mov	ebp, 0
    je	LBB62_17
LBB62_14:
    cmp	ecx, dword [eax + 4]
    mov	edi, 0
    jae	LBB62_16
    mov	edi, dword [eax + 12]
    mov	edi, dword [edi + 4*ecx]
    jmp	LBB62_16
LBB62_17:
    mov	dword [esi + 4], ebx
    mov	dword [esi + 8], 1
    test	ebx, ebx
    je	LBB62_23
    mov	eax, dword [esi + 12]
    cmp	dword [eax + 4*ebx - 4], 0
    jne	LBB62_24
    dec	ebx
align 16, db 0x90
LBB62_21:
    mov	ecx, ebx
    mov	dword [esi + 4], ebx
    sub	ebx, 1
    jb	LBB62_23
    cmp	dword [eax + 4*ecx - 4], 0
    je	LBB62_21
    test	ecx, ecx
    jne	LBB62_24
LBB62_23:
    mov	dword [esi + 8], 0
LBB62_24:
    add	esp, 4
    pop	esi
    pop	edi
    pop	ebx
    pop	ebp
    ret
LBB62_25:
    ud2
; -- End function

section .bss bss align=4
alignb 4
_allocfn: resb 4
alignb 4
_resizefn: resb 4
alignb 4
_freefn: resb 4
