#include "atapi.h"
#ifdef REDE_ATAPI55_HOST
extern void out8(ul16, ul8);
extern ul8 in8(ul16);
extern void out16(ul16, ul16);
extern ul16 in16(ul16);
#else
static void out8(ul16 p, ul8 v)
{
    __asm__ volatile("outb %0,%1" ::"a"(v), "Nd"(p));
}
static ul8 in8(ul16 p)
{
    ul8 v;
    __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(p));
    return v;
}
static void out16(ul16 p, ul16 v)
{
    __asm__ volatile("outw %0,%1" ::"a"(v), "Nd"(p));
}
static ul16 in16(ul16 p)
{
    ul16 v;
    __asm__ volatile("inw %1,%0" : "=a"(v) : "Nd"(p));
    return v;
}
#endif
static atapi_stats295 stats295;
atapi_stats295 atapi_snapshot295(void){return stats295;}
#define BSY 0x80
#define DRQ 0x08
#define ERR 0x01
#define DF 0x20
#define TIMEOUT 16000000u /* bounded spin-up / host storage latency budget */
static void delay(atapi55 *d)
{
    for (unsigned i = 0; i < 4; i++)
        (void)in8(d->ctrl);
}
/* Poll alternate status, then acknowledge regular status. No IRQ dependency. */
static int wait(atapi55 *d)
{
    for (ul32 i = 0; i < TIMEOUT; i++)
    {
        ul8 s = in8(d->ctrl);
        if (s == 255)
            return -1;
        if (s & BSY)
            continue;
        s = in8(d->io + 7);
        if (s == 255)
            return -1;
        if (!(s & BSY))
            return s;
    }
    return -1;
}
static void (*ata_fence)(void);
void atapi_set_fence370(void (*fence)(void)) { ata_fence = fence; }
static int select_cd(atapi55 *d)
{
    if (ata_fence && d->io == 0x1f0)
        ata_fence();
    int s = in8(d->ctrl);
    if (s != 255 && s != 0)
    {
        s = wait(d);
        if (s < 0 || (s & DRQ))
            return 0;
    }
    /* An absent previously selected device can report 0xff. */
    out8(d->io + 6, (ul8)(0xa0 | (d->slave ? 16 : 0)));
    delay(d);
    s = wait(d);
    if (s <= 0 || (s & DRQ))
        return 0;
    out8(d->ctrl, 2); /* nIEN: PIO polling */
    return 1;
}
static ul32 be32(const ul8 *p)
{
    return (ul32)p[3] | (ul32)p[2] << 8 | (ul32)p[1] << 16 | (ul32)p[0] << 24;
}
/* Exactly expected bytes, possibly split into several PIO phases. A command
 * with an unexpected data phase is not accepted as a successful read. */
static int packet(atapi55 *d, const ul8 *cmd, ul8 *out, ul32 expected)
{
    if (!select_cd(d) || (d->packet_size != 12 && d->packet_size != 16) || !expected ||
        expected > ISO_BLOCK*ISO_BATCH295)
        return 0;
    out8(d->io + 1, 0); /* PIO, not DMA */
    out8(d->io + 4, (ul8)expected);
    out8(d->io + 5, (ul8)(expected >> 8));
    if(cmd[0]==0xa8){stats295.reads++;stats295.blocks+=expected/ISO_BLOCK;}
    out8(d->io + 7, 0xa0);
    delay(d);
    int s = wait(d);
    if (s <= 0 || (s & (ERR | DF)) || !(s & DRQ) || (in8(d->io + 2) & 3) != 1)
        return 0;
    for (unsigned i = 0; i < d->packet_size; i += 2)
        out16(d->io, (ul16)(cmd[i] | (ul16)cmd[i + 1] << 8));
    delay(d);
    ul32 done = 0;
    for (ul32 phase = 0; phase <= expected; phase++)
    {
        s = wait(d);
        if (s <= 0 || (s & (ERR | DF)))
            return 0;
        ul8 reason = in8(d->io + 2) & 3;
        if (!(s & DRQ))
            return reason == 3 && done == expected;
        if (reason != 2)
            return 0;
        ul32 n = (ul32)in8(d->io + 4) | ((ul32)in8(d->io + 5) << 8);
        if (!n || n > expected - done)
            return 0;
#if defined(REDE_FREESTANDING) && defined(__i386__) && !defined(REDE_ATAPI55_HOST)
        ul8 *dst=out+done;
        ul32 words=n/2u;
        __asm__ volatile("cld; rep insw" : "+D"(dst), "+c"(words) : "d"(d->io) : "memory");
        if(n&1u)*dst=(ul8)in16(d->io);
#else
        for (ul32 i = 0; i < n; i += 2)
        {
            ul16 w = in16(d->io);
            out[done + i] = (ul8)w;
            if (i + 1 < n)
                out[done + i + 1] = (ul8)(w >> 8);
        }
#endif
        done += n;
        delay(d);
    }
    return 0;
}
static void sense(atapi55 *d)
{
    ul8 cmd[16] = {3, 0, 0, 0, 18}, data[18];
    (void)packet(d, cmd, data, sizeof data);
}
int atapi_probe55(atapi55 *d)
{
    if (!d)
        return 0;
    d->blocks = 0;
    d->packet_size = 0;
    if (!select_cd(d))
        return 0;
    out8(d->io + 7, 0xa1);
    delay(d); /* IDENTIFY PACKET DEVICE */
    int s = wait(d);
    if (s <= 0 || (s & (ERR | DF)) || !(s & DRQ))
        return 0;
    ul16 config = in16(d->io);
    for (unsigned i = 1; i < 256; i++)
        (void)in16(d->io);
    delay(d);
    s = wait(d);
    if (s <= 0 || (s & (ERR | DF | DRQ)) || (config & 0xc000) != 0x8000 ||
        ((config >> 8) & 31) != 5 || (config & 3) > 1)
        return 0;
    d->packet_size = (config & 1) ? 16 : 12;
    ul8 cmd[16] = {0x25}, data[8]; /* READ CAPACITY(10) */
    for (unsigned attempt = 0; attempt < 3; attempt++)
    {
        if (packet(d, cmd, data, sizeof data))
        {
            ul32 last = be32(data);
            if (last == 0xffffffffu || be32(data + 4) != ISO_BLOCK)
                return 0;
            d->blocks = last + 1;
            return 1;
        }
        sense(d); /* clear initial UNIT ATTENTION after insertion */
    }
    return 0;
}
int atapi_read295(void *c, ul32 lba, void *out, ul32 blocks)
{
    atapi55 *d = c;
    if (!d || !out || !blocks || blocks>ISO_BATCH295 || lba >= d->blocks || blocks>d->blocks-lba)
        return -1;
    ul8 cmd[16] = {0xa8, 0, (ul8)(lba >> 24), (ul8)(lba >> 16), (ul8)(lba >> 8), (ul8)lba, 0, 0,
                   0,    (ul8)blocks};
    /* A completed CHECK CONDITION can be cleared with REQUEST SENSE.
     * If a failed transfer left DRQ asserted, reset only the selected
     * packet device, not the entire IDE channel. Never issue into BSY. */
    for (unsigned attempt = 0; attempt < 3; attempt++)
    {
        if (packet(d, cmd, out, blocks*ISO_BLOCK))
            return 0;
        stats295.failed_reads++;
        int status = wait(d);
        if (status <= 0)
            return -1;
        if (status & DRQ)
        {
            if ((in8(d->io + 6) & 16) != (d->slave ? 16 : 0))
                return -1;
            out8(d->io + 7, 0x08);
            delay(d);
            status = wait(d);
            if (status <= 0 || (status & (DRQ | ERR | DF)))
                return -1;
        }
        sense(d);
    }
    return -1;
}

int atapi_read55(void *c, ul32 lba, void *out)
{
    return atapi_read295(c,lba,out,1);
}
