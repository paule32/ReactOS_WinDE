#ifndef REDE_PANEL159_H
#define REDE_PANEL159_H
#include <stdint.h>
#define PANEL159_ABI 0x15902u
/* Kernel-owned drawing metadata only; model lives in the PE process. */
typedef struct
{
    uint32_t version, op, kind, slot, a, b;
    uint32_t mode, adapter, available, automatic, focus, help, selected;
    char fields[5][16], status[96];
    char lines[12][48];
} panel159_wire;
#endif
