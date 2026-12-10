#include "network.h"
/* DNS wire helpers only. Caller binds a UDP socket and checks source, port,
 * transaction ID and question against its outstanding request. */
static u16 rd(const u8 *p)
{
    return (u16)((u16)p[0] * 256 + p[1]);
}
static void wr(u8 *p, u16 v)
{
    p[0] = (u8)(v >> 8);
    p[1] = (u8)v;
}
int net_dns_query(u8 *b, u32 cap, u16 id, const char *name)
{
    if (!b || !name || cap < 17)
        return -1;
    for (u32 i = 0; i < 12; i++)
        b[i] = 0;
    wr(b, id);
    wr(b + 2, 0x0100);
    wr(b + 4, 1);
    u32 n = 12, wire = 0;
    while (*name)
    {
        if (n >= cap)
            return -1;
        u32 pos = n++, len = 0;
        while (*name && *name != '.')
        {
            u8 c = (u8)*name++;
            if (n >= cap || len >= 63 || c <= 32 || c >= 127)
                return -1;
            b[n++] = c;
            len++;
        }
        if (!len)
            return -1;
        b[pos] = (u8)len;
        wire += len + 1;
        if (wire > 254)
            return -1;
        if (*name == '.')
            name++;
    }
    if (!wire || cap - n < 5)
        return -1;
    b[n++] = 0;
    wr(b + n, 1);
    wr(b + n + 2, 1);
    return (int)(n + 4);
}
/* Skip a DNS name while validating compression pointers, including cycles. */
static int skip(const u8 *b, u32 n, u32 *pos)
{
    u32 p = *pos, end = 0, wire = 0;
    for (u32 i = 0; i < 128; i++)
    {
        if (p >= n)
            return -1;
        u8 c = b[p++];
        if (!c)
        {
            *pos = end ? end : p;
            return 0;
        }
        if ((c & 0xc0) == 0xc0)
        {
            if (p >= n)
                return -1;
            u32 target = ((u32)(c & 63) << 8) | b[p++];
            if (target < 12 || target >= p - 2)
                return -1;
            if (!end)
                end = p;
            p = target;
        }
        else
        {
            if (c > 63 || c > n - p || wire + c + 1 > 254)
                return -1;
            wire += c + 1;
            p += c;
        }
    }
    return -1;
}
int net_dns_answer(const u8 *b, u32 n, u16 id, u32 *ip)
{
    if (!b || !ip || n < 12 || rd(b) != id || (rd(b + 2) & 0xf80f) != 0x8000 ||
        (rd(b + 2) & 0x0200) || rd(b + 4) != 1)
        return -1;
    u32 p = 12;
    if (skip(b, n, &p) || n - p < 4 || rd(b + p) != 1 || rd(b + p + 2) != 1)
        return -1;
    p += 4;
    u32 count = rd(b + 6);
    for (u32 i = 0; i < count; i++)
    {
        if (skip(b, n, &p) || n - p < 10)
            return -1;
        u16 type = rd(b + p), cls = rd(b + p + 2), len = rd(b + p + 8);
        p += 10;
        if (len > n - p)
            return -1;
        if (type == 1 && cls == 1 && len == 4)
        {
            *ip = ((u32)rd(b + p) << 16) | rd(b + p + 2);
            return 0;
        }
        p += len;
    }
    return -1;
}

#ifndef REDE_NET105_MINIMAL
/* DNS names are expanded into canonical lower-case presentation form. Only
 * backward pointers are accepted; bounds and expanded length are checked. */
static u32 rd32(const u8 *p)
{
    return ((u32)rd(p) << 16) | rd(p + 2);
}
static int name113(const u8 *b, u32 n, u32 *pos, char *out)
{
    u32 p = *pos, end = 0, w = 0, wire = 0;
    for (unsigned hop = 0; hop < 128; hop++)
    {
        if (p >= n)
            return -1;
        u8 c = b[p++];
        if (!c)
        {
            out[w] = 0;
            *pos = end ? end : p;
            return 0;
        }
        if ((c & 0xc0) == 0xc0)
        {
            if (p >= n)
                return -1;
            u32 t = ((u32)(c & 63) << 8) | b[p++];
            if (t < 12 || t >= p - 2)
                return -1;
            if (!end)
                end = p;
            p = t;
            continue;
        }
        if (c > 63 || c > n - p || wire + c + 1 > 254)
            return -1;
        wire += c + 1;
        if (w)
            out[w++] = '.';
        for (unsigned i = 0; i < c; i++)
        {
            u8 v = b[p++];
            if (v <= 32 || v >= 127 || v == '.')
                return -1;
            out[w++] = (char)(v >= 'A' && v <= 'Z' ? v + 32 : v);
        }
    }
    return -1;
}
static int same113(const char *a, const char *b)
{
    while (*a && *b)
    {
        u8 x = (u8)*a++, y = (u8)*b++;
        if (x >= 'A' && x <= 'Z')
            x += 32;
        if (y >= 'A' && y <= 'Z')
            y += 32;
        if (x != y)
            return 0;
    }
    return !*a && (!*b || (*b == '.' && !b[1]));
}
static void str113(char *d, const char *s)
{
    while ((*d++ = *s++))
        ;
}
static int addr113(u32 ip)
{
    return (ip >> 24) > 0 && (ip >> 24) < 224 && (ip >> 24) != 127;
}
/* Parse one question and every declared RR. Only answer-section A/CNAME
 * records on the requested owner chain can yield an address. The full message
 * is checked even when an early A exists. No authority/additional glue trust. */
int net_dns_parse113(const u8 *b, u32 n, u16 id, const char *host, u32 *ip, u32 *ttl, char *alias)
{
    if (!b || !host || !ip || !ttl || !alias || n < 12 || rd(b) != id ||
        (rd(b + 2) & 0xf800) != 0x8000 || rd(b + 4) != 1)
        return -1;
    u32 p = 12;
    char owner[254], target[254], current[254];
    if (name113(b, n, &p, owner) || !same113(owner, host) || n - p < 4 || rd(b + p) != 1 ||
        rd(b + p + 2) != 1)
        return -1;
    p += 4;
    str113(current, owner);
    if (rd(b + 2) & 0x0200)
        return DNS113_TRUNCATED;
    unsigned answers = rd(b + 6), count = answers + (unsigned)rd(b + 8) + rd(b + 10);
    if (count > 256)
        return -1;
    u32 start = p;
    for (unsigned i = 0; i < count; i++)
    {
        if (name113(b, n, &p, owner) || n - p < 10)
            return -1;
        u16 type = rd(b + p), cls = rd(b + p + 2), len = rd(b + p + 8);
        p += 10;
        if (len > n - p)
            return -1;
        if (type == 5 && cls == 1)
        {
            u32 q = p;
            if (name113(b, n, &q, target) || q != p + len || !target[0])
                return -1;
        }
        if (type == 1 && cls == 1 && len != 4)
            return -1;
        p += len;
    }
    if (p != n)
        return -1;
    if (rd(b + 2) & 15)
        return DNS113_RCODE_BASE + (rd(b + 2) & 15);
    u32 limit = 0xffffffffu;
    for (unsigned depth = 0; depth < 16; depth++)
    {
        p = start;
        int found = 0, have_a = 0;
        u32 address = 0, a_ttl = 0, c_ttl = 0;
        char next[254];
        for (unsigned i = 0; i < answers; i++)
        {
            if (name113(b, n, &p, owner))
                return -1;
            u16 type = rd(b + p), cls = rd(b + p + 2), len = rd(b + p + 8);
            u32 life = rd32(b + p + 4);
            p += 10;
            if (cls == 1 && same113(owner, current))
            {
                if (type == 1 && addr113(rd32(b + p)) && !have_a)
                {
                    address = rd32(b + p);
                    a_ttl = life;
                    have_a = 1;
                }
                if (type == 5)
                {
                    u32 q = p;
                    if (name113(b, n, &q, target))
                        return -1;
                    if (found && !same113(next, target))
                        return -1;
                    str113(next, target);
                    if (!found || life < c_ttl)
                        c_ttl = life;
                    found = 1;
                }
            }
            p += len;
        }
        if (have_a && found)
            return -1;
        if (have_a)
        {
            *ip = address;
            *ttl = a_ttl < limit ? a_ttl : limit;
            str113(alias, current);
            return 0;
        }
        if (!found)
        {
            if (depth)
            {
                str113(alias, current);
                *ttl = limit;
                return DNS113_ALIAS;
            }
            return DNS113_NODATA;
        }
        if (same113(next, current))
            return -1;
        if (c_ttl < limit)
            limit = c_ttl;
        str113(current, next);
    }
    return -1;
}
#endif
