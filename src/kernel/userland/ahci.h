#ifndef REDE_AHCI56_H
#define REDE_AHCI56_H
#include "iso9660.h"
/* One polling slot, one physically contiguous 4 KiB DMA page. */
typedef struct
{
    volatile ul32 *port;
    ul8 *dma;
    ul32 pa, blocks;
    int failed;
} ahci56;
int ahci_packet56(ahci56 *, const ul8 *, void *, ul32);
int ahci_probe56(ahci56 *);
int ahci_read56(void *, ul32, void *);
int ahci_stop56(ahci56 *);
#endif
