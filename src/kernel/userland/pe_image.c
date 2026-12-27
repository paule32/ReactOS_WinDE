#include "pe_image.h"
#include "../../common/pepack299.h"
#ifdef REDE_KMOD91
#include "../kmod/dispatch.h"
#define PE_PARSE91 static_parse91
#define PE_MAP91 static_map91
#else
#define PE_PARSE91 ul_pe_parse
#define PE_MAP91 ul_pe_map
#endif
static ul16 g16(const ul8 *p)
{
    return (ul16)(p[0] | ((ul16)p[1] << 8));
}
ul32 ul_get32(const ul8 *p)
{
    return (ul32)p[0] | ((ul32)p[1] << 8) | ((ul32)p[2] << 16) | ((ul32)p[3] << 24);
}
void ul_put32(ul8 *p, ul32 v)
{
    unsigned i;
    for (i = 0; i < 4; i++)
        p[i] = (ul8)(v >> (8 * i));
}
static int range(ul32 off, ul32 n, ul32 size)
{
    return off <= size && n <= size - off;
}
int ul_pe_range(const ul_pe *p, ul32 r, ul32 n)
{
    ul32 i;
    if (!n)
        return 0;
    if (range(r, n, p->headers))
        return 1;
    for (i = 0; i < p->count; i++)
    {
        const ul_section *s = &p->sec[i];
        if (r >= s->va && range(r - s->va, n, s->span))
            return 1;
    }
    return 0;
}
int PE_PARSE91(const ul8 *f, ul32 n, ul_pe *p)
{
    ul32 h, o, t, i, j, nd, sa, fa;
    int exec = 0, full299, full361;
    ul32 raw_end = 4096;
    if (!f || !p || n < 64 || g16(f) != 0x5a4d)
        return 0;
    h = ul_get32(f + 60);
    if (h < 64 || !range(h, 24, n) || ul_get32(f + h) != 0x4550 || g16(f + h + 4) != 0x14c)
        return 0;
    o = h + 24;
    t = g16(f + h + 20);
    p->count = g16(f + h + 6);
    p->flags = g16(f + h + 22);
    if (!(p->flags & 2) || !p->count || p->count > UL_MAX_SECTIONS || t < 224 || !range(o, t, n) ||
        g16(f + o) != 0x10b)
        return 0;
    p->entry = ul_get32(f + o + 16);
    p->base = ul_get32(f + o + 28);
    sa = ul_get32(f + o + 32);
    fa = ul_get32(f + o + 36);
    p->size = ul_get32(f + o + 56);
    p->headers = ul_get32(f + o + 60);
    nd = ul_get32(f + o + 92);
    if (sa != 4096 || fa < 512 || fa > 4096 || (fa & (fa - 1)) || !p->size ||
        p->size > UL_MAX_IMAGE || (p->size & 4095) || !p->headers || p->headers > 4096 ||
        p->headers > n || p->headers > p->size || (p->headers & (fa - 1)) || (p->base & 65535) ||
        p->base > 0xffffffffu - p->size || nd > 16)
        return 0;
    full299 = ul_get32(f + o + 52) == PE299_MARKER;
    full361 = ul_get32(f + o + 52) == PE361_MARKER;
    t += o;
    if (!range(t, p->count * 40, p->headers))
        return 0;
    for (i = 0; i < p->count; i++)
    {
        const ul8 *q = f + t + i * 40;
        ul_section *s = &p->sec[i];
        s->span = ul_get32(q + 8);
        s->va = ul_get32(q + 12);
        s->size = ul_get32(q + 16);
        s->raw = ul_get32(q + 20);
        s->flags = ul_get32(q + 36);
        ul32 disk = s->size;
        if (disk && ((s->raw & (fa - 1)) || (disk & (fa - 1)) || s->raw < p->headers ||
                     !range(s->raw, disk, full361 ? UL_MAX_IMAGE + 4096u : n)))
            return 0;
        if (full299 && disk)
        {
            s->size = pe299_size(f + s->raw, disk, fa);
            if (!s->size) return 0;
        }
        if (s->size > s->span)
            s->span = s->size;
        if (!s->span || s->va < 4096 || (s->va & 4095) || !range(s->va, s->span, p->size))
            return 0;
        if ((s->flags & 0xa0000000u) == 0xa0000000u)
            return 0;
        if (s->size && s->va + s->size > raw_end)
            raw_end = s->va + s->size;
        for (j = 0; j < i; j++)
        {
            const ul_section *a = &p->sec[j];
            if (s->va < a->va + a->span && a->va < s->va + s->span)
                return 0;
            ul32 adisk = ul_get32(f + t + j * 40 + 16);
            if (disk && adisk && s->raw < a->raw + adisk && a->raw < s->raw + disk)
                return 0;
        }
        if ((s->flags & 0x20000000u) && p->entry >= s->va && p->entry - s->va < s->size)
            exec = 1;
    }
    if (full361 && (raw_end == 4096 ||
        pe299_size(f + p->headers, n - p->headers, fa) != raw_end - 4096))
        return 0;
    if (!exec && (!(p->flags & UL_DLL) || p->entry))
        return 0;
    for (i = 0; i < 16; i++)
    {
        ul32 r = 0, z = 0;
        if (i < nd)
        {
            r = ul_get32(f + o + 96 + i * 8);
            z = ul_get32(f + o + 100 + i * 8);
        }
        p->dir[i][0] = r;
        p->dir[i][1] = z;
        if (!r && !z)
            continue;
        if (!r || !z || (i != 0 && i != 1 && i != 5 && i != 12) || !ul_pe_range(p, r, z))
            return 0;
    }
    return 1;
}
static int map_image361(const ul8 *packet,ul32 disk,ul32 fa,const ul_pe *p,ul8 *m)
{
    ul32 expected=4096;
    for (ul32 i=0;i<p->count;++i) {
        const ul_section *s=&p->sec[i];
        if (!range(s->va,s->span,p->size) || s->va<4096 || s->size>s->span)
            return 0;
        if (s->size && s->va+s->size>expected) expected=s->va+s->size;
    }
    if (!pe299_decode(packet,disk,fa,m+4096,expected-4096)) return 0;
    /* Restore zero-filled virtual gaps and BSS even for a hand-made packet.
       Walk by RVA so section-table order does not affect the result. */
    ul32 cursor=4096;
    while (cursor<expected) {
        const ul_section *next=0;
        for (ul32 i=0;i<p->count;++i) {
            const ul_section *s=&p->sec[i];
            if (s->size && s->va>=cursor && (!next || s->va<next->va)) next=s;
        }
        ul32 end=next?next->va:expected;
        for (ul32 i=cursor;i<end;++i) m[i]=0;
        cursor=next?next->va+next->size:expected;
    }
    return 1;
}

int PE_MAP91(const ul8 *f, ul32 n, const ul_pe *p, ul8 *m, ul32 cap, ul32 base)
{
    ul32 i, j, r, end, delta;
    if (!f || !p || !m || n < 64 || cap < p->size || p->headers > n || (base & 4095) ||
        base > 0xffffffffu - p->size)
        return 0;
    for (i = 0; i < p->size; i++)
        m[i] = 0;
    for (i = 0; i < p->headers; i++)
        m[i] = f[i];
    /* Restore packed data before interpreting relocations or imports. */
    ul32 h = ul_get32(f + 60), o = h + 24, table, fa, raw_off = p->headers;
    if (!range(h, 24 + 224, p->headers)) return 0;
    table = o + g16(f + h + 20);
    fa = ul_get32(f + o + 36);
    if (!range(table, p->count * 40, p->headers) || fa < 512 || fa > 4096 || (fa & (fa - 1))) return 0;
    int full299 = ul_get32(f + o + 52) == PE299_MARKER;
    int full361 = ul_get32(f + o + 52) == PE361_MARKER;
    if (full361 && !map_image361(f+p->headers,n-p->headers,fa,p,m)) return 0;
    if (!full361) for (i = 0; i < p->count; i++)
    {
        const ul_section *s = &p->sec[i];
        ul32 disk = ul_get32(f + table + i * 40 + 16);
        if (!range(s->raw, disk, n) || !range(s->va, s->size, p->size))
            return 0;
        if (full299)
        {
            if (s->size && !pe299_decode(f + s->raw, disk, fa, m + s->va, s->size)) return 0;
            if (!s->size && disk) return 0;
            ul_put32(m + table + i * 40 + 16, s->size);
            ul_put32(m + table + i * 40 + 20, s->size ? raw_off : 0);
            raw_off += s->size;
        }
        else
        {
            if (disk != s->size) return 0;
            for (j = 0; j < s->size; j++) m[s->va + j] = f[s->raw + j];
        }
    }
    if (full299 || full361) ul_put32(m + o + 52, 0);
    delta = base - p->base;
    if (!delta)
        return 1;
    r = p->dir[5][0];
    end = r + p->dir[5][1];
    if (!r)
        return 0;
    while (r < end)
    {
        ul32 page, z;
        if (end - r < 8)
            return 0;
        page = ul_get32(m + r);
        z = ul_get32(m + r + 4);
        if ((page & 4095) || z < 8 || (z & 3) || z > end - r)
            return 0;
        for (j = 8; j < z; j += 2)
        {
            ul32 e = g16(m + r + j), off = e & 4095, target;
            if (!(e >> 12))
                continue;
            if ((e >> 12) != 3 || page > 0xffffffffu - off)
                return 0;
            target = page + off;
            if (!ul_pe_range(p, target, 4) || (target < end && r <= target + 3))
                return 0;
            ul_put32(m + target, ul_get32(m + target) + delta);
        }
        r += z;
    }
    return 1;
}

#ifdef REDE_KMOD91
int ul_pe_parse(const ul8 *f, ul32 n, ul_pe *p)
{
    const pe_service91 *s = pe_dispatch91_acquire();
    if (!s)
        return static_parse91(f, n, p);
    int r = s->user_parse(f, n, p);
    pe_dispatch91_release();
    return r;
}
int ul_pe_map(const ul8 *f, ul32 n, const ul_pe *p, ul8 *m, ul32 cap, ul32 base)
{
    const pe_service91 *s = pe_dispatch91_acquire();
    if (!s)
        return static_map91(f, n, p, m, cap, base);
    int r = s->user_map(f, n, p, m, cap, base);
    pe_dispatch91_release();
    return r;
}
#endif
