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
void atapi_set_fence370(void (*fence)(void));
int atapi_probe55(atapi55 *);
int atapi_read55(void *, ul32, void *);
int atapi_read295(void *,ul32,void *,ul32);
typedef struct {ul32 reads,blocks,failed_reads;} atapi_stats295;
atapi_stats295 atapi_snapshot295(void);
#endif
