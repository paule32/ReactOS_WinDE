#ifndef REDE_DISK_CACHE291_H
#define REDE_DISK_CACHE291_H
#include "../../native/native.h"
/* All callers are serialized by the supervisor. Clean pages only: no write-back.
 * Device identity is separate from LBA, including the sector size/domain. */
enum { DC291_ATA_MASTER=1, DC291_ATA_SLAVE=2, DC291_BOOT_ISO=3 };
typedef struct {
    void *ctx;
    void *(*alloc)(void *, u32);
    void (*release)(void *, void *);
    u32 (*page_alloc)(void *);
    void (*page_free)(void *, u32);
    void *(*phys)(void *, u32);
    const u32 *free_pages;
} dc291_ops;
typedef struct {
    u32 limit_pages, resident_pages, peak_pages, hits, misses, evictions,
        invalidated, pressure_reclaims, bypasses;
} dc291_stats;
/* max_pages must be a power of two, at least four, at most 4096. */
int dc291_start(const dc291_ops *, u32 max_pages, u32 reserve_pages);
void dc291_stop(void);
/* Returns 1 only if the complete request is cached. A miss never changes out. */
int dc291_get(unsigned domain, u32 device, u32 lba, unsigned count, unsigned bytes, void *out);
/* Publish only after a fully successful physical read. */
void dc291_put(unsigned domain, u32 device, u32 lba, unsigned count, unsigned bytes, const void *in);
void dc291_invalidate(unsigned domain, u32 device, u32 lba, unsigned count, unsigned bytes);
void dc291_forget(unsigned domain, u32 device);
/* Callback for the independently linked native ATA writer. */
void dc291_native_invalidate(void *,u32);
/* Release clean data pages under pressure; metadata stays until stop. */
void dc291_pressure(void);
dc291_stats dc291_snapshot(void);
static inline unsigned dc291_ata_domain(const ata_disk *d) { return d->slave ? DC291_ATA_SLAVE : DC291_ATA_MASTER; }
static inline u32 dc291_ata_device(const ata_disk *d) { return ((u32)d->io<<16)|d->ctrl; }
#endif
