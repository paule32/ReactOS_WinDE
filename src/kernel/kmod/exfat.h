#ifndef REDE_EXFAT77_H
#define REDE_EXFAT77_H
#include <stdint.h>
typedef int (*exfat_read77)(void *, uint32_t, void *);
typedef struct
{
    void *ctx;
    exfat_read77 read;
    uint32_t sectors, fat, heap, clusters, root, spc;
} exfat77;
int exfat_mount77(exfat77 *, void *, exfat_read77, uint32_t);
int exfat_cluster77(const exfat77 *, uint32_t, uint32_t, uint8_t *);
#endif
