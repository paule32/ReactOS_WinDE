#ifndef REDE_DOS21_386_H
#define REDE_DOS21_386_H
#include <stdint.h>

#define REDE_DOS21_EXEC UINT32_C(0x004b)
/* ReactOS DE extension: same termination path as AH=4Ch, full code in EDX. */
#define REDE_DOS21_EXIT32 UINT32_C(0x004c)
#define REDE_DOS21_CF UINT32_C(1)

/* Explicit IA-32 register block. flags is an output from the interrupt. */
typedef struct {
    uint32_t eax, ebx, ecx, edx, esi, edi, ebp, flags;
} REDE_DOS21_REGS;
#endif
