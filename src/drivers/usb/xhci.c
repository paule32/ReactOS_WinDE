#include "xhci.h"
#define RUN 1u
#define HCRST 2u
#define HCH 1u
#define CNR (1u<<11)
#define DCBAA 0u
#define COMMAND 1u
#define EVENT 2u
#define INPUT 3u
#define OUTPUT 4u
#define CONTROL 5u
#define BULKIN 6u
#define BULKOUT 7u
#define DATA 8u
#define SCRATCH 9u
#define ERST_OFFSET 2048u
#define PORT_CHANGES (0x7fu<<17)
#define PORT_KEEP ((1u<<9)|(3u<<14)|(7u<<25))
#define TRB(t) ((uint32_t)(t)<<10)
#define IOC (1u<<5)
#define IDT (1u<<6)
#define ISP (1u<<2)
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
static int waitreg(volatile uint32_t *p, uint32_t mask, uint32_t value)
{
    for (unsigned i = 0; i < 8000000u; i++)
        if ((*p & mask) == value)
            return 1;
    return 0;
}
static void addr(volatile uint32_t *p, uint32_t low)
{
    p[0] = low;
    p[1] = 0;
}
static int range(unsigned offset, unsigned bytes, unsigned size)
{
    return offset <= size && bytes <= size - offset;
}
int xhci_ring_init69(xhci_ring69 *r, volatile uint32_t *v, uint32_t pa)
{
    if (!r || !v || !pa || (pa & 63u) || pa > 0xfffff000u ||
        (pa & 4095u) > 4096u - XHCI69_RING * 16u)
        return 0;
    clear(v, XHCI69_RING * 16u);
    *r = (xhci_ring69){v, pa, 0, 1};
    return 1;
}
uint32_t xhci_ring_push69(xhci_ring69 *r, uint32_t lo, uint32_t hi, uint32_t status,
                          uint32_t control)
{
    if (!r || !r->v || r->pos >= XHCI69_RING - 1)
        return 0;
    unsigned pos = r->pos;
    volatile uint32_t *t = r->v + pos * 4u;
    /* At wrap publish the link before the final usable TRB becomes owned. */
    if (pos == XHCI69_RING - 2)
    {
        volatile uint32_t *l = r->v + (XHCI69_RING - 1) * 4u;
        l[0] = r->pa;
        l[1] = l[2] = 0;
        barrier();
        l[3] = TRB(6) | 2u | r->cycle;
    }
    t[0] = lo;
    t[1] = hi;
    t[2] = status;
    barrier();
    t[3] = (control & ~1u) | r->cycle;
    barrier();
    if (++r->pos == XHCI69_RING - 1)
    {
        r->pos = 0;
        r->cycle ^= 1;
    }
    return r->pa + pos * 16u;
}
int xhci_context69(volatile uint32_t *c, unsigned words, unsigned type, unsigned mps,
                   uint32_t dequeue, unsigned average)
{
    if (!c || (words != 8 && words != 16) || (type != 2 && type != 4 && type != 6) || !mps ||
        mps > 1024 || !dequeue || (dequeue & 15u) || !average || average > 65535)
        return 0;
    clear(c, words * 4u);
    c[1] = (mps << 16) | (type << 3) | (3u << 1);
    c[2] = dequeue | 1u;
    c[4] = average;
    return 1;
}
static volatile uint32_t *portreg(const usb_xhci69 *h, unsigned n)
{
    return h->op + 256u + (n - 1u) * 4u;
}
static void port_set(volatile uint32_t *p, uint32_t bits)
{
    *p = (*p & PORT_KEEP) | bits;
}
static int delay(usb_xhci69 *h, unsigned ms)
{
    unsigned last = h->runtime[0] & 0x3fff, elapsed = 0;
    for (unsigned i = 0; i < 8000000u; i++)
    {
        unsigned n = h->runtime[0] & 0x3fff;
        elapsed += (n - last) & 0x3fff;
        last = n;
        if (elapsed >= 8 * ms)
            return 1;
    }
    return 0;
}
int xhci_online69(const usb_xhci69 *h)
{
    return h && h->running && !h->poison && h->port && h->port <= h->ports &&
           (*portreg(h, h->port) & ((1u << 17) | 3u)) == 3u &&
           !(h->op[1] & (HCH | 4u | CNR | (1u << 12)));
}
static int page(usb_xhci69 *h, unsigned i)
{
    uint32_t p = h->mem.alloc(h->mem.ctx);
    if (!p || (p & 4095u))
    {
        if (p)
            h->mem.free(h->mem.ctx, p);
        return 0;
    }
    void *v = h->mem.phys(h->mem.ctx, p);
    if (!v)
    {
        h->mem.free(h->mem.ctx, p);
        return 0;
    }
    h->page[i] = p;
    h->v[i] = v;
    clear(v, 4096);
    return 1;
}
int xhci_stop69(usb_xhci69 *h)
{
    if (!h || !h->op)
        return 1;
    h->op[0] = 0;
    if (!waitreg(h->op + 1, HCH, HCH))
    {
        h->poison = 1;
        return 0;
    }
    h->running = 0;
    h->bulk.storage.ready = 0;
    for (unsigned i = 0; i < XHCI69_MAX_PAGES; i++)
        if (h->page[i])
        {
            h->mem.free(h->mem.ctx, h->page[i]);
            h->page[i] = 0;
            h->v[i] = 0;
        }
    return 1;
}
/* Poll one event ring. Ignore port change notifications, but never confuse a
 * stale completion or short transfer with successful data. */
static int completion(usb_xhci69 *h, unsigned kind, uint32_t pointer, unsigned dci, unsigned *slot)
{
    volatile uint32_t *ir = h->runtime + 8;
    unsigned start = h->runtime[0] & 0x3fff;
    for (unsigned i = 0; i < 8000000u; i++)
    {
        if (h->op[1] & (HCH | 4u | CNR | (1u << 12)))
            break;
        if (h->port && !xhci_online69(h))
            break;
        volatile uint32_t *t = h->v[EVENT] + h->ev_pos * 4u;
        uint32_t c = t[3];
        if ((c & 1u) == h->ev_cycle)
        {
            barrier();
            uint32_t lo = t[0], hi = t[1], s = t[2];
            unsigned type = (c >> 10) & 63u, sl = c >> 24, endpoint = (c >> 16) & 31u;
            if (++h->ev_pos == XHCI69_RING)
            {
                h->ev_pos = 0;
                h->ev_cycle ^= 1;
            }
            addr(ir + 6, (h->page[EVENT] + h->ev_pos * 16u) | 8u);
            if (type == 34)
                continue;
            if (type != kind || hi || lo != pointer || (s >> 24) != 1u ||
                (kind == 32 && ((s & 0xffffffu) || sl != h->slot || endpoint != dci)))
                break;
            if (slot)
                *slot = sl;
            return 1;
        }
        if (((h->runtime[0] - start) & 0x3fff) >= 4000u)
            break;
    }
    /* A failed TD can leave hardware dequeue state uncertain. Stop the entire
  * controller at unmount rather than reusing a possibly active DMA buffer. */
    h->poison = 1;
    return 0;
}
static int cmd(usb_xhci69 *h, unsigned type, uint32_t input, unsigned slot, unsigned *out)
{
    if (h->poison)
        return 0;
    uint32_t p = xhci_ring_push69(&h->cmd, input, 0, 0, TRB(type) | (slot << 24));
    if (!p)
        return 0;
    h->doorbell[0] = 0;
    return completion(h, 33, p, 0, out);
}
static int control(usb_xhci69 *h, uint8_t type, uint8_t request, uint16_t value, uint16_t index,
                   uint16_t n)
{
    if (!xhci_online69(h) || n > 1024 || (n && !(type & 128)))
        return -1;
    uint32_t lo = (uint32_t)type | ((uint32_t)request << 8) | ((uint32_t)value << 16),
             hi = (uint32_t)index | ((uint32_t)n << 16);
    if (!xhci_ring_push69(&h->ep0, lo, hi, 8, TRB(2) | IDT | (n ? 3u << 16 : 0)))
        return -1;
    if (n && !xhci_ring_push69(&h->ep0, h->page[DATA], 0, n, TRB(3) | (1u << 16) | ISP))
        return -1;
    uint32_t p = xhci_ring_push69(&h->ep0, 0, 0, 0, TRB(4) | IOC | (n ? 0 : 1u << 16));
    if (!p)
        return -1;
    h->doorbell[h->slot] = 1;
    return completion(h, 32, p, 1, 0) ? 0 : -1;
}
static int ctl(void *c, uint8_t type, uint8_t req, uint16_t value, uint16_t index)
{
    return control(c, type, req, value, index, 0);
}
static int packet(void *c, uint8_t ep, uint8_t toggle, void *p, uint32_t n)
{
    (void)toggle;
    usb_xhci69 *h = c;
    int in = !!(ep & 128);
    unsigned dci = in ? h->in_dci : h->out_dci;
    xhci_ring69 *r = in ? &h->in : &h->out;
    if (!xhci_online69(h) || !n || n > 1024 ||
        ep != (in ? h->bulk.desc.in_ep : h->bulk.desc.out_ep))
        return -1;
    volatile uint8_t *d = (volatile uint8_t *)h->v[DATA];
    uint8_t *b = p;
    if (!in)
        for (uint32_t i = 0; i < n; i++)
            d[i] = b[i];
    uint32_t ptr = xhci_ring_push69(r, h->page[DATA], 0, n, TRB(1) | IOC | (in ? ISP : 0));
    if (!ptr)
        return -1;
    h->doorbell[h->slot] = dci;
    if (!completion(h, 32, ptr, dci, 0))
        return -1;
    if (in)
    {
        for (uint32_t i = 0; i < n; i++)
            b[i] = d[i];
    }
    return 0;
}
static volatile uint32_t *inputctx(usb_xhci69 *h, unsigned dci)
{
    return h->v[INPUT] + (dci + 1u) * h->context_words;
}
static void copyctx(volatile uint32_t *d, volatile const uint32_t *s, unsigned n)
{
    while (n--)
        *d++ = *s++;
}
static int configure(usb_xhci69 *h)
{
    unsigned in = (h->bulk.desc.in_ep & 15u) * 2u + 1u, out = (h->bulk.desc.out_ep & 15u) * 2u,
             max = in > out ? in : out;
    h->in_dci = (uint8_t)in;
    h->out_dci = (uint8_t)out;
    clear(h->v[INPUT], 4096);
    h->v[INPUT][1] = 1u | (1u << in) | (1u << out);
    volatile uint32_t *slot = inputctx(h, 0);
    copyctx(slot, h->v[OUTPUT], h->context_words);
    slot[0] = (slot[0] & 0x07ffffffu) | (max << 27);
    slot[3] = 0;
    if (!xhci_context69(inputctx(h, in), h->context_words, 6, h->bulk.desc.in_max, h->page[BULKIN],
                        h->bulk.desc.in_max) ||
        !xhci_context69(inputctx(h, out), h->context_words, 2, h->bulk.desc.out_max,
                        h->page[BULKOUT], h->bulk.desc.out_max))
        return 0;
    return cmd(h, 12, h->page[INPUT], h->slot, 0);
}
static int enumerate(usb_xhci69 *h, unsigned port)
{
    volatile uint32_t *p = portreg(h, port);
    if (!(*p & 1))
        return 0;
    port_set(p, 1u << 9);
    if (!delay(h, 100) || !(*p & 1))
        return 0;
    unsigned speed = (*p >> 10) & 15u;
    if (speed != 1 && speed != 3 && speed != 4)
        return 0;
    if (speed == 4)
    {
        if (!(*p & 2))
        {
            port_set(p, 1u << 31);
            if (!waitreg(p, 1u << 19, 1u << 19) || !waitreg(p, 3, 3))
                return 0;
        }
    }
    else
    {
        port_set(p, 1u << 4);
        if (!waitreg(p, 1u << 4, 0) || !waitreg(p, 3, 3))
            return 0;
    }
    port_set(p, PORT_CHANGES);
    if (!delay(h, 20) || (*p & ((1u << 17) | 3u)) != 3u)
        return 0;
    h->port = (uint8_t)port;
    h->speed = (uint8_t)((*p >> 10) & 15u);
    if (h->speed != speed)
        return 0;
    unsigned slot = 0;
    if (!cmd(h, 9, 0, 0, &slot) || !slot || slot > h->slots)
        return 0;
    h->slot = (uint8_t)slot;
    addr(h->v[DCBAA] + slot * 2, h->page[OUTPUT]);
    clear(h->v[INPUT], 4096);
    h->v[INPUT][1] = 3;
    unsigned mps = speed == 1 ? 8 : speed == 3 ? 64 : 512;
    volatile uint32_t *s = inputctx(h, 0);
    s[0] = (speed << 20) | (1u << 27);
    s[1] = port << 16;
    if (!xhci_context69(inputctx(h, 1), h->context_words, 4, mps, h->page[CONTROL], 8) ||
        !cmd(h, 11, h->page[INPUT], slot, 0))
        return 0;
    if (!delay(h, 3) || control(h, 0x80, 6, 0x100, 0, 8))
        return 0;
    volatile uint8_t *d = (volatile uint8_t *)h->v[DATA];
    if (d[0] != 18 || d[1] != 1)
        return 0;
    unsigned actual = speed == 4 ? (d[7] == 9 ? 512 : 0) : d[7];
    if (speed == 1 ? (actual != 8 && actual != 16 && actual != 32 && actual != 64) : actual != mps)
        return 0;
    if (actual != mps)
    {
        clear(h->v[INPUT], 4096);
        h->v[INPUT][1] = 2;
        volatile uint32_t *ep = inputctx(h, 1);
        copyctx(ep, h->v[OUTPUT] + h->context_words, h->context_words);
        ep[0] &= ~7u;
        ep[1] = (ep[1] & 65535u) | (actual << 16);
        if (!cmd(h, 13, h->page[INPUT], slot, 0))
            return 0;
    }
    if (control(h, 0x80, 6, 0x100, 0, 18) || !d[17] || control(h, 0x80, 6, 0x200, 0, 9) ||
        d[1] != 2)
        return 0;
    unsigned n = d[2] | ((unsigned)d[3] << 8);
    if (n < 9 || n > 1024 || control(h, 0x80, 6, 0x200, 0, (uint16_t)n))
        return 0;
    uint8_t cfg[1024];
    for (unsigned i = 0; i < n; i++)
        cfg[i] = d[i];
    h->bulk = (usb_bulk66){0};
    h->bulk.ctx = h;
    h->bulk.packet = packet;
    h->bulk.control = ctl;
    if (usb_bulk_find_speed69(cfg, n, &h->bulk.desc,
                              speed == 4   ? 1024
                              : speed == 3 ? 512
                                           : 64) ||
        !configure(h) || usb_bulk_bind66(&h->bulk) || usb_storage_probe69(&h->bulk.storage))
        return 0;
    return xhci_online69(h);
}
int xhci_init69(usb_xhci69 *h, volatile uint32_t *cap, unsigned bytes, const xhci_mem69 *mem)
{
    if (!h || !cap || !mem || !mem->alloc || !mem->free || !mem->phys || bytes < 4096)
        return 0;
    *h = (usb_xhci69){0};
    h->mem = *mem;
    unsigned len = cap[0] & 255u, ports = cap[1] >> 24, maxslots = cap[1] & 255u, db = cap[5] & ~3u,
             rt = cap[6] & ~31u;
    unsigned scratch = (((cap[2] >> 21) & 31u) << 5) | ((cap[2] >> 27) & 31u);
    if (len < 0x20 || (len & 3) || !ports || !maxslots || scratch > XHCI69_MAX_PAGES - SCRATCH ||
        !range(len, 0x400u + ports * 16u, bytes) || !range(db, 8, bytes) || !range(rt, 64, bytes))
        return 0;
    h->op = cap + len / 4;
    h->runtime = cap + rt / 4;
    h->doorbell = cap + db / 4;
    h->ports = (uint8_t)ports;
    h->slots = 1;
    h->context_words = (cap[4] & 4u) ? 16 : 8;
    if (!waitreg(h->op + 1, CNR, 0) || !xhci_stop69(h))
        return 0;
    h->op[0] = HCRST;
    if (!waitreg(h->op, HCRST, 0) || !waitreg(h->op + 1, CNR, 0) || !(h->op[2] & 1))
        return 0;
    for (unsigned i = 0; i < SCRATCH + scratch; i++)
        if (!page(h, i))
            return 0;
    if (scratch)
    {
        addr(h->v[DCBAA], h->page[DCBAA] + 2048);
        for (unsigned i = 0; i < scratch; i++)
            addr(h->v[DCBAA] + 512 + i * 2, h->page[SCRATCH + i]);
    }
    if (!xhci_ring_init69(&h->cmd, h->v[COMMAND], h->page[COMMAND]) ||
        !xhci_ring_init69(&h->ep0, h->v[CONTROL], h->page[CONTROL]) ||
        !xhci_ring_init69(&h->in, h->v[BULKIN], h->page[BULKIN]) ||
        !xhci_ring_init69(&h->out, h->v[BULKOUT], h->page[BULKOUT]))
        return 0;
    volatile uint32_t *erst = h->v[EVENT] + ERST_OFFSET / 4;
    addr(erst, h->page[EVENT]);
    erst[2] = XHCI69_RING;
    h->ev_cycle = 1;
    volatile uint32_t *ir = h->runtime + 8;
    ir[0] = 1;
    ir[1] = 0;
    ir[2] = 1;
    addr(ir + 4, h->page[EVENT] + ERST_OFFSET);
    addr(ir + 6, h->page[EVENT]);
    h->op[5] = 0;
    addr(h->op + 6, h->page[COMMAND] | 1);
    addr(h->op + 12, h->page[DCBAA]);
    h->op[14] = 1;
    barrier();
    h->op[0] = RUN;
    if (!waitreg(h->op + 1, HCH, 0))
        return 0;
    h->running = 1;
    /* Only one direct-root storage device. Once addressed, do not try a second
  * port with the same slot/rings; failure requires a controller reset. */
    for (unsigned port = 1; port <= ports; port++)
    {
        if (enumerate(h, port))
            return 1;
        if (h->slot || h->poison)
            return 0;
        h->port = 0;
    }
    return 0;
}
