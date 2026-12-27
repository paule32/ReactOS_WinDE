#include "pe32.h"
static uint32_t u16(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8;
}
static uint32_t u32(const uint8_t *p)
{
    return u16(p) | u16(p + 2) << 16;
}
static void put(uint8_t *p, uint32_t v)
{
    for (unsigned i = 0; i < 4; i++)
        p[i] = (uint8_t)(v >> (8 * i));
}
static int span(size_t n, size_t p, size_t s)
{
    return p <= n && s <= n - p;
}
static void copy(uint8_t *d, const uint8_t *s, size_t n)
{
    while (n--)
        *d++ = *s++;
}
int pe_inspect(const void *raw, size_t n, struct pe_info *o)
{
    const uint8_t *p = raw;
    uint32_t h, opt, ns, flags, os, sub, table;
    int metadata = 0;
    if (o)
        o->type = PE_UNKNOWN;
    if (!p || !o || n < 64 || u16(p) != 0x5a4d)
        return -1;
    h = u32(p + 60);
    if (h > UINT32_MAX - 24 || !span(n, h, 24) || u32(p + h) != 0x4550 || u16(p + h + 4) != 0x14c)
        return -1;
    ns = u16(p + h + 6);
    os = u16(p + h + 20);
    flags = u16(p + h + 22);
    opt = h + 24;
    if (!ns || ns > 96 || os < 96 || !span(n, opt, os) || u16(p + opt) != 0x10b || (u32(p + opt + 52) == 0x39393250u || u32(p + opt + 52) == 0x31363350u) || !(flags & 2))
        return -1;
    if (opt > UINT32_MAX - os)
        return -1;
    table = opt + os;
    if (!span(n, table, ns * 40))
        return -1;
    o->base = u32(p + opt + 28);
    o->size = u32(p + opt + 56);
    o->headers = u32(p + opt + 60);
    o->entry = u32(p + opt + 16);
    o->sections = table;
    o->count = ns;
    o->reloc = o->reloc_size = 0;
    if (!o->size || o->headers > o->size || !span(n, 0, o->headers) ||
        table + ns * 40 > o->headers || o->entry >= o->size)
        return -1;
    sub = u16(p + opt + 68);
    o->type = (sub == 1 || (flags & 0x1000)) ? PE_SYS : ((flags & 0x2000) ? PE_DLL : PE_EXE);
    if (u32(p + opt + 92) > 5 && os >= 144)
    {
        o->reloc = u32(p + opt + 136);
        o->reloc_size = u32(p + opt + 140);
        if (!span(o->size, o->reloc, o->reloc_size))
            return -1;
    }
    for (uint32_t i = 0; i < ns; i++)
    {
        const uint8_t *s = p + table + i * 40;
        uint32_t va = u32(s + 12), vs = u32(s + 8), rs = u32(s + 16), rp = u32(s + 20),
                 len = vs > rs ? vs : rs;
        if (va < o->headers || !span(o->size, va, len) || (rs && !span(n, rp, rs)))
            return -1;
        for (uint32_t j = 0; j < i; j++)
        {
            const uint8_t *t = p + table + j * 40;
            uint32_t a = u32(t + 12), b = u32(t + 8), c = u32(t + 16);
            if (c > b)
                b = c;
            if (len && b && va < a + b && a < va + len)
                return -1;
        }
        if (s[0] == '.' && s[1] == 'k' && s[2] == 'm' && s[3] == 'o' && s[4] == 'd' && !s[5] &&
            !s[6] && !s[7])
        {
            if (metadata++ || rs < 52 || u32(p + rp) != 0x444f4d4b || u32(p + rp + 4) != 52 ||
                u16(p + rp + 12) != 1)
                return -1;
            uint32_t kind = u32(p + rp + 8);
            if (kind == 4)
                o->type = PE_KMOD;
            else if (kind != 3 || o->type != PE_SYS || sub != 1)
                return -1;
        }
    }
    return 0;
}
int pe_map(const void *raw, size_t n, void *dest, size_t cap, uint32_t base)
{
    struct pe_info o;
    const uint8_t *p = raw;
    uint8_t *d = dest;
    if (!d || pe_inspect(raw, n, &o) || cap < o.size)
        return -1;
    for (size_t i = 0; i < o.size; i++)
        d[i] = 0;
    copy(d, p, o.headers);
    for (uint32_t i = 0; i < o.count; i++)
    {
        const uint8_t *s = p + o.sections + 40 * i;
        if (u32(s + 16))
            copy(d + u32(s + 12), p + u32(s + 20), u32(s + 16));
    }
    if (base != o.base)
    {
        if (!o.reloc_size)
            return -1;
        uint32_t off = 0;
        while (off < o.reloc_size)
        {
            if (o.reloc_size - off < 8)
                return -1;
            uint8_t *r = d + o.reloc + off;
            uint32_t page = u32(r), sz = u32(r + 4);
            if (sz < 8 || sz > o.reloc_size - off || (sz & 1))
                return -1;
            for (uint32_t j = 8; j < sz; j += 2)
            {
                uint32_t e = u16(r + j), t = e >> 12, k = e & 4095;
                if (!t)
                    continue;
                if (t != 3 || page > UINT32_MAX - k || !span(o.size, page + k, 4))
                    return -1;
                if (page + k < o.reloc + o.reloc_size && o.reloc < page + k + 4)
                    return -1;
                put(d + page + k, u32(d + page + k) + base - o.base);
            }
            off += sz;
        }
    }
    return 0;
}
