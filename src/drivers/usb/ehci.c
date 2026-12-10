#include "ehci.h"
#define CMD 0
#define STS 1
#define INTR 2
#define FRAME 3
#define SEGMENT 4
#define ASYNC 6
#define CONFIG 16
#define PORT 17
#define RUN 1u
#define RESET 2u
#define ASE 32u
#define HALTED (1u<<12)
#define ASS (1u<<15)
#define ACTIVE 0x80u
#define ERRORS 0x7cu
#define PORT_CHANGE 0x2au
#define TD0 0x80u
#define TD1 0xc0u
#define TD2 0x100u
#define SETUP 0x200u
#define DATA 0x400u
#define LIMIT 1024u
static void clear(volatile void *p, unsigned n)
{
    volatile uint8_t *b = p;
    while (n--)
        *b++ = 0;
}
static void barrier(void)
{
    __asm__ volatile("" ::: "memory");
}
static int waitreg(volatile uint32_t *r, uint32_t mask, uint32_t val)
{
    for (unsigned i = 0; i < 8000000u; i++)
        if ((*r & mask) == val)
            return 1;
    return 0;
}
static int delay(usb_ehci69 *h, unsigned ms)
{
    unsigned last = h->op[FRAME] & 0x3fff, elapsed = 0;
    for (unsigned i = 0; i < 8000000u; i++)
    {
        unsigned f = h->op[FRAME] & 0x3fff;
        elapsed += (f - last) & 0x3fff;
        last = f;
        if (elapsed >= 8 * ms)
            return 1;
    }
    return 0;
}
int ehci_td69(volatile uint32_t *t, uint32_t next, uint32_t buf, unsigned pid, unsigned toggle,
              unsigned n, uint32_t alternate)
{
    if (!t || pid > 2 || toggle > 1 || n > 0x7fffu || (n && (!buf || n > 4096u - (buf & 4095u))) ||
        (next != 1 && (next & 31)) || (alternate != 1 && (alternate & 31)))
        return 0;
    clear(t, 64);
    t[0] = next;
    t[1] = alternate;
    t[2] = (toggle << 31) | (n << 16) | (3u << 10) | (pid << 8) | ACTIVE;
    t[3] = buf;
    return 1;
}
int ehci_qh69(volatile uint32_t *q, uint32_t pa, unsigned addr, unsigned ep, unsigned mps,
              uint32_t first)
{
    if (!q || !pa || (pa & 31) || addr > 127 || ep > 15 || (mps != 64 && mps != 512) || !first ||
        (first & 31))
        return 0;
    clear(q, 128);
    q[0] = pa | 2u;
    q[1] = addr | (ep << 8) | (2u << 12) | (1u << 14) | (1u << 15) | (mps << 16) | (4u << 28);
    q[2] = 1u << 30;
    q[4] = first;
    q[5] = 1;
    return 1;
}
static volatile uint32_t *td(usb_ehci69 *h, unsigned off)
{
    return (volatile uint32_t *)(h->dma + off);
}
static int async_stop(usb_ehci69 *h)
{
    h->op[CMD] &= ~ASE;
    if (!waitreg(h->op + STS, ASS, 0))
    {
        h->poison = 1;
        return 0;
    }
    return 1;
}
int ehci_online69(const usb_ehci69 *h)
{
    return h && h->running && !h->poison && h->port < h->ports &&
           (h->op[PORT + h->port] & 0x2007u) == 5u && !(h->op[STS] & (HALTED | 16u));
}
int ehci_stop69(usb_ehci69 *h)
{
    if (!h || !h->op)
        return 1;
    h->op[INTR] = 0;
    h->op[CMD] &= ~(RUN | ASE | 16u);
    if (!waitreg(h->op + STS, HALTED | ASS, HALTED))
    {
        h->poison = 1;
        return 0;
    }
    h->running = 0;
    h->bulk.storage.ready = 0;
    return 1;
}
/* Serialized exact transfer; no DMA memory is touched until ASE is stopped. */
static int execute(usb_ehci69 *h, unsigned ep, unsigned mps, unsigned last)
{
    if (!ehci_online69(h) || !ehci_qh69(td(h, 0), h->pa, h->address, ep, mps, h->pa + TD0))
        return -1;
    h->op[STS] = 0x3fu;
    h->op[ASYNC] = h->pa;
    barrier();
    h->op[CMD] |= ASE;
    int ok = 0;
    unsigned start = h->op[FRAME] & 0x3fff;
    for (unsigned i = 0; i < 8000000u; i++)
    {
        if (!ehci_online69(h))
            break;
        int bad = 0;
        for (unsigned o = TD0; o <= last; o += 0x40)
        {
            uint32_t s = td(h, o)[2];
            if (!(s & ACTIVE) && (s & ERRORS))
            {
                bad = 1;
                break;
            }
        }
        if (bad)
            break;
        if (!(td(h, last)[2] & ACTIVE))
        {
            ok = 1;
            break;
        }
        if (((h->op[FRAME] - start) & 0x3fff) >= 4000)
            break;
    }
    if (!async_stop(h) || !ehci_online69(h))
        return -1;
    for (unsigned o = TD0; o <= last; o += 0x40)
        if (td(h, o)[2] & (ACTIVE | ERRORS | 0x7fff0000u))
            ok = 0;
    return ok ? 0 : -1;
}
static int control(usb_ehci69 *h, uint8_t type, uint8_t req, uint16_t value, uint16_t index,
                   uint16_t n)
{
    if (n > LIMIT || (n && !(type & 128)) || !ehci_online69(h))
        return -1;
    volatile uint8_t *s = h->dma + SETUP;
    s[0] = type;
    s[1] = req;
    s[2] = (uint8_t)value;
    s[3] = value >> 8;
    s[4] = (uint8_t)index;
    s[5] = index >> 8;
    s[6] = (uint8_t)n;
    s[7] = n >> 8;
    unsigned last = n ? TD2 : TD1;
    if (!ehci_td69(td(h, TD0), h->pa + TD1, h->pa + SETUP, 2, 0, 8, 1))
        return -1;
    if (n && !ehci_td69(td(h, TD1), h->pa + TD2, h->pa + DATA, 1, 1, n, h->pa + TD2))
        return -1;
    if (!ehci_td69(td(h, last), 1, 0, (type & 128) ? 0 : 1, 1, 0, 1))
        return -1;
    return execute(h, 0, 64, last);
}
static int ctl(void *c, uint8_t type, uint8_t req, uint16_t v, uint16_t idx)
{
    return control(c, type, req, v, idx, 0);
}
static int packet(void *c, uint8_t ep, uint8_t toggle, void *p, uint32_t n)
{
    usb_ehci69 *h = c;
    if (!ehci_online69(h) || !n || n > 512)
        return -1;
    uint8_t *b = p;
    int in = !!(ep & 128);
    if (!in)
        for (uint32_t i = 0; i < n; i++)
            h->dma[DATA + i] = b[i];
    if (!ehci_td69(td(h, TD0), 1, h->pa + DATA, in ? 1 : 0, toggle, n, 1) ||
        execute(h, ep & 15, 512, TD0))
        return -1;
    if (in)
    {
        for (uint32_t i = 0; i < n; i++)
            b[i] = h->dma[DATA + i];
    }
    return 0;
}
static void port_write(usb_ehci69 *h, unsigned i, uint32_t set, uint32_t remove)
{
    volatile uint32_t *p = h->op + PORT + i;
    *p = ((*p & ~(PORT_CHANGE | remove)) | set);
}
static int enumerate(usb_ehci69 *h, unsigned port)
{
    h->port = (uint8_t)port;
    h->address = 0;
    volatile uint32_t *p = h->op + PORT + port;
    if (!(*p & 1) || (*p & (1u << 13)))
        return 0;
    /* Low-speed root devices belong to the companion controller. */
    if ((*p & 0xc00u) == 0x400u)
    {
        port_write(h, port, 1u << 13, 0);
        return 0;
    }
    port_write(h, port, 0x100u, 4u);
    if (!delay(h, 50))
        return 0;
    port_write(h, port, 0, 0x100u);
    if (!waitreg(p, 0x100u, 0) || !delay(h, 10))
        return 0;
    if (!(*p & 4))
    {
        port_write(h, port, 1u << 13, 0);
        return 0;
    }
    port_write(h, port, PORT_CHANGE, 0);
    if (!ehci_online69(h))
        return 0;
    volatile uint8_t *d = h->dma + DATA;
    if (control(h, 0x80, 6, 0x100, 0, 18) || d[0] != 18 || d[1] != 1 || d[7] != 64 || !d[17])
        return 0;
    if (control(h, 0, 5, 1, 0, 0))
        return 0;
    h->address = 1;
    if (!delay(h, 3) || control(h, 0x80, 6, 0x200, 0, 9) || d[1] != 2)
        return 0;
    unsigned n = d[2] | ((unsigned)d[3] << 8);
    if (n < 9 || n > LIMIT || control(h, 0x80, 6, 0x200, 0, (uint16_t)n))
        return 0;
    uint8_t copy[LIMIT];
    for (unsigned i = 0; i < n; i++)
        copy[i] = d[i];
    h->bulk = (usb_bulk66){0};
    h->bulk.ctx = h;
    h->bulk.packet = packet;
    h->bulk.control = ctl;
    if (usb_bulk_find_speed69(copy, n, &h->bulk.desc, 512) || usb_bulk_bind66(&h->bulk) ||
        usb_storage_probe69(&h->bulk.storage))
        return 0;
    return ehci_online69(h);
}
int ehci_init69(usb_ehci69 *h, volatile uint32_t *op, uint32_t ports, void *dma, uint32_t pa)
{
    if (!h || !op || !ports || ports > 15 || !dma || !pa || (pa & 4095u) || pa > 0xfffff000u)
        return 0;
    *h = (usb_ehci69){0};
    h->op = op;
    h->ports = (uint8_t)ports;
    h->dma = dma;
    h->pa = pa;
    h->port = 255;
    if (!ehci_stop69(h))
        return 0;
    op[CMD] = RESET;
    if (!waitreg(op + CMD, RESET, 0))
        return 0;
    clear(dma, 4096);
    op[SEGMENT] = 0;
    op[INTR] = 0;
    op[STS] = 0x3fu;
    op[CMD] = RUN | (8u << 16);
    if (!waitreg(op + STS, HALTED, 0))
        return 0;
    h->running = 1;
    op[CONFIG] = 1;
    for (unsigned i = 0; i < ports; i++)
        port_write(h, i, 1u << 12, 0);
    if (!delay(h, 100))
        return 0;
    for (unsigned i = 0; i < ports; i++)
    {
        if (enumerate(h, i))
            return 1;
        if (h->poison)
            return 0;
        if (!(op[PORT + i] & (1u << 13)))
            port_write(h, i, 0, 4u);
    }
    return 0;
}
