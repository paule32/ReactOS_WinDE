#include "native.h"
static u32 be(const u8 *p)
{
    return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
}
static u32 s(const u8 *p)
{
    return (u32)p[0] << 8 | p[1];
}
static int get(ttf *f, u32 p, void *b, u32 n)
{
    return p > f->size || n > f->size - p || f->read(f->ctx, p, b, n);
}
#define TAG(a,b,c,d) ((u32)(a)<<24|(u32)(b)<<16|(u32)(c)<<8|(d))
int ttf_open(ttf *f, void *ctx, read_at r, u32 size)
{
    u8 b[16];
    *f = (ttf){0};
    f->ctx = ctx;
    f->read = r;
    f->size = size;
    if (!r || get(f, 0, b, 12) || be(b) != 0x10000)
        return -1;
    u32 n = s(b + 4), seen = 0;
    if (!n || n > 256 || 12 + n * 16 > size)
        return -1;
    for (u32 i = 0; i < n; i++)
    {
        if (get(f, 12 + i * 16, b, 16))
            return -1;
        u32 tag = be(b), p = be(b + 8), l = be(b + 12);
        if (p > size || l > size - p)
            return -1;
        u32 bit = 0;
        switch (tag)
        {
        case TAG('h', 'e', 'a', 'd'):
            if (l < 54)
                return -1;
            f->head = p;
            bit = 1;
            break;
        case TAG('c', 'm', 'a', 'p'):
            if (l < 4)
                return -1;
            f->cmap = p;
            f->clength = l;
            bit = 2;
            break;
        case TAG('l', 'o', 'c', 'a'):
            f->loca = p;
            f->llength = l;
            bit = 4;
            break;
        case TAG('g', 'l', 'y', 'f'):
            f->glyf = p;
            f->glength = l;
            bit = 8;
            break;
        case TAG('h', 'h', 'e', 'a'):
            if (l < 36)
                return -1;
            f->hhea = p;
            bit = 16;
            break;
        case TAG('h', 'm', 't', 'x'):
            f->hmtx = p;
            f->mlength = l;
            bit = 32;
            break;
        case TAG('m', 'a', 'x', 'p'):
            if (l < 6)
                return -1;
            f->maxp = p;
            bit = 64;
            break;
        }
        if (seen & bit)
            return -1;
        seen |= bit;
    }
    if (seen != 127 || get(f, f->head + 12, b, 8) || be(b) != 0x5f0f3cf5)
        return -1;
    f->units = s(b + 6);
    if (get(f, f->head + 50, b, 2))
        return -1;
    f->format = s(b);
    if (get(f, f->maxp + 4, b, 2))
        return -1;
    f->count = s(b);
    if (get(f, f->hhea + 34, b, 2))
        return -1;
    f->metrics = s(b);
    return f->units < 16 || f->units > 16384 || f->format > 1 || !f->count || !f->metrics ||
                   f->metrics > f->count || f->llength < (f->count + 1) * (f->format ? 4 : 2) ||
                   f->mlength < f->metrics * 4 + (f->count - f->metrics) * 2
               ? -1
               : 0;
}
int ttf_outline(ttf *f, u32 g, u32 *p, u32 *n)
{
    u8 b[8];
    u32 z = f->format ? 4 : 2;
    if (g >= f->count || get(f, f->loca + g * z, b, z * 2))
        return -1;
    u32 a = z == 4 ? be(b) : s(b) * 2, e = z == 4 ? be(b + 4) : s(b + 2) * 2;
    if (a > e || e > f->glength)
        return -1;
    *p = f->glyf + a;
    *n = e - a;
    return 0;
}
int ttf_bounds(ttf *f, u32 glyph, int box[4])
{
    u32 offset, size;
    u8 b[10];
    if (ttf_outline(f, glyph, &offset, &size) || (size && (size < sizeof b || get(f, offset, b, sizeof b))))
        return -1;
    for (unsigned i = 0; i < 4; i++)
        box[i] = size ? (int16_t)s(b + 2 + i * 2) : 0;
    return box[0] > box[2] || box[1] > box[3] ? -1 : 0;
}
int ttf_advance(ttf *f, u32 g, u16 *out)
{
    u8 b[2];
    if (g >= f->count)
        return -1;
    if (g >= f->metrics)
        g = f->metrics - 1;
    if (get(f, f->hmtx + g * 4, b, 2))
        return -1;
    *out = s(b);
    return 0;
}
int ttf_bearing(ttf *f, u32 glyph, int *out)
{
    if (glyph >= f->count)
        return -1;
    u8 b[2];
    u32 offset = glyph < f->metrics ? glyph * 4 + 2 :
                 f->metrics * 4 + (glyph - f->metrics) * 2;
    if (get(f, f->hmtx + offset, b, sizeof b))
        return -1;
    *out = (int16_t)s(b);
    return 0;
}
/* Unicode cmap format 4 and 12; bounded table reads. */
int ttf_glyph(ttf *f, u32 cp, u32 *out)
{
    u8 b[16];
    *out = 0;
    if (get(f, f->cmap, b, 4))
        return -1;
    u32 n = s(b + 2);
    if (n > 256 || 4 + n * 8 > f->clength)
        return -1;
    for (u32 i = 0; i < n; i++)
    {
        if (get(f, f->cmap + 4 + i * 8, b, 8))
            return -1;
        u32 platform = s(b), enc = s(b + 2), off = be(b + 4);
        if (platform != 0 && !(platform == 3 && (enc == 1 || enc == 10)))
            continue;
        if (off > f->clength || f->clength - off < 16)
            return -1;
        u32 p = f->cmap + off;
        if (get(f, p, b, 16))
            return -1;
        u32 fmt = s(b);
        if (fmt == 12)
        {
            u32 l = be(b + 4), g = be(b + 12);
            if (l < 16 || l > f->clength - off || g > (l - 16) / 12)
                return -1;
            u32 lo = 0, hi = g;
            while (lo < hi)
            {
                u32 m = lo + (hi - lo) / 2;
                if (get(f, p + 16 + m * 12, b, 12))
                    return -1;
                u32 a = be(b), e = be(b + 4), v = be(b + 8);
                if (cp < a)
                    hi = m;
                else if (cp > e)
                    lo = m + 1;
                else
                {
                    if (v >= f->count || cp - a >= f->count - v)
                        return -1;
                    *out = v + cp - a;
                    return 0;
                }
            }
        }
        else if (fmt == 4 && cp <= 65535)
        {
            u32 l = s(b + 2), k = s(b + 6) / 2;
            if (!k || l < 16 + 8 * k || l > f->clength - off)
                return -1;
            for (u32 j = 0; j < k; j++)
            {
                if (get(f, p + 14 + j * 2, b, 2))
                    return -1;
                if (cp > s(b))
                    continue;
                if (get(f, p + 16 + 2 * k + j * 2, b, 2))
                    return -1;
                u32 a = s(b);
                if (cp < a)
                    break;
                if (get(f, p + 16 + 4 * k + j * 2, b, 2))
                    return -1;
                u32 d = s(b), at = 16 + 6 * k + j * 2;
                if (get(f, p + at, b, 2))
                    return -1;
                u32 o = s(b), v = cp;
                if (o)
                {
                    u32 q = at + o + 2 * (cp - a);
                    if (q > l - 2 || get(f, p + q, b, 2))
                        return -1;
                    v = s(b);
                    if (!v)
                        break;
                }
                v = (v + d) & 65535;
                if (v >= f->count)
                    return -1;
                *out = v;
                return 0;
            }
        }
    }
    return 0;
}
