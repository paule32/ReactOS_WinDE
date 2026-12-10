#include "ahci.h"
#define WAIT56 16000000u /* allow delayed optical-media spin-up */
#ifdef REDE_AHCI56_HOST
extern void ahci_poll56(ahci56 *);
#endif
static int clear56(volatile ul32 *p, ul32 mask)
{
    for (ul32 i = 0; i < WAIT56; i++)
        if (!(*p & mask))
            return 1;
    return 0;
}
int ahci_stop56(ahci56 *d)
{
    if (!d || !d->port)
        return 0;
    d->port[6] &= ~1u;
    if (!clear56(d->port + 6, 1u << 15))
        return 0;
    d->port[6] &= ~16u;
    return clear56(d->port + 6, 1u << 14) && !d->port[14] && !d->port[13];
}
int ahci_packet56(ahci56 *d, const ul8 *cmd, void *out, ul32 n)
{
    if (!d || !d->port || !d->dma || !cmd || !out || !n || n > 2048 || d->failed)
        return 0;
    volatile ul32 *p = d->port;
    ul8 *m = d->dma;
    ul32 *h = (ul32 *)m, *t = (ul32 *)(m + 1280);
    if (p[14] || p[13] || !clear56(p + 8, 0x88))
        return 0;
    for (unsigned i = 0; i < 256; i++)
        m[1280 + i] = 0;
    h[0] = 5u | 32u | (1u << 16);
    h[1] = 0;
    h[2] = d->pa + 1280;
    h[3] = 0;
    m[1280] = 0x27;
    m[1281] = 0x80;
    m[1282] = 0xa0;
    m[1283] = 1; /* PACKET DMA */
    m[1285] = (ul8)n;
    m[1286] = (ul8)(n >> 8);
    for (unsigned i = 0; i < 16; i++)
        m[1344 + i] = cmd[i];
    t[32] = d->pa + 2048;
    t[33] = 0;
    t[34] = 0;
    t[35] = n - 1;
    p[4] = 0xffffffffu;
    p[12] = 0xffffffffu;
    __asm__ volatile("" ::: "memory");
    p[14] = 1;
    for (ul32 i = 0; i < WAIT56; i++)
    {
#ifdef REDE_AHCI56_HOST
        ahci_poll56(d);
#endif
        if (p[4] & (1u << 30))
            break;
        if (!(p[14] & 1))
        {
            __asm__ volatile("" ::: "memory");
            if (!(p[8] & 0x21) && h[1] == n)
            {
                for (ul32 j = 0; j < n; j++)
                    ((ul8 *)out)[j] = m[2048 + j];
                return 1;
            }
            break;
        }
    }
    /* Never reuse/free DMA memory after an uncompleted command. */
    if (p[14] & 1)
    {
        d->failed = 1;
        (void)ahci_stop56(d);
    }
    return 0;
}
static ul32 be56(const ul8 *p)
{
    return (ul32)p[0] << 24 | (ul32)p[1] << 16 | (ul32)p[2] << 8 | p[3];
}
int ahci_probe56(ahci56 *d)
{
    if (!d || !d->port || !d->dma || !d->pa || (d->pa & 4095))
        return 0;
    volatile ul32 *p = d->port;
    d->blocks = 0;
    d->failed = 0;
    if ((p[10] & 0xf0f) != 0x103 || p[9] != 0xeb140101u || p[14] || p[13] || !ahci_stop56(d))
        return 0;
    for (unsigned i = 0; i < 4096; i++)
        d->dma[i] = 0;
    p[0] = d->pa;
    p[1] = 0;
    p[2] = d->pa + 1024;
    p[3] = 0;
    p[5] = 0;
    p[4] = 0xffffffffu;
    p[12] = 0xffffffffu;
    p[6] |= (1u << 24) | 16u;
    p[6] |= 1u;
    ul8 cmd[16] = {0x25}, b[8], sense[16] = {3, 0, 0, 0, 18}, sb[18];
    for (unsigned i = 0; i < 3; i++)
    {
        if (ahci_packet56(d, cmd, b, 8))
        {
            ul32 last = be56(b);
            if (last == 0xffffffffu || be56(b + 4) != 2048)
                return 0;
            d->blocks = last + 1;
            return 1;
        }
        if (d->failed)
            break;
        (void)ahci_packet56(d, sense, sb, 18);
    }
    return 0;
}
int ahci_read56(void *c, ul32 lba, void *out)
{
    ahci56 *d = c;
    if (!d || lba >= d->blocks)
        return -1;
    ul8 cmd[16] = {0xa8, 0, (ul8)(lba >> 24), (ul8)(lba >> 16), (ul8)(lba >> 8), (ul8)lba, 0, 0,
                   0,    1};
    for (unsigned i = 0; i < 3; i++)
    {
        if (ahci_packet56(d, cmd, out, 2048))
            return 0;
        if (d->failed || d->port[14] || d->port[13])
            break;
        if (i < 2)
        {
            ul8 sense[16] = {3, 0, 0, 0, 18}, sb[18];
            (void)ahci_packet56(d, sense, sb, 18);
        }
    }
    return -1;
}
