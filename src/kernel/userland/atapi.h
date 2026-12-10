#ifndef REDE_ATAPI55_H
#define REDE_ATAPI55_H
#include "iso9660.h"
/* Serialized legacy IDE PIO, read-only CD-ROM. No DMA or AHCI. */
typedef struct
{
    ul16 io, ctrl;
    ul8 slave, packet_size;
    ul32 blocks;
} atapi55;
int atapi_probe55(atapi55 *);
int atapi_read55(void *, ul32, void *);
#endif
