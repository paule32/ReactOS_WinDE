#include "pagefile.h"
extern int fat_dos_attr(fat32 *, const char *, u8, u8, u8 *);
/* Slots are volatile: only an in-RAM bitmap authorizes a page-in. The header
 * identifies our own backing file and its original cluster chain. */
#define PF_MAGIC 0x46504452u /* RDPF */
static ul32 map_hash(const ul32 *p, ul32 n)
{
    ul32 h = 2166136261u;
    for (ul32 i = 0; i < n; i++)
        for (unsigned j = 0; j < 4; j++)
            h = (h ^ (ul8)(p[i] >> (j * 8))) * 16777619u;
    return h;
}
void ul_pagefile_close144(ul_pagefile144 *p)
{
    if (!p)
        return;
    if (p->clusters)
        p->platform->release(p->platform->ctx, p->clusters);
    *p = (ul_pagefile144){0};
}
int ul_pagefile_open144(ul_pagefile144 *p, fat32 *fs, ul_platform43 *t, ul32 slots)
{
    fatfile f;
    u8 attr = 0;
    ul32 header[4], done = 0;
    int created = 0;
    if (!p || p->clusters || !fs || !fs->spc || !fs->write || !t || !t->alloc || !t->release ||
        slots < 2 || slots > PAGEFILE144_SLOTS)
        return 0;
    ul32 bytes = (slots + 1) * 4096, cb = fs->spc * 512, count = bytes / cb + (bytes % cb != 0);
    ul32 *map = t->alloc(t->ctx, count * sizeof(*map));
    if (!map)
        return 0;
    if (fat_open(fs, PAGEFILE144_NAME, &f))
    {
        ul32 free;
        if (fat_free_clusters(fs, &free) || free < count || free - count < 4 * 1024 * 1024 / cb ||
            fat_create(fs, PAGEFILE144_NAME, &f))
            goto fail;
        created = 1;
        if (fat_grow(&f, bytes))
            goto fail;
    }
    else if (f.size != bytes || fat_dos_attr(fs, PAGEFILE144_NAME, 0, 0, &attr) ||
             (attr & 7u) != 7u)
        goto fail;
    if (f.size != bytes || fat_chain_map144(&f, map, count))
        goto fail;
    ul32 hash = map_hash(map, count);
    if (created)
    {
        header[0] = PF_MAGIC;
        header[1] = 1;
        header[2] = slots;
        header[3] = hash;
        if (fat_seek(&f, 0) || fat_write(&f, header, sizeof header, &done) ||
            done != sizeof header || fat_dos_attr(fs, PAGEFILE144_NAME, 7, 0, &attr) ||
            (attr & 7u) != 7u)
            goto fail;
    }
    else if (fat_read(&f, header, sizeof header, &done) || done != sizeof header ||
             header[0] != PF_MAGIC || header[1] != 1 || header[2] != slots || header[3] != hash)
        goto fail;
    *p = (ul_pagefile144){fs, t, map, count, slots};
    return 1;
fail: /* Never delete a pre-existing, unrecognized file. */
    if (created && fs->write)
    {
        (void)fat_dos_attr(fs, PAGEFILE144_NAME, 0, 7, &attr);
        (void)fat_delete(fs, PAGEFILE144_NAME);
    }
    t->release(t->ctx, map);
    return 0;
}
static int pageio(ul_pagefile144 *p, ul32 slot, void *buffer, int wr)
{
    if (!p || !p->clusters || slot >= p->slots || !buffer || !p->fs || !p->fs->spc ||
        !p->fs->read || (wr && !p->fs->write))
        return 0;
    fat32 *f = p->fs;
    ul8 *b = buffer;
    ul32 sector = (slot + 1) * 8, lbas[8];
    for (unsigned i = 0; i < 8; i++, sector++)
    {
        ul32 idx = sector / f->spc;
        if (idx >= p->count)
            return 0;
        ul32 c = p->clusters[idx];
        if (c < 2 || c - 2 >= f->clusters)
            return 0;
        lbas[i] = f->data + (c - 2) * f->spc + sector % f->spc;
        if(lbas[i]>=f->total)return 0;
    }
    for(unsigned i=0;i<8;){
#if defined(REDE_KMOD91) && defined(REDE_FREESTANDING)
        if(wr ? f->write==ata_pio_write : f->read==ata_pio_read){
            unsigned take=1;
            while(i+take<8 && lbas[i+take]==lbas[i]+take)take++;
#ifdef REDE_DISKCACHE291
            if(ata_batch_uncached291(f->ctx,lbas[i],b,take,wr?ATA_COMMIT253:ATA_READ253))return 0;
#else
            if(ata_batch253(f->ctx,lbas[i],b,take,wr?ATA_COMMIT253:ATA_READ253))return 0;
#endif
            i+=take;b+=take*512u;continue;
        }
#endif
        sector_io read=f->read;
#ifdef REDE_DISKCACHE291
        /* Swapped-out pages must not consume physical RAM in the disk cache. */
        if(read==ata_pio_read)read=ata_read_uncached291;
#endif
        if(wr ? f->write(f->ctx,lbas[i],b) : read(f->ctx,lbas[i],b))return 0;
        i++;b+=512;
    }
    return 1;
}
int ul_pagefile_read144(void *p, ul32 slot, void *b)
{
    return pageio(p, slot, b, 0);
}
int ul_pagefile_write144(void *p, ul32 slot, const void *b)
{
    return pageio(p, slot, (void *)b, 1);
}
