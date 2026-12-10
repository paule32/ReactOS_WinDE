/* Keep the existing graphical/native module within its fixed load region.
 * The DOS text module and ATA host test use the extended PIO diagnostics. */
#if defined(REDE_TEXTUI_MODULE) || defined(REDE_ATA_HOST_TEST)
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
static void out16(u16 p, u16 v)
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
const ata_diagnostic *ata_pio_diagnostic(void)
{
    return &diag;
}
static int ata_fail(ata_disk *d, u8 status, u8 reason)
{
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
    u32 limit = 16000000u;
    for (u32 i = 0; i < limit; i++)
    {
        s = in8(d->ctrl);
        if (!s || s == 255)
        {
            if (phase == WAIT_SELECT && i < 32)
                continue;
            return ata_fail(d, s, 1);
        }
        if (s & 128)
            continue;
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
    for (i = 0; i < 16000000u; i++)
    {
        s = in8(d->ctrl);
        if (!s || s == 255 || !(s & 0x88))
            break;
    }
    if (i == 16000000u)
        return ata_fail(d, s, 4);
    out8(d->io + 6, (u8)(0xe0 | (d->slave ? 16 : 0) | (l >> 24)));
    delay(d);
    return wait(d, WAIT_SELECT);
}
int ata_pio_identify(ata_disk *d)
{
    u16 w[256];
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
    return d->sectors ? 0 : ata_fail(d, 0, 5);
}
static int flush_at(ata_disk *d, u32 lba)
{
    ata_begin(0xe7, lba);
    if (!d->sectors)
        return ata_fail(d, 0, 5);
    if (select_disk(d, 0))
        return -1;
    out8(d->io + 7, 0xe7);
    delay(d);
    return wait(d, WAIT_DONE);
}
int ata_pio_flush(ata_disk *d)
{
    return flush_at(d, 0);
}
static int io_sector(ata_disk *d, u32 l, void *buf, int wr)
{
    u8 *p = buf;
    ata_begin(wr ? 0x30 : 0x20, l);
    if (l >= d->sectors || (wr && !d->writable))
        return ata_fail(d, 0, 5);
    if (select_disk(d, l))
        return -1;
    out8(d->io + 2, 1);
    out8(d->io + 3, (u8)l);
    out8(d->io + 4, (u8)(l >> 8));
    out8(d->io + 5, (u8)(l >> 16));
    out8(d->io + 7, wr ? 0x30 : 0x20);
    delay(d);
    if (wait(d, WAIT_DATA))
        return -1;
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
    delay(d);
    if (wait(d, WAIT_DONE))
        return -1;
    return wr ? flush_at(d, l) : 0;
}
int ata_pio_read(void *d, u32 l, void *b)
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
int ata_pio_write(void *d, u32 l, void *b)
{
    return io_sector(d, l, b, 1);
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
static void out16(u16 p, u16 v)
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
    for (u32 i = 0; i < 1000000; i++)
    {
        u8 s = in8(d->io + 7);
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
            return 0;
    }
    return -1;
}
static int select_disk(ata_disk *d, u32 l)
{
    /* Do not change the selected device while a previous command is busy
       or still has a data phase. 0/ff may mean the old drive is absent. */
    u32 i;
    for (i = 0; i < 1000000; i++)
    {
        u8 s = in8(d->ctrl);
        if (!s || s == 255 || !(s & 0x88))
            break;
    }
    if (i == 1000000)
        return -1;
    out8(d->io + 6, (u8)(0xe0 | (d->slave ? 16 : 0) | (l >> 24)));
    delay(d);
    return wait(d, WAIT_SELECT);
}
int ata_pio_identify(ata_disk *d)
{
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
int ata_pio_flush(ata_disk *d)
{
    if (!d->sectors || select_disk(d, 0))
        return -1;
    out8(d->io + 7, 0xe7);
    delay(d);
    return wait(d, WAIT_DONE);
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
    delay(d);
    if (wait(d, WAIT_DONE))
        return -1;
    return wr ? ata_pio_flush(d) : 0;
}
int ata_pio_read(void *d, u32 l, void *b)
{
    return io_sector(d, l, b, 0);
}
int ata_pio_write(void *d, u32 l, void *b)
{
    return io_sector(d, l, b, 1);
}

#endif
