#include "bulk.h"
int usb_bulk_find_speed69(const uint8_t *b, uint32_t n, usb_bulk_desc66 *out, unsigned speed)
{
    if (!b || !out || n < 9 || b[0] != 9 || b[1] != 2 || !b[5])
        return -1;
    uint32_t total = b[2] | ((uint32_t)b[3] << 8);
    if (total != n)
        return -1;
    usb_bulk_desc66 d = {0};
    int active = 0, found = 0;
    uint32_t p = 9;
    while (p < n)
    {
        if (n - p < 2 || b[p] < 2 || b[p] > n - p)
            return -1;
        uint8_t l = b[p], t = b[p + 1];
        if (t == 4)
        {
            if (l < 9)
                return -1;
            active = !found && b[p + 3] == 0 && b[p + 5] == 8 && b[p + 6] == 6 && b[p + 7] == 0x50;
            if (active)
            {
                d = (usb_bulk_desc66){0};
                d.config = b[5];
                d.iface = b[p + 2];
            }
        }
        if (t == 5 && active)
        {
            if (l < 7)
                return -1;
            uint8_t ep = b[p + 2];
            uint32_t m = b[p + 4] | ((uint32_t)b[p + 5] << 8);
            if ((b[p + 3] & 3) == 2)
            {
                if (!(ep & 15) || (ep & 0x70) ||
                    (speed == 64 ? (m != 8 && m != 16 && m != 32 && m != 64)
                                 : ((speed != 512 && speed != 1024) || m != speed)))
                    return -1;
                if (ep & 128)
                {
                    if (d.in_ep)
                        return -1;
                    d.in_ep = ep;
                    d.in_max = (uint16_t)m;
                }
                else
                {
                    if (d.out_ep)
                        return -1;
                    d.out_ep = ep;
                    d.out_max = (uint16_t)m;
                }
                if (d.in_ep && d.out_ep)
                {
                    found = 1;
                    active = 0;
                }
            }
        }
        p += l;
    }
    if (!found)
        return -1;
    *out = d;
    return 0;
}
int usb_bulk_find66(const uint8_t *b, uint32_t n, usb_bulk_desc66 *out)
{
    return usb_bulk_find_speed69(b, n, out, 64);
}
static int xfer(usb_bulk66 *d, int in, void *p, uint32_t n)
{
    uint8_t *b = p, *toggle = in ? &d->in_toggle : &d->out_toggle;
    uint8_t ep = in ? d->desc.in_ep : d->desc.out_ep;
    uint32_t m = in ? d->desc.in_max : d->desc.out_max;
    while (n)
    {
        uint32_t k = n < m ? n : m;
        if (d->packet(d->ctx, ep, *toggle, b, k))
            return -1;
        *toggle ^= 1;
        b += k;
        n -= k;
    }
    return 0;
}
static int in(void *c, void *p, uint32_t n)
{
    return xfer(c, 1, p, n);
}
static int out(void *c, const void *p, uint32_t n)
{
    return xfer(c, 0, (void *)p, n);
}
static int recover(void *c)
{
    usb_bulk66 *d = c;
    if (d->control(d->ctx, 0x21, 0xff, 0, d->desc.iface) ||
        d->control(d->ctx, 2, 1, 0, d->desc.in_ep) || d->control(d->ctx, 2, 1, 0, d->desc.out_ep))
        return -1;
    d->in_toggle = d->out_toggle = 0;
    return 0;
}
int usb_bulk_bind66(usb_bulk66 *d)
{
    if (!d || !d->packet || !d->control || !(d->desc.in_ep & 128) || !d->desc.out_ep ||
        (d->desc.out_ep & 128) || !d->desc.in_max || !d->desc.out_max)
        return -1;
    d->storage = (usb_storage65){0};
    if (d->control(d->ctx, 0, 9, d->desc.config, 0) || recover(d))
        return -1;
    d->storage.ctx = d;
    d->storage.in = in;
    d->storage.out = out;
    d->storage.recover = recover;
    return 0;
}
