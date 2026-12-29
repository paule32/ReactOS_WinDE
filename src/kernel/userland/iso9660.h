#ifndef REDE_ISO9660_H
#define REDE_ISO9660_H
#include "process.h"
#define ISO_BLOCK 2048u
#define ISO_BATCH295 16u /* 32 KiB maximum ATAPI packet payload */
/* Sector callback returns 0 on success. All operations serialized. */
typedef int (*iso_sector55)(void *, ul32, void *);
typedef struct
{
    ul32 lba, size, stamp; /* FAT-format local wall-clock date/time, or zero */
    ul8 flags;
} iso_node55;
typedef struct
{
    void *ctx;
    iso_sector55 read;
    ul32 blocks, capacity, cached_lba;
    iso_node55 root;
    ul8 mounted, cache_valid, joliet, rock, skip;
    ul8 buf[ISO_BLOCK], susp[2 * ISO_BLOCK];
    int (*read_batch295)(void *,ul32,void *,ul32); /* optional fixed-media driver */
} iso_fs55;
int iso_mount_capacity55(iso_fs55 *, void *, iso_sector55, ul32);
int iso_mount55(iso_fs55 *, void *, iso_sector55);
int iso_lookup55(iso_fs55 *, const char *, iso_node55 *);
/* Cursor is a byte offset within directory; 1 entry, 0 end, -1 error. */
int iso_next55(iso_fs55 *, const iso_node55 *, ul32 *, iso_node55 *, char name[256]);
int iso_read55(iso_fs55 *, const iso_node55 *, ul32, void *, ul32);
int iso_image55(void *, const char *, const ul_backend *, ul8 **, ul32 *);
int iso_image_progress357(void *, const char *, const ul_backend *, ul8 **, ul32 *, void (*)(void));
#endif
