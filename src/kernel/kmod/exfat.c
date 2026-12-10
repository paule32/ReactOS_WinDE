#include "exfat.h"
static uint32_t le(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
int exfat_mount77(exfat77 *f, void *c, exfat_read77 r, uint32_t n)
{
    uint8_t b[512];
    if (!f)
        return -1;
    *f = (exfat77){0};
    if (!r || n < 24 || r(c, 0, b))
        return -1;
    const char *s = "EXFAT   ";
    for (unsigned i = 0; i < 8; i++)
        if (b[3 + i] != (uint8_t)s[i])
            return -1;
    for (unsigned i = 11; i < 64; i++)
        if (b[i])
            return -1;
    if (b[510] != 85 || b[511] != 170 || b[108] != 9 || b[109] > 16 || b[110] != 1 || b[105] != 1 ||
        le(b + 76))
        return -1;
    uint32_t total = le(b + 72), fat = le(b + 80), flen = le(b + 84), heap = le(b + 88),
             count = le(b + 92), root = le(b + 96), spc = 1u << b[109];
    if (total > n || total < 24 || fat < 24 || fat >= heap || !flen || flen > heap - fat ||
        heap >= total || !count || count > (total - heap) / spc || root < 2 || root - 2 >= count ||
        count > 0xfffffff5u || flen < (count + 2) / 128 + !!((count + 2) % 128))
        return -1;
    uint32_t sum = 0;
    for (unsigned i = 0; i < 11; i++)
    {
        if (r(c, i, b))
            return -1;
        for (unsigned j = 0; j < 512; j++)
        {
            if (!i && (j == 106 || j == 107 || j == 112))
                continue;
            sum = (sum >> 1) | (sum << 31);
            sum += b[j];
        }
    }
    if (r(c, 11, b))
        return -1;
    for (unsigned j = 0; j < 512; j += 4)
        if (le(b + j) != sum)
            return -1;
    *f = (exfat77){c, r, total, fat, heap, count, root, spc};
    return 0;
}
int exfat_cluster77(const exfat77 *f, uint32_t cl, uint32_t off, uint8_t *b)
{
    if (!f || !f->read || !b || cl < 2 || cl - 2 >= f->clusters || off >= f->spc)
        return -1;
    return f->read(f->ctx, f->heap + (cl - 2) * f->spc + off, b);
}
