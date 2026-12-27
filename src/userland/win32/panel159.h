#ifndef REDE_PANEL159_H
#define REDE_PANEL159_H
#include <stdint.h>
#define PANEL159_ABI 0x15902u
#define PANEL159_VOLUME_KIND 15u
#define DISPLAY359 23u
/* Kind 14 is the editor file picker, never a PE panel. */
static inline int panel159_valid_kind(unsigned kind)
{ return kind == 22u || kind == DISPLAY359 || kind == 24u || (kind >= 3u && kind <= 20u && kind != 14u); }
/* Kernel-owned drawing metadata only; model lives in the PE process. */
typedef struct
{
    uint32_t version, op, kind, slot, a, b;
    uint32_t mode, adapter, available, automatic, focus, help, selected;
    char fields[5][16], status[96];
    char lines[12][48];
} panel159_wire;
#endif
