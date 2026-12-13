#ifndef REDE_DMA115_H
#define REDE_DMA115_H
#include "platform.h"
#include "../../userland/shell32/net.h"
/* Stage-30 boot layout. Check both PMM maps, not just numerical ranges. */
#define DMA115_BITMAP_BASE 0x32000u
#define DMA115_OWNED_BASE 0x34000u
#define DMA115_LIMIT 0x10000000u
#define DMA115_BYTES 0x10000u
#include "arena_layout229.h"
#define DMA115_ARENA REDE_ARENA_BASE229
/* Flags are exposed in the disk diagnostic ABI. */
unsigned ul_dma_audit115(const rede_net70 *, const ul8 *, const ul8 *, const ul_platform43 *, ul32,
                         const ul_processes *, ul32, ul32 *);
#endif
