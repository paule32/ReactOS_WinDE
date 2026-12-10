#include "volume.h"
static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static int rd(void *c, u32 l, void *p)
{
    usb_volume67 *v = c;
    if (!v->device || !v->device->ready || l >= v->count)
        return -1;
    return usb_storage_read65(v->device, v->start + l, 1, p);
}
static int wr(void *c, u32 l, void *p)
{
    usb_volume67 *v = c;
    if (!v->mounted || !v->writable || !v->device || !v->device->ready || l >= v->count)
        return -1;
    return usb_storage_write65(v->device, v->start + l, 1, p);
}
#include "gpt.inc"
void usb_volume_unmount67(usb_volume67 *v)
{
    if (v)
        *v = (usb_volume67){0};
}
int usb_volume_mount67(usb_volume67 *v, usb_storage65 *d, int writable)
{
    if (!v)
        return -1;
    usb_volume_unmount67(v);
    if (!d || !d->ready || d->block_size != 512 || !d->blocks)
        return -1;
    v->device = d;
    v->count = d->blocks;
    uint8_t b[512];
    if (rd(v, 0, b) || b[510] != 85 || b[511] != 170)
        goto fail;
    /* Do not reinterpret a damaged FAT boot sector as an MBR. */
    if (!(b[11] == 0 && b[12] == 2 && b[13] && b[17] == 0 && b[18] == 0 && b[22] == 0 &&
          b[23] == 0))
    {
        int protective = 0;
        for (unsigned i = 0; i < 4; i++)
            if (b[446 + i * 16 + 4] == 0xee)
                protective = 1;
        if (protective)
        {
            if (gpt70(v))
                goto fail;
            writable = 0;
        }
        else
        {
            uint32_t found = 0;
            for (unsigned i = 0; i < 4; i++)
            {
                const uint8_t *p = b + 446 + i * 16;
                if (p[4] != 0x0b && p[4] != 0x0c)
                    continue;
                uint32_t a = le32(p + 8), n = le32(p + 12);
                if (found++ || !a || !n || a >= d->blocks || n > d->blocks - a)
                    goto fail;
                v->start = a;
                v->count = n;
            }
            if (!found)
                goto fail;
        }
    }
    v->writable = !!writable;
    int rc = fat_mount(&v->fs, v, rd, writable ? wr : 0, v->count);
    if (rc)
    {
        usb_volume_unmount67(v);
        return rc;
    }
    v->mounted = 1;
    return 0;
fail:
    usb_volume_unmount67(v);
    return -1;
}
