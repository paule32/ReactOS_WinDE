#include "pack.h"
#include "../../common/inflate244.h"
static int eq(const ul8 *a, const char *b)
{
    unsigned i;
    for (i = 0; i < 8; i++)
    {
        if (a[i] != (ul8)*b)
            return 0;
        if (*b)
            b++;
    }
    return 1;
}
static int range(ul32 r, ul32 n, ul32 size)
{
    return r <= size && n <= size - r;
}
static int overlap(ul32 a, ul32 n, ul32 b, ul32 z)
{
    return a < b + z && b < a + n;
}
static int decode244(const ul8 *src, ul32 sn, ul8 *dst, ul32 n)
{
    if (sn < 17 || ul_get32(src) != CAB244_DEFLATE || ul_get32(src + 4) != n ||
        ul_get32(src + 8) != sn || !df244_inflate(src + 16, sn - 16, dst, n))
        return 0;
    ul32 h = 2166136261u;
    for (ul32 i = 0; i < n; i++)
        h = (h ^ dst[i]) * 16777619u;
    return h == ul_get32(src + 12);
}
/* ul_pe_map has already applied the base delta to the zero-filled pages.
 * Restore only initialized bytes in their original non-executable sections,
 * before normal PE binding. The pre-existing relocation table stays raw. */
static int restore_section244(const ul_pe *p, ul8 *m, ul32 base, const ul_section *data,
                              const ul8 *q, ul32 size, ul32 *cursor, ul32 slot, ul32 version)
{
    ul32 off = *cursor;
    if (!data || data->size || data->raw || !range(off, CAB230_DATA_HEADER, size))
        return 0;
    ul32 flags = data->flags & 0xe0000000u;
    if ((flags != 0x40000000u && flags != 0xc0000000u) || (slot == 0 && flags != 0xc0000000u) ||
        (slot == 1 && flags != 0x40000000u))
        return 0;
    ul32 va = ul_get32(q + off), n = ul_get32(q + off + 4), bn = ul_get32(q + off + 8),
         expected = ul_get32(q + off + 12);
    off += CAB230_DATA_HEADER;
    if (va != data->va || !n || n > CAB230_MAX_DATA || n > data->span || expected > n / 4 ||
        !range(off, bn, size))
        return 0;
    for (ul32 i = 0; i < 16; i++)
    {
        ul32 addr = p->dir[i][0], len = p->dir[i][1];
        if (!addr || !overlap(addr, len, va, data->span))
            continue;
        if (!slot || (i != 0 && i != 1 && i != 12) || addr < va || !range(addr - va, len, n))
            return 0;
    }
    if (version == CAB230_VERSION)
    {
        if (!cab_decode(q + off, bn, m + va, n, CAB230_MAX_DATA))
            return 0;
    }
    else if (!decode244(q + off, bn, m + va, n))
        return 0;
    *cursor = off + bn;
    ul32 r = p->dir[5][0], z = p->dir[5][1], i = 0, total = 0, prev = 0;
    if ((!r) != (!z) || !range(r, z, p->size))
        return 0;
    while (i < z)
    {
        if (z - i < 8)
            return 0;
        ul32 page = ul_get32(m + r + i), block = ul_get32(m + r + i + 4);
        if ((page & 4095) || block < 8 || (block & 3) || block > z - i)
            return 0;
        for (ul32 j = 8; j < block; j += 2)
        {
            ul32 e = (ul32)m[r + i + j] | ((ul32)m[r + i + j + 1] << 8), target;
            if (!(e >> 12))
                continue;
            if ((e >> 12) != 3 || page > 0xffffffffu - (e & 4095))
                return 0;
            target = page + (e & 4095);
            if (!range(target, 4, p->size))
                return 0;
            if (overlap(target, 4, va, n))
            {
                if (target < va || !range(target - va, 4, n) || total >= expected ||
                    (total && target < prev + 4))
                    return 0;
                ul_put32(m + target, ul_get32(m + target) + base - p->base);
                prev = target;
                total++;
            }
        }
        i += block;
    }
    return total == expected;
}
int ul_pack_info120(const ul_pe *p, ul8 *m, ul32 base, ul_pack120 *out)
{
    const ul_section *text = 0, *loader = 0, *packed = 0, *scratch = 0;
    const ul_section *sections[3] = {0};
    ul32 payload = 0;
    ul32 h, o, table, n, bn, count, entry;
    const ul8 *q;
    if (!p || !m || !out)
        return 0;
    *out = (ul_pack120){0};
    h = ul_get32(m + 60);
    if (!range(h, 24, p->headers))
        return 0;
    o = h + 24;
    table = o + (ul32)m[h + 20] + ((ul32)m[h + 21] << 8);
    if (!range(table, p->count * 40, p->headers))
        return 0;
    for (ul32 i = 0; i < p->count; i++)
    {
        const ul8 *s = m + table + i * 40;
        const ul_section **v = 0;
        if (eq(s, ".text"))
            v = &text;
        else if (eq(s, ".data"))
            v = &sections[0];
        else if (eq(s, ".rdata"))
            v = &sections[1];
        else if (eq(s, ".idata"))
            v = &sections[2];
        else if (eq(s, ".loader"))
            v = &loader;
        else if (eq(s, ".packed"))
        {
            v = &packed;
            payload = ul_get32(s + 8);
        }
        else if (eq(s, ".scratch"))
            v = &scratch;
        if (v)
        {
            if (*v)
                return 0;
            *v = &p->sec[i];
        }
    }
    if (!loader && !packed && !scratch)
        return 1;
    if (!text || !loader || !packed || !scratch || text->size || scratch->size || !loader->size ||
        packed->size < CAB120_HEADER || p->entry != loader->va)
        return 0;
    if ((text->flags & 0xe0000000u) != 0x60000000u ||
        (loader->flags & 0xe0000000u) != 0x60000000u ||
        (packed->flags & 0xe0000000u) != 0x40000000u ||
        (scratch->flags & 0xe0000000u) != 0xc0000000u)
        return 0;
    q = m + packed->va;
    n = ul_get32(q + 16);
    bn = ul_get32(q + 32);
    count = ul_get32(q + 36);
    entry = ul_get32(q + 24);
    if (ul_get32(q) != CAB120_MAGIC ||
        (ul_get32(q + 4) != CAB120_VERSION && ul_get32(q + 4) != CAB230_VERSION &&
         ul_get32(q + 4) != CAB244_VERSION) ||
        ul_get32(q + 8) != CAB120_HEADER || ul_get32(q + 12) != text->va ||
        ul_get32(q + 20) != scratch->va || ul_get32(q + 28) != p->base ||
        ul_get32(q + 40) != loader->va || ul_get32(q + 44) != ((p->flags & UL_DLL) ? 1u : 0u))
        return 0;
    if (!n || n > CAB120_MAX_CODE || n > text->span || n != scratch->span || bn < 17 ||
        count > n / 4 || !range(CAB120_HEADER, bn, packed->size))
        return 0;
    if ((entry && (entry < text->va || entry - text->va >= n)) || (!entry && !(p->flags & UL_DLL)))
        return 0;
    if (ul_get32(q + CAB120_HEADER) != 0x3250434bu || ul_get32(q + CAB120_HEADER + 4) != n ||
        ul_get32(q + CAB120_HEADER + 8) != bn)
        return 0;
    for (ul32 i = 0; i < 16; i++)
        if (p->dir[i][0] && (overlap(p->dir[i][0], p->dir[i][1], text->va, text->span) ||
                             overlap(p->dir[i][0], p->dir[i][1], scratch->va, scratch->span)))
            return 0;
    if (!p->dir[1][0] || p->dir[1][0] < loader->va ||
        !range(p->dir[1][0] - loader->va, p->dir[1][1], loader->size))
        return 0;
    ul32 version = ul_get32(q + 4), off = CAB120_HEADER + bn, mask = 0;
    if (payload > packed->size || off > payload)
        return 0;
    if (version == CAB230_VERSION)
        mask = 1;
    if (version == CAB244_VERSION)
    {
        if (!range(off, 4, payload))
            return 0;
        mask = ul_get32(q + off);
        off += 4;
        if ((mask & ~7u) || !(mask & 6u))
            return 0;
    }
    for (ul32 k = 0; k < 3; k++)
    {
        if ((mask >> k) & 1u)
        {
            if (!restore_section244(p, m, base, sections[k], q, payload, &off, k, version))
                return 0;
        }
        else if (k && sections[k] && !sections[k]->size && version == CAB244_VERSION)
            return 0;
    }
    if (off != payload)
        return 0;
    *out = (ul_pack120){base, packed->va, text->va, n, scratch->va, CAB120_PENDING};
    return 1;
}
static ul32 *pte(ul_platform43 *p, ul32 space, ul32 va)
{
    ul32 *d = p->phys(p->ctx, space), *pt;
    if (!d || (d[va >> 22] & 5) != 5 || (d[va >> 22] & 128u))
        return 0;
    pt = p->phys(p->ctx, d[va >> 22] & ~4095u);
    return pt ? &pt[(va >> 12) & 1023] : 0;
}
/* The kernel only transfers bytes from the registered scratch pages into the
 * registered private, RX code pages. No user-specified write address, no
 * general VirtualProtect, no writable executable mappings. */
ul32 ul_pack_gate120(ul_platform43 *p, ul32 space, ul_pack120 *s, ul32 base, ul32 meta, ul32 op)
{
    if (!p || !s || !s->state || s->base != base || s->meta != meta)
        return CAB120_ERROR;
    if (op == CAB120_STATUS)
        return s->state == CAB120_READY ? 1u : 0u;
    if (op != CAB120_COMMIT || s->state != CAB120_PENDING)
        return CAB120_ERROR;
    ul32 dst = base + s->code, src = base + s->scratch, n = s->bytes;
    if (!ul_user_range(p, space, dst, n, 0) || ul_user_range(p, space, dst, n, 1) ||
        !ul_user_range(p, space, src, n, 1))
        return CAB120_ERROR;
    /* Preflight every page, including its own exact permissions, before
     * touching any code. All calls are serialized on the kernel CR3. */
    for (ul32 off = 0; off < n; off += 4096)
    {
        ul32 *d = pte(p, space, dst + off), *r = pte(p, space, src + off);
        if (!d || !r || (*d & 7) != 5 || (*r & 7) != 7 || (*d & ~4095u) == (*r & ~4095u) ||
            !p->phys(p->ctx, *d & ~4095u) || !p->phys(p->ctx, *r & ~4095u))
            return CAB120_ERROR;
    }
    for (ul32 off = 0; off < n; off += 4096)
    {
        ul32 *d = pte(p, space, dst + off), *r = pte(p, space, src + off);
        ul8 *a = p->phys(p->ctx, *d & ~4095u), *b = p->phys(p->ctx, *r & ~4095u);
        ul32 k = n - off < 4096 ? n - off : 4096;
        for (ul32 j = 0; j < k; j++)
            a[j] = b[j];
    }
    /* Scratch is no longer needed. Its pages are private, never shared. */
    for (ul32 off = 0; off < n; off += 4096)
    {
        ul32 *r = pte(p, space, src + off), pa = *r & ~4095u;
        *r = 0;
        p->page_free(p->ctx, pa);
    }
    s->state = CAB120_READY;
    return 1;
}
