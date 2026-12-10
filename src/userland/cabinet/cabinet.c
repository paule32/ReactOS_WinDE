/* ReactOS DE PE32 LZSS decompression. No CRT, no dependencies on packed DLLs. */
#include "../../common/cabinet.h"
#if defined(_WIN32)
#define API __declspec(dllexport)
#else
#define API
#endif
static unsigned get32(const unsigned char *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24);
}
static void put32(unsigned char *p, unsigned v)
{
    for (unsigned i = 0; i < 4; i++)
        p[i] = (unsigned char)(v >> (i * 8));
}
static int range(unsigned r, unsigned n, unsigned limit)
{
    return r <= limit && n <= limit - r;
}
static int overlaps(unsigned a, unsigned an, unsigned b, unsigned bn)
{
    return a < b + bn && b < a + an;
}
API int RedeCabinetDecompress(const unsigned char *src, unsigned sn, unsigned char *dst,
                              unsigned dn)
{
    unsigned i = 16, j = 0, k, n, t, d, h = 2166136261u;
    if (!src || !dst || sn < 17 || !dn || dn > CAB120_MAX_CODE || get32(src) != 0x3250434bu ||
        get32(src + 4) != dn || get32(src + 8) != sn)
        return 0;
    while (i < sn)
    {
        t = src[i++];
        n = (t & 128u) ? (t & 127u) + 3u : t + 1u;
        if (n > dn - j)
            return 0;
        if (t & 128u)
        {
            if (sn - i < 2)
                return 0;
            d = (unsigned)src[i] | ((unsigned)src[i + 1] << 8);
            i += 2;
            if (!d || d > j)
                return 0;
            for (k = 0; k < n; k++)
            {
                dst[j] = dst[j - d];
                j++;
            }
        }
        else
        {
            if (n > sn - i)
                return 0;
            for (k = 0; k < n; k++)
                dst[j++] = src[i++];
        }
    }
    if (j != dn)
        return 0;
    for (i = 0; i < dn; i++)
        h = (h ^ dst[i]) * 16777619u;
    return h == get32(src + 12);
}
/* Expand to the separate writable scratch section. The loader owns the
 * read-only destination pages; no code page is made writable in user mode. */
static int code_relocs(unsigned char *image, unsigned size, unsigned code, unsigned n,
                       unsigned scratch, unsigned delta, unsigned expected, int apply)
{
    unsigned pe, o, r, z, i = 0, total = 0, prev = 0;
    if (size < 4096 || get32(image + 60) < 64)
        return 0;
    pe = get32(image + 60);
    if (!range(pe, 24 + 224, 4096) || get32(image + pe) != 0x4550u)
        return 0;
    o = pe + 24;
    if (get32(image + o + 92) < 6 || get32(image + o + 56) != size)
        return 0;
    r = get32(image + o + 96 + 5 * 8);
    z = get32(image + o + 100 + 5 * 8);
    if (!r && !z)
        return expected == 0;
    if (!r || !z || !range(r, z, size) || overlaps(r, z, code, n) || overlaps(r, z, scratch, n))
        return 0;
    while (i < z)
    {
        unsigned page, block;
        if (z - i < 8)
            return 0;
        page = get32(image + r + i);
        block = get32(image + r + i + 4);
        if ((page & 4095) || block < 8 || (block & 3) || block > z - i)
            return 0;
        for (unsigned j = 8; j < block; j += 2)
        {
            unsigned e = (unsigned)image[r + i + j] | ((unsigned)image[r + i + j + 1] << 8), target;
            if (!(e >> 12))
                continue;
            if ((e >> 12) != 3 || page > 0xffffffffu - (e & 4095))
                return 0;
            target = page + (e & 4095);
            if (!range(target, 4, size))
                return 0;
            if (overlaps(target, 4, code, n))
            {
                unsigned off;
                if (target < code || !range(target - code, 4, n))
                    return 0;
                off = target - code;
                if (total >= expected || (total && off < prev + 4))
                    return 0;
                if (apply)
                    put32(image + scratch + off, get32(image + scratch + off) + delta);
                prev = off;
                total++;
            }
        }
        i += block;
    }
    return total == expected;
}
API int RedeCabinetExpandImage(unsigned char *image, unsigned size, unsigned mr, unsigned actual)
{
    const unsigned char *m, *blob;
    unsigned code, n, scratch, pref, bn, count, tail, delta;
    if (!image || !size || size > CAB120_MAX_IMAGE || actual > 0xffffffffu - size ||
        !range(mr, CAB120_HEADER, size))
        return 0;
    m = image + mr;
    if (get32(m) != CAB120_MAGIC || get32(m + 4) != CAB120_VERSION || get32(m + 8) != CAB120_HEADER)
        return 0;
    code = get32(m + 12);
    n = get32(m + 16);
    scratch = get32(m + 20);
    pref = get32(m + 28);
    bn = get32(m + 32);
    count = get32(m + 36);
    if (!n || n > CAB120_MAX_CODE || (code & 4095) || (scratch & 4095) || code < 4096 ||
        scratch < 4096 || !range(code, n, size) || !range(scratch, n, size) || bn < 17 ||
        count > n / 4)
        return 0;
    tail = CAB120_HEADER + bn;
    if (tail < bn || !range(mr, tail, size))
        return 0;
    if (overlaps(code, n, scratch, n) || overlaps(code, n, mr, tail) ||
        overlaps(scratch, n, mr, tail))
        return 0;
    blob = m + CAB120_HEADER;
    delta = actual - pref;
    /* Reuse the PE relocation directory; no duplicated relocation payload. */
    if (!code_relocs(image, size, code, n, scratch, delta, count, 0) ||
        !RedeCabinetDecompress(blob, bn, image + scratch, n))
        return 0;
    return code_relocs(image, size, code, n, scratch, delta, count, 1);
}
API unsigned RedeCabinetVersion(void)
{
    return 0x00010000u;
}
#if defined(_WIN32) && defined(__i386__)
static unsigned gate(unsigned base, unsigned meta, unsigned op)
{
    unsigned r = CAB120_SYSCALL;
    __asm__ volatile("int $0x80" : "+a"(r) : "b"(base), "c"(meta), "d"(op) : "memory", "cc");
    return r;
}
/* cdecl; the wrapper preserves all caller registers and original stack. */
API int RedeCabinetUnpackImage(unsigned char *base, unsigned mr)
{
    unsigned a = (unsigned)base, r = gate(a, mr, CAB120_STATUS), pe, size;
    if (r == 1)
        return 1;
    if (r != 0)
        return 0;
    pe = get32(base + 60);
    if (pe < 64 || pe > 4096 - 88 || get32(base + pe) != 0x4550u)
        return 0;
    size = get32(base + pe + 24 + 56);
    if (!RedeCabinetExpandImage(base, size, mr, a))
        return 0;
    return gate(a, mr, CAB120_COMMIT) == 1;
}
#endif
