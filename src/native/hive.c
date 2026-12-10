#include "native.h"
/* Two preallocated files. Commit header last; caller must provide durable sector writes. */
static u32 crc(const u8 *p, u32 n)
{
    u32 c = ~0u;
    while (n--)
    {
        c ^= *p++;
        for (int i = 0; i < 8; i++)
            c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1)));
    }
    return ~c;
}
static void put(u8 *p, u32 v)
{
    for (int i = 0; i < 4; i++)
        p[i] = (u8)(v >> (i * 8));
}
static u32 get(const u8 *p)
{
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24;
}
static int rd(fatfile *f, u32 pos, void *b, u32 n)
{
    u32 d;
    return fat_seek(f, pos) || fat_read(f, b, n, &d) || d != n;
}
static int wr(fatfile *f, u32 pos, const void *b, u32 n)
{
    u32 d;
    return fat_seek(f, pos) || fat_write(f, b, n, &d) || d != n;
}
/* Distinguish invalid/empty contents from a sector I/O error. If a slot
   cannot be read, it may contain a newer valid snapshot. Do not treat it
   as a blank file or permit automatic overwriting of that slot. */
static int check_at(fatfile *f, u32 base, void *b, u32 n, u32 *seq)
{
    u8 h[512];
    if (base > f->size || f->size - base < 512 || n > f->size - base - 512)
        return -1;
    if (rd(f, base, h, 512))
        return HIVE_LOAD_IO;
    if (get(h) != 0x31485652 || get(h + 8) != n)
        return -1;
    if (rd(f, base + 512, b, n))
        return HIVE_LOAD_IO;
    if (crc(b, n) != get(h + 12))
        return -1;
    *seq = get(h + 4);
    return 0;
}
static int check(fatfile *f, void *b, u32 n, u32 *seq)
{
    return check_at(f, 0, b, n, seq);
}
int hive_load_checked(fatfile *a, fatfile *b, void *out, u32 n, u32 *seq,
                      int (*validate)(const u8 *))
{
    u32 x = 0, y = 0;
    int ra = check(a, out, n, &x), va = !ra;
    if (va && validate && !validate(out))
        va = 0;
    int rb = check(b, out, n, &y), vb = !rb;
    if (rb == HIVE_LOAD_IO || ra == HIVE_LOAD_IO)
        return HIVE_LOAD_IO;
    if (vb && validate && !validate(out))
        vb = 0;
    if (!va && !vb)
        return -1;
    if (va && (!vb || x >= y))
    {
        ra = check(a, out, n, &x);
        if (ra)
            return ra;
        if (validate && !validate(out))
            return -1;
        *seq = x;
    }
    else
        *seq = y;
    return 0;
}
int hive_load(fatfile *a, fatfile *b, void *out, u32 n, u32 *seq)
{
    return hive_load_checked(a, b, out, n, seq, 0);
}
int hive_save(fatfile *a, fatfile *b, const void *data, u32 n, u32 seq)
{
    fatfile *f = seq & 1 ? b : a;
    u8 h[512] = {0};
    if (f->size < 512 || n > f->size - 512)
        return HIVE_SAVE_CAPACITY;
    if (wr(f, 0, h, 512))
        return HIVE_SAVE_HEADER;
    if (wr(f, 512, data, n))
        return HIVE_SAVE_PAYLOAD;
    put(h, 0x31485652);
    put(h + 4, seq);
    put(h + 8, n);
    put(h + 12, crc(data, n));
    return wr(f, 0, h, 512) ? HIVE_SAVE_COMMIT : 0;
}

/* R32 container: two independently committed 8 KiB RVH1 slots. The
 * container itself is never truncated or replaced on each commit. */
#define HIVE160_SLOT 8192u
int hive_load160(fatfile *f, void *out, u32 n, u32 *seq, int (*validate)(const u8 *))
{
    if (n > HIVE160_SLOT - 512 || f->size < 2 * HIVE160_SLOT)
        return -1;
    u32 a = 0, b = 0;
    int ra = check_at(f, 0, out, n, &a), va = !ra;
    if (va && validate && !validate(out))
        va = 0;
    int rb = check_at(f, HIVE160_SLOT, out, n, &b), vb = !rb;
    if (ra == HIVE_LOAD_IO || rb == HIVE_LOAD_IO)
        return HIVE_LOAD_IO;
    if (vb && validate && !validate(out))
        vb = 0;
    if (!va && !vb)
        return -1;
    if (va && (!vb || a >= b))
    {
        ra = check_at(f, 0, out, n, &a);
        if (ra)
            return ra;
        if (validate && !validate(out))
            return -1;
        *seq = a;
    }
    else
        *seq = b;
    return 0;
}
int hive_save160(fatfile *f, const void *data, u32 n, u32 seq)
{
    u32 base = (seq & 1) * HIVE160_SLOT;
    u8 h[512] = {0};
    if (n > HIVE160_SLOT - 512 || f->size < 2 * HIVE160_SLOT)
        return HIVE_SAVE_CAPACITY;
    if (wr(f, base, h, 512))
        return HIVE_SAVE_HEADER;
    if (wr(f, base + 512, data, n))
        return HIVE_SAVE_PAYLOAD;
    put(h, 0x31485652);
    put(h + 4, seq);
    put(h + 8, n);
    put(h + 12, crc(data, n));
    return wr(f, base, h, 512) ? HIVE_SAVE_COMMIT : 0;
}
