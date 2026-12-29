/* Keep the existing graphical/native module within its fixed load region.
 * The DOS text module and ATA host test use the extended PIO diagnostics. */
#define ATA_POLL_LIMIT 16000000u
#if defined(REDE_TEXTUI_MODULE) || (defined(REDE_ATA_HOST_TEST) && !defined(REDE_ATA_LEGACY_HOST291))
#include "native.h"
#ifdef REDE_DISKCACHE291
#include "../kernel/userland/disk_cache291.h"
#endif
/* Explicit primary/secondary, master/slave selection. Ring 0 only, serialized by caller. */
#ifdef REDE_ATA_HOST_TEST
/* Test only: inject task-file registers, data port and status transitions. */
extern void out8(u16, u8);
extern u8 in8(u16);
extern void out16(u16, u16);
extern u16 in16(u16);
#else
static void out8(u16 p, u8 v)
{
    __asm__ volatile("outb %0,%1" ::"a"(v), "Nd"(p));
}
static u8 in8(u16 p)
{
    u8 v;
    __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(p));
    return v;
}
static __attribute__((unused)) void out16(u16 p, u16 v)
{
    __asm__ volatile("outw %0,%1" ::"a"(v), "Nd"(p));
}
static u16 in16(u16 p)
{
    u16 v;
    __asm__ volatile("inw %1,%0" : "=a"(v) : "Nd"(p));
    return v;
}
#endif
static void delay(ata_disk *d)
{
    for (int i = 0; i < 4; i++)
        (void)in8(d->ctrl);
}
enum
{
    WAIT_DONE,
    WAIT_DATA,
    WAIT_SELECT
};
static ata_diagnostic diag;
static ata_stats295 stats295;
static void (*cursor_yield)(void);
static void (*ata_checkpoint)(int);
static void (*ata_fence)(void);
void ata_set_checkpoint370(void (*checkpoint)(int)) { ata_checkpoint = checkpoint; }
void ata_set_fence370(void (*fence)(void)) { ata_fence = fence; }
static void ata_enter370(void)
{
    if (ata_fence)
        ata_fence();
    if (ata_checkpoint)
        ata_checkpoint(0);
}
static void ata_wait370(u32 tries)
{
    if (ata_checkpoint && tries && !(tries & 127u))
        ata_checkpoint(1);
}
void ata_set_cursor_yield(void (*yield)(void))
{
    cursor_yield = yield;
}
static void yield_cursor_on_wait(u32 tries)
{
    /* Poll during device waits, including short waits. The callback may publish cursor
     * motion, but it never dispatches input or reenters the disk driver. */
    if (cursor_yield && !(tries & 127u))
        cursor_yield();
}
ata_stats295 ata_snapshot295(void){return stats295;}
const ata_diagnostic *ata_pio_diagnostic(void)
{
    return &diag;
}
static int ata_fail(ata_disk *d, u8 status, u8 reason)
{
    stats295.errors++;
    diag.status = status;
    diag.reason = reason;
    diag.error =
        (status != 0 && status != 255 && !(status & 128) && (status & 1)) ? in8(d->io + 1) : 0;
    return -1;
}
static void ata_begin(u8 cmd, u32 lba)
{
    diag = (ata_diagnostic){lba, cmd, 0, 0, 0, 0};
}
static int wait(ata_disk *d, int phase)
{
    u8 s = 0;
    diag.phase = (u8)phase;
    /* QEMU backed by a host file can keep BSY asserted during asynchronous
       writes/flushes. Allow a larger bounded budget for completion. Poll
       alternate status (no interrupt acknowledgement) until a terminal state. */
    /* A sleeping disk may spend much longer in BSY before DRQ. */
    for (u32 i = 0; i < ATA_POLL_LIMIT; i++)
    {
        ata_wait370(i);
        s = in8(d->ctrl);
        if (!s || s == 255)
        {
            if (phase == WAIT_SELECT && i < 32)
                continue;
            return ata_fail(d, s, 1);
        }
        yield_cursor_on_wait(i);
        if (s & 128)
        {
            continue;
        }
        if (s & 32)
            return ata_fail(d, s, 2);
        /* ERR belongs to the previous command during drive selection.
           A fresh command clears it. Never ignore ERR after issuing one. */
        if (phase != WAIT_SELECT && (s & 1))
            return ata_fail(d, s, 3);
        if (phase == WAIT_DATA ? (s & 8) : (!(s & 8) && (s & 64)))
        {
            /* Acknowledge only after the requested phase is reached. */
            s = in8(d->io + 7);
            if (!s || s == 255)
                return ata_fail(d, s, 1);
            if (s & 128)
                continue;
            if (s & 32)
                return ata_fail(d, s, 2);
            if (phase != WAIT_SELECT && (s & 1))
                return ata_fail(d, s, 3);
            if (phase == WAIT_DATA ? (s & 8) : (!(s & 8) && (s & 64)))
                return 0;
        }
    }
    return ata_fail(d, s, 4);
}
static int select_disk(ata_disk *d, u32 l)
{
    /* Do not change the selected device while a previous command is busy
       or still has a data phase. 0/ff may mean the old drive is absent. */
    u32 i;
    u8 s = 0;
    diag.phase = WAIT_SELECT;
    for (i = 0; i < ATA_POLL_LIMIT; i++)
    {
        ata_wait370(i);
        s = in8(d->ctrl);
        if (!s || s == 255 || !(s & 0x88))
            break;
        yield_cursor_on_wait(i);
    }
    if (i == ATA_POLL_LIMIT)
        return ata_fail(d, s, 4);
    out8(d->io + 6, (u8)(0xe0 | (d->slave ? 16 : 0) | (l >> 24)));
    delay(d);
    return wait(d, WAIT_SELECT);
}
/* Serialized driver. Use only a block size already enabled by the device.
   A probe of another disk invalidates this hint, including on failure. */
static struct { u16 io, ctrl; u8 slave, block; } multi253;
int ata_pio_identify(ata_disk *d)
{
    ata_enter370();
    u16 w[256];
#ifdef REDE_DISKCACHE291
    dc291_forget(dc291_ata_domain(d),dc291_ata_device(d));
#endif
    multi253.block = 0;
    ata_begin(0xec, 0);
    d->sectors = 0;
    out8(d->ctrl, 2);
    if (select_disk(d, 0))
        return -1;
    for (int i = 2; i <= 5; i++)
        out8(d->io + i, 0);
    out8(d->io + 7, 0xec);
    delay(d);
    if (wait(d, WAIT_DATA))
        return -1;
    for (int i = 0; i < 256; i++)
        w[i] = in16(d->io);
    delay(d);
    if (wait(d, WAIT_DONE))
        return -1;
    if (!(w[49] & 512))
        return ata_fail(d, 0, 5);
    d->sectors = (u32)w[60] | (u32)w[61] << 16;
    if (d->sectors > 0x10000000)
        d->sectors = 0x10000000;
    unsigned active = w[59] & 255;
    if (d->sectors && (w[59] & 256) && active >= 2 && active <= (w[47] & 255) &&
        !(active & (active - 1)))
    {
        multi253.io = d->io;
        multi253.ctrl = d->ctrl;
        multi253.slave = d->slave;
        multi253.block = active;
    }
    return d->sectors ? 0 : ata_fail(d, 0, 5);
}
static int flush_at(ata_disk *d, u32 lba)
{
    ata_begin(0xe7, lba);
    if (!d->sectors)
        return ata_fail(d, 0, 5);
    if (select_disk(d, 0))
        return -1;
    stats295.flushes++;
    out8(d->io + 7, 0xe7);
    delay(d);
    return wait(d, WAIT_DONE);
}
int ata_pio_flush(ata_disk *d)
{
    ata_enter370();
    int rc=flush_at(d,0);
#ifdef REDE_DISKCACHE291
    if(rc)dc291_forget(dc291_ata_domain(d),dc291_ata_device(d));
#endif
    return rc;
}
static int io_block_raw291(ata_disk *d, u32 l, void *buf, int wr, u32 sectors)
{
    u8 *p = buf;
    int multiple = sectors > 1 && multi253.block >= sectors && d->io == multi253.io &&
                   d->ctrl == multi253.ctrl && d->slave == multi253.slave;
    u8 cmd = multiple ? (wr ? 0xc5 : 0xc4) : (wr ? 0x30 : 0x20);
    ata_begin(cmd, l);
    if (!sectors || l >= d->sectors || sectors > d->sectors - l || (wr && !d->writable))
        return ata_fail(d, 0, 5);
    if (select_disk(d, l))
        return -1;
    out8(d->io + 2, (u8)sectors);
    out8(d->io + 3, (u8)l);
    out8(d->io + 4, (u8)(l >> 8));
    out8(d->io + 5, (u8)(l >> 16));
    if(wr){stats295.writes++;stats295.write_sectors+=sectors;}
    else{stats295.reads++;stats295.read_sectors+=sectors;}
    out8(d->io + 7, cmd);
    /* Ordinary READ/WRITE SECTORS uses a separate DRQ phase per sector.
       MULTIPLE transfers the entire enabled block in one DRQ phase. */
    u32 step = multiple ? sectors : 1;
    for (u32 left = sectors; left; left -= step)
    {
        delay(d);
        if (wait(d, WAIT_DATA))
            return -1;
#if defined(REDE_KMOD91) && defined(__i386__) && !defined(REDE_ATA_HOST_TEST)
        unsigned words = step * 256;
        if (wr)
            __asm__ volatile("cld; rep outsw" : "+S"(p), "+c"(words) : "d"(d->io) : "memory");
        else
            __asm__ volatile("cld; rep insw" : "+D"(p), "+c"(words) : "d"(d->io) : "memory");
#else
        for (u32 i = 0; i < step * 512; i += 2)
        {
            if (wr)
                out16(d->io, (u16)(p[i] | (u16)p[i + 1] << 8));
            else
            {
                u16 w = in16(d->io);
                p[i] = (u8)w;
                p[i + 1] = (u8)(w >> 8);
            }
        }
        p += step * 512;
#endif
        if (ata_checkpoint)
            ata_checkpoint(0);
        if (cursor_yield)
            cursor_yield();
    }
    delay(d);
    if (wait(d, WAIT_DONE))
        return -1;
    return wr == 1 ? flush_at(d, l) : 0;
}

static int io_block253(ata_disk *d, u32 l, void *buf, int wr, u32 sectors)
{
#ifdef REDE_DISKCACHE291
    if(wr)dc291_invalidate(dc291_ata_domain(d),dc291_ata_device(d),l,sectors,512);
#endif
    int rc=io_block_raw291(d,l,buf,wr,sectors);
#ifdef REDE_DISKCACHE291
    if(rc)dc291_forget(dc291_ata_domain(d),dc291_ata_device(d));
#endif
    return rc;
}

static int io_sector(ata_disk *d, u32 l, void *buf, int wr)
{
    return io_block253(d, l, buf, wr, 1);
}
/* Only for unlinked sectors. The final sector always uses ata_pio_write,
   which flushes the entire run before either FAT is updated. */
int ata_stage250(void *d, u32 l, void *b)
{
    ata_enter370();
    return io_sector(d, l, b, 2);
}
static int ata_read_raw291(void *d, u32 l, void *b)
{
    ata_disk *disk = d;
    int rc = io_sector(disk, l, b, 0);
    if (!rc || diag.reason != 4)
        return rc;
    /* Retry a timed-out READ only if the previous command has ended.
       Never issue a new command into BSY/DRQ or retry a write. */
    u8 status = in8(disk->ctrl);
    if (!status || status == 255 || (status & 0xa8) || !(status & 64))
        return rc;
    return io_sector(disk, l, b, 0);
}
#ifdef REDE_DISKCACHE291
int ata_read_uncached291(void *d,u32 l,void *b)
{
    ata_enter370();
    return ata_read_raw291(d,l,b);
}
void ata_forget291(void *d)
{
    ata_enter370();
    ata_disk *disk=d;
    dc291_forget(dc291_ata_domain(disk),dc291_ata_device(disk));
}
#endif
int ata_pio_read(void *d,u32 l,void *b)
{
    ata_enter370();
#ifdef REDE_DISKCACHE291
    ata_disk *disk=d;
    if(l<disk->sectors && b && dc291_get(dc291_ata_domain(disk),dc291_ata_device(disk),l,1,512,b)){
        ata_begin(0x20,l);return 0;
    }
#endif
    int rc=ata_read_raw291(d,l,b);
#ifdef REDE_DISKCACHE291
    if(!rc)dc291_put(dc291_ata_domain(disk),dc291_ata_device(disk),l,1,512,b);
#endif
    return rc;
}

int ata_pio_write(void *d, u32 l, void *b)
{
    ata_enter370();
    return io_sector(d, l, b, 1);
}

/* Batch ordinary sector commands when MULTIPLE mode is disabled.
   A failed write or cache flush is never retried. */
static int ata_batch_raw291(ata_disk *d, u32 l, void *buf, u32 n, unsigned mode)
{
    if (!n || n > ATA_BATCH295 || mode > ATA_STAGE253 || l >= d->sectors || n > d->sectors - l)
        return -1;
    u32 block = multi253.block && d->io == multi253.io && d->ctrl == multi253.ctrl &&
                        d->slave == multi253.slave ? multi253.block : ATA_BATCH295;
    u8 *p = buf;
    while (n)
    {
        u32 take = n < block ? n : block;
        unsigned wr = mode == ATA_COMMIT253 && take < n ? ATA_STAGE253 : mode;
        int rc = !wr && take == 1 ? ata_read_raw291(d, l, p) : io_block253(d, l, p, wr, take);
        if (rc)
            return -1;
        p += take * 512;
        l += take;
        n -= take;
    }
    return 0;
}

#ifdef REDE_DISKCACHE291
int ata_batch_uncached291(ata_disk *d,u32 l,void *buf,u32 n,unsigned mode)
{
    ata_enter370();
    return ata_batch_raw291(d,l,buf,n,mode);
}
#endif
int ata_batch253(ata_disk *d,u32 l,void *buf,u32 n,unsigned mode)
{
    ata_enter370();
#ifdef REDE_DISKCACHE291
    if(mode==ATA_READ253 && n && n<=ATA_BATCH295 && l<d->sectors && n<=d->sectors-l && buf &&
       dc291_get(dc291_ata_domain(d),dc291_ata_device(d),l,n,512,buf)){
        ata_begin(0x20,l);return 0;
    }
#endif
    int rc=ata_batch_raw291(d,l,buf,n,mode);
#ifdef REDE_DISKCACHE291
    if(!rc && mode==ATA_READ253)dc291_put(dc291_ata_domain(d),dc291_ata_device(d),l,n,512,buf);
#endif
    return rc;
}

int ata_zero295(ata_disk *d,u32 l,u32 n)
{
    u8 zero[4096]={0};
    if (!n || l>=d->sectors || n>d->sectors-l) return -1;
    while(n){
        u32 take=n>8?8:n;
        if(ata_batch253(d,l,zero,take,take==n?ATA_COMMIT253:ATA_STAGE253)) return -1;
        l+=take;n-=take;
    }
    return 0;
}

#else
#include "native.h"
/* Explicit primary/secondary, master/slave selection. Ring 0 only, serialized by caller. */
#ifdef REDE_ATA_HOST_TEST
/* Test only: inject task-file registers, data port and status transitions. */
extern void out8(u16, u8);
extern u8 in8(u16);
extern void out16(u16, u16);
extern u16 in16(u16);
#else
static void out8(u16 p, u8 v)
{
    __asm__ volatile("outb %0,%1" ::"a"(v), "Nd"(p));
}
static u8 in8(u16 p)
{
    u8 v;
    __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(p));
    return v;
}
static __attribute__((unused)) void out16(u16 p, u16 v)
{
    __asm__ volatile("outw %0,%1" ::"a"(v), "Nd"(p));
}
static u16 in16(u16 p)
{
    u16 v;
    __asm__ volatile("inw %1,%0" : "=a"(v) : "Nd"(p));
    return v;
}
#endif
static void delay(ata_disk *d)
{
    for (int i = 0; i < 4; i++)
        (void)in8(d->ctrl);
}
enum
{
    WAIT_DONE,
    WAIT_DATA,
    WAIT_SELECT
};
static int wait(ata_disk *d, int phase)
{
    /* A host-backed write or cache flush may spend a long time in BSY.
       Poll alternate status until the requested phase, like the DOS driver. */
    for (u32 i = 0; i < ATA_POLL_LIMIT; i++)
    {
        u8 s = in8(d->ctrl);
        if (!s || s == 255)
            return -1;
        if (s & 128)
            continue;
        if (s & 32)
            return -1;
        /* ERR belongs to the previous command during drive selection.
           A fresh command clears it. Never ignore ERR after issuing one. */
        if (phase != WAIT_SELECT && (s & 1))
            return -1;
        if (phase == WAIT_DATA ? (s & 8) : (!(s & 8) && (s & 64)))
        {
            s = in8(d->io + 7);
            if (!s || s == 255)
                return -1;
            if (s & 128)
                continue;
            if ((s & 32) || (phase != WAIT_SELECT && (s & 1)))
                return -1;
            if (phase == WAIT_DATA ? (s & 8) : (!(s & 8) && (s & 64)))
                return 0;
        }
    }
    return -1;
}
static int select_disk(ata_disk *d, u32 l)
{
    /* Do not change the selected device while a previous command is busy
       or still has a data phase. 0/ff may mean the old drive is absent. */
    u32 i;
    for (i = 0; i < ATA_POLL_LIMIT; i++)
    {
        u8 s = in8(d->ctrl);
        if (!s || s == 255 || !(s & 0x88))
            break;
    }
    if (i == ATA_POLL_LIMIT)
        return -1;
    out8(d->io + 6, (u8)(0xe0 | (d->slave ? 16 : 0) | (l >> 24)));
    delay(d);
    return wait(d, WAIT_SELECT);
}
#if defined(REDE_FREESTANDING) && defined(REDE_RETRO30)
static void (*legacy_fence)(void);
void ata_legacy_bind370(void (*fence)(void)) { legacy_fence = fence; }
#endif
static void legacy_enter370(void)
{
#if defined(REDE_FREESTANDING) && defined(REDE_RETRO30)
    if (legacy_fence)
        legacy_fence();
#endif
}
int ata_pio_identify(ata_disk *d)
{
    legacy_enter370();
    u16 w[256];
    d->sectors = 0;
    out8(d->ctrl, 2);
    if (select_disk(d, 0))
        return -1;
    for (int i = 2; i <= 5; i++)
        out8(d->io + i, 0);
    out8(d->io + 7, 0xec);
    delay(d);
    if (wait(d, WAIT_DATA))
        return -1;
    for (int i = 0; i < 256; i++)
        w[i] = in16(d->io);
    if (wait(d, WAIT_DONE) || !(w[49] & 512))
        return -1;
    d->sectors = (u32)w[60] | (u32)w[61] << 16;
    if (d->sectors > 0x10000000)
        d->sectors = 0x10000000;
    return d->sectors ? 0 : -1;
}
static int flush_disk(ata_disk *d)
{
    if (!d->sectors || select_disk(d, 0))
        return -1;
    out8(d->io + 7, 0xe7);
    delay(d);
    return wait(d, WAIT_DONE);
}
int ata_pio_flush(ata_disk *d)
{
    legacy_enter370();
    return flush_disk(d);
}
static int io_sector(ata_disk *d, u32 l, void *buf, int wr)
{
    u8 *p = buf;
    if (l >= d->sectors || (wr && !d->writable) || select_disk(d, l))
        return -1;
    out8(d->io + 2, 1);
    out8(d->io + 3, (u8)l);
    out8(d->io + 4, (u8)(l >> 8));
    out8(d->io + 5, (u8)(l >> 16));
    out8(d->io + 7, wr ? 0x30 : 0x20);
    delay(d);
    if (wait(d, WAIT_DATA))
        return -1;
#if defined(REDE_FREESTANDING) && defined(__i386__) && !defined(REDE_ATA_HOST_TEST)
    unsigned words=256;
    if(wr)
        __asm__ volatile("cld; rep outsw" : "+S"(p), "+c"(words) : "d"(d->io) : "memory");
    else
        __asm__ volatile("cld; rep insw" : "+D"(p), "+c"(words) : "d"(d->io) : "memory");
#else
    for (u32 i = 0; i < 512; i += 2)
    {
        if (wr)
            out16(d->io, (u16)(p[i] | (u16)p[i + 1] << 8));
        else
        {
            u16 w = in16(d->io);
            p[i] = (u8)w;
            p[i + 1] = (u8)(w >> 8);
        }
    }
#endif
    delay(d);
    if (wait(d, WAIT_DONE))
        return -1;
    return wr == ATA_COMMIT253 ? flush_disk(d) : 0;
}
int ata_pio_read(void *d, u32 l, void *b)
{
    legacy_enter370();
    return io_sector(d, l, b, 0);
}
#if defined(REDE_FREESTANDING) && defined(REDE_RETRO30)
/* The legacy native registry/font module can also write C:. Notify the
 * supervisor before the physical write, including unsuccessful writes. */
static void (*invalidate291)(void *,u32);
void ata_cache_bind291(void (*fn)(void *,u32)){invalidate291=fn;}
#endif
static int write_native(void *d, u32 l, void *b, int mode)
{
    legacy_enter370();
#if defined(REDE_FREESTANDING) && defined(REDE_RETRO30)
    if(invalidate291){
        /* The native idle path can run with IF=1. Keep invalidation and
         * the physical write serialized with all supervisor disk I/O. */
#ifndef REDE_ATA_HOST_TEST
        u32 flags;
        __asm__ volatile("pushfl; popl %0; cli" : "=r"(flags) :: "memory", "cc");
#endif
        invalidate291(d,l);
        int rc=io_sector(d,l,b,mode);
#ifndef REDE_ATA_HOST_TEST
        __asm__ volatile("pushl %0; popfl" :: "r"(flags) : "memory", "cc");
#endif
        return rc;
    }
#endif
    return io_sector(d, l, b, mode);
}
int ata_pio_write(void *d, u32 l, void *b)
{
    return write_native(d,l,b,ATA_COMMIT253);
}
#if defined(REDE_FREESTANDING) && defined(REDE_RETRO30)
/* Only for unlinked sectors. The caller must flush before publishing links. */
int ata_stage250(void *d, u32 l, void *b)
{
    return write_native(d,l,b,ATA_STAGE253);
}
#endif

#endif
