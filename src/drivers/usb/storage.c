#include "storage.h"
static void le32(uint8_t *p, uint32_t n)
{
    for (unsigned i = 0; i < 4; i++)
        p[i] = (uint8_t)(n >> (8 * i));
}
static void be32(uint8_t *p, uint32_t n)
{
    for (unsigned i = 0; i < 4; i++)
        p[i] = (uint8_t)(n >> (24 - 8 * i));
}
static uint32_t rdle(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static uint32_t rdbe(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}
static int fail(usb_storage65 *d)
{
    d->ready = 0;
    if (d->recover)
        d->recover(d->ctx);
    return -1;
}
/* Backend must transfer exactly n bytes or fail. No retry of a write whose
 * completion is uncertain. A failed transfer requires a fresh capacity probe. */
static int command(usb_storage65 *d, const uint8_t *c, uint8_t clen, void *in, const void *out,
                   uint32_t n)
{
    if (!d || !d->in || !d->out || d->lun > 15 || !clen || clen > 16 || (!in && !out && n) ||
        (in && out))
        return -1;
    uint8_t cbw[31] = {0}, csw[13];
    uint32_t tag = ++d->tag;
    if (!tag)
        tag = ++d->tag;
    le32(cbw, 0x43425355u);
    le32(cbw + 4, tag);
    le32(cbw + 8, n);
    cbw[12] = in ? 0x80 : 0;
    cbw[13] = d->lun;
    cbw[14] = clen;
    for (unsigned i = 0; i < clen; i++)
        cbw[15 + i] = c[i];
    if (d->out(d->ctx, cbw, 31))
        return fail(d);
    if (n && (in ? d->in(d->ctx, in, n) : d->out(d->ctx, out, n)))
        return fail(d);
    if (d->in(d->ctx, csw, 13) || rdle(csw) != 0x53425355u || rdle(csw + 4) != tag ||
        rdle(csw + 8) > n || csw[12] > 1)
        return fail(d);
    if (csw[12] == 1)
        return 1; /* SCSI CHECK CONDITION, not a BOT phase error. */
    if (rdle(csw + 8))
        return fail(d);
    return 0;
}
int usb_storage_capacity65(usb_storage65 *d)
{
    if (!d)
        return -1;
    d->ready = 0;
    uint8_t c[10] = {0x25}, r[8];
    if (command(d, c, 10, r, 0, 8))
        return -1;
    uint32_t last = rdbe(r), size = rdbe(r + 4);
    if (last == UINT32_MAX || size != 512)
        return -1;
    d->blocks = last + 1;
    d->block_size = size;
    d->ready = 1;
    return 0;
}
static int transfer(usb_storage65 *d, uint32_t lba, uint32_t count, void *in, const void *out)
{
    if (!d || !d->ready || (out && d->write_protected) || !count || count > 128 ||
        lba >= d->blocks || count > d->blocks - lba || (!in && !out))
        return -1;
    uint8_t c[10] = {0};
    c[0] = in ? 0x28 : 0x2a;
    be32(c + 2, lba);
    c[7] = (uint8_t)(count >> 8);
    c[8] = (uint8_t)count;
    int rc = command(d, c, 10, in, out, count * 512u);
    if (rc)
        d->ready = 0;
    return rc ? -1 : 0;
}
int usb_storage_read65(usb_storage65 *d, uint32_t lba, uint32_t count, void *p)
{
    return transfer(d, lba, count, p, 0);
}
int usb_storage_write65(usb_storage65 *d, uint32_t lba, uint32_t count, const void *p)
{
    return transfer(d, lba, count, 0, p);
}

/* USB disks commonly signal UNIT ATTENTION after reset. Only retry probing,
 * never a write whose completion is unknown. The packet backend is exact-length. */
int usb_storage_probe69(usb_storage65 *d)
{
    if (!d)
        return -1;
    d->ready = 0;
    d->write_protected = 0;
    uint8_t tur[6] = {0}, sense[6] = {3, 0, 0, 0, 18, 0}, data[18];
    for (unsigned i = 0; i < 4; i++)
    {
        int rc = command(d, tur, 6, 0, 0, 0);
        if (!rc)
        {
            if (!usb_storage_capacity65(d))
                break;
        }
        if (rc >= 0)
            (void)command(d, sense, 6, data, 0, sizeof data);
    }
    if (!d->ready)
        return -1;
    /* MODE SENSE(6), header only; WP bit is optional on some bridges. */
    uint8_t mode[6] = {0x1a, 8, 0x3f, 0, 4, 0}, header[4];
    int rc = command(d, mode, 6, header, 0, sizeof header);
    if (!rc)
        d->write_protected = (header[2] & 0x80) != 0;
    else if (rc == 1)
    {
        (void)command(d, sense, 6, data, 0, sizeof data);
    }
    else
    { /* failed transport recovery must prove the device is still reachable */
        if (usb_storage_capacity65(d))
            return -1;
    }
    return d->ready ? 0 : -1;
}
int usb_storage_sync69(usb_storage65 *d)
{
    if (!d || !d->ready)
        return -1;
    if (d->write_protected)
        return 0;
    uint8_t c[10] = {0x35};
    int rc = command(d, c, 10, 0, 0, 0);
    if (rc < 0)
        d->ready = 0;
    return rc ? -1 : 0;
}
