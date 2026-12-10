#include "ahci.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static ul32 port[32];
static ul8 dma[4096] __attribute__((aligned(4096)));
static int mode, calls;
static unsigned delayed;
void ahci_poll56(ahci56 *d)
{
    ul32 *h = (ul32 *)d->dma, *t = (ul32 *)(d->dma + 1280);
    ul8 *c = d->dma + 1344;
    d->port[4] = 0;
    if (mode == 2)
        return;
    if (delayed)
    {
        delayed--;
        return;
    }
    assert(d->port[14] == 1 && h[0] == (5 | 32 | (1 << 16)) && h[2] == d->pa + 1280);
    assert(d->dma[1280] == 0x27 && d->dma[1281] == 0x80 && d->dma[1282] == 0xa0 &&
           d->dma[1283] == 1);
    assert(t[32] == d->pa + 2048 && !t[33] && !t[34]);
    ul32 n = t[35] + 1;
    calls++;
    if (mode == 3 && c[0] == 0xa8)
    {
        mode = 0;
        d->port[4] = 1u << 30;
        d->port[14] = 0;
        return;
    }
    if (mode == 1)
    {
        d->port[4] = 1u << 30;
        d->port[14] = 0;
        return;
    }
    if (c[0] == 0x25)
    {
        assert(n == 8);
        ul8 b[] = {0, 0, 0, 63, 0, 0, 8, 0};
        memcpy(d->dma + 2048, b, 8);
    }
    else if (c[0] == 3)
    {
        memset(d->dma + 2048, 0, n);
    }
    else if (c[0] == 0xa8)
    {
        assert(n == 2048 && c[5] == 42 && c[9] == 1);
        memset(d->dma + 2048, 0x5a, 2048);
    }
    else
        assert(0);
    h[1] = n;
    d->port[14] = 0;
}
int main(void)
{
    port[9] = 0xeb140101;
    port[10] = 0x103;
    ahci56 d = {port, dma, 0x200000, 0, 0};
    ul8 b[2048];
    assert(ahci_probe56(&d) && d.blocks == 64 && calls == 1);
    assert(port[0] == d.pa && port[2] == d.pa + 1024);
    assert(!ahci_read56(&d, 42, b) && calls == 2);
    for (unsigned i = 0; i < sizeof b; i++)
        assert(b[i] == 0x5a);
    assert(ahci_read56(&d, 64, b) && calls == 2);
    delayed = 2500000;
    assert(!ahci_read56(&d, 42, b));
    mode = 3;
    assert(!ahci_read56(&d, 42, b));
    mode = 1;
    assert(ahci_read56(&d, 42, b));
    mode = 2;
    assert(ahci_read56(&d, 42, b) && d.failed);
    assert(ahci_read56(&d, 42, b));
    assert(!ahci_stop56(&d));
    port[14] = 0;
    assert(ahci_stop56(&d));
    puts(
        "AHCI command list/FIS/ACMD/PRDT, capacity, READ12, error and timeout OK (MMIO simulation)");
}
