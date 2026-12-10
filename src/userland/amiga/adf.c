#include "adf.h"
static unsigned get(const unsigned char *b, unsigned i)
{
    b += i * 4;
    return ((unsigned)b[0] << 24) | ((unsigned)b[1] << 16) | ((unsigned)b[2] << 8) | b[3];
}
static void put(unsigned char *b, unsigned i, unsigned v)
{
    b += i * 4;
    b[0] = v >> 24;
    b[1] = v >> 16;
    b[2] = v >> 8;
    b[3] = v;
}
static void zero(unsigned char *b)
{
    for (unsigned i = 0; i < 512; i++)
        b[i] = 0;
}
static unsigned sum(const unsigned char *b)
{
    unsigned s = 0;
    for (unsigned i = 0; i < 128; i++)
        s += get(b, i);
    return s;
}
static void fix(unsigned char *b, unsigned i)
{
    put(b, i, 0);
    put(b, i, 0u - sum(b));
}
static int block(unsigned n)
{
    return n >= 2 && n < ADF_BLOCKS;
}
static unsigned length(const char *s)
{
    unsigned n = 0;
    while (s[n])
        n++;
    return n;
}
static int up(int c)
{
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}
static int name_ok(const char *s)
{
    unsigned n = length(s);
    if (!n || n > 30)
        return 0;
    for (unsigned i = 0; i < n; i++)
        if ((unsigned char)s[i] < 32 || s[i] == ':' || s[i] == '/' || (unsigned char)s[i] >= 127)
            return 0;
    return 1;
}
static void name_put(unsigned char *b, const char *s)
{
    unsigned n = length(s);
    b[432] = n;
    for (unsigned i = 0; i < n; i++)
        b[433 + i] = s[i];
}
static int same(const unsigned char *b, const char *s)
{
    unsigned n = length(s);
    if (n != b[432] || n > 30)
        return 0;
    for (unsigned i = 0; i < n; i++)
        if (up(b[433 + i]) != up((unsigned char)s[i]))
            return 0;
    return 1;
}
static unsigned hash(const char *s)
{
    unsigned h = length(s);
    while (*s)
        h = (h * 13 + up((unsigned char)*s++)) & 2047;
    return h % 72;
}
static void bit(unsigned char *b, unsigned n, int free)
{
    n -= 2;
    unsigned i = 1 + n / 32, v = get(b, i), mask = 1u << (n % 32);
    put(b, i, free ? v | mask : v & ~mask);
}
static int freebit(const unsigned char *b, unsigned n)
{
    n -= 2;
    return (get(b, 1 + n / 32) >> (n % 32)) & 1;
}
static int header(adf174 *d, unsigned n, unsigned char *b)
{
    return block(n) && d->read(d->ctx, n, b) && get(b, 0) == 2 && !sum(b) && b[432] <= 30;
}
static int root(adf174 *d, unsigned char *b)
{
    unsigned char boot[512];
    return d->read(d->ctx, 0, boot) && boot[0] == 'D' && boot[1] == 'O' && boot[2] == 'S' &&
           boot[3] == 0 && header(d, ADF_ROOT, b) && get(b, 127) == 1 && get(b, 3) == 72 &&
           get(b, 78) == 0xffffffffu && block(get(b, 79)) && get(b, 79) != ADF_ROOT;
}
int adf_probe(adf174 *d)
{
    unsigned char r[512], map[512];
    if (!d || !d->read || !root(d, r))
        return 0;
    unsigned bm = get(r, 79);
    return d->read(d->ctx, bm, map) && !sum(map) && !freebit(map, ADF_ROOT) && !freebit(map, bm);
}
int adf_format_empty179(adf174 *d, const char *label)
{
    if (!d || !d->write || !name_ok(label))
        return 0;
    unsigned char b[512];
    zero(b);
    b[0] = 'D';
    b[1] = 'O';
    b[2] = 'S';
    put(b, 2, ADF_ROOT);
    put(b, 1, ~(get(b, 0) + ADF_ROOT));
    if (!d->write(d->ctx, 0, b))
        return 0;
    zero(b);
    for (unsigned n = 2; n < ADF_BLOCKS; n++)
        bit(b, n, n != ADF_ROOT && n != ADF_ROOT + 1);
    fix(b, 0);
    if (!d->write(d->ctx, ADF_ROOT + 1, b))
        return 0;
    zero(b);
    put(b, 0, 2);
    put(b, 3, 72);
    put(b, 78, 0xffffffffu);
    put(b, 79, ADF_ROOT + 1);
    put(b, 127, 1);
    name_put(b, label);
    fix(b, 5);
    return d->write(d->ctx, ADF_ROOT, b);
}
int adf_format(adf174 *d, const char *label)
{
    if (!d || !d->write || !name_ok(label))
        return 0;
    unsigned char b[512];
    zero(b);
    for (unsigned n = 0; n < ADF_BLOCKS; n++)
        if (!d->write(d->ctx, n, b))
            return 0;
    return adf_format_empty179(d, label);
}
/* Return 0=absent, -1=invalid chain, otherwise block number. */
static int lookup(adf174 *d, unsigned parent, const unsigned char *b, const char *s)
{
    unsigned n = get(b, 6 + hash(s));
    unsigned char h[512];
    for (unsigned k = 0; n && k < ADF_BLOCKS; k++)
    {
        if (!header(d, n, h) || get(h, 1) != n || get(h, 125) != parent)
            return -1;
        if (same(h, s))
            return (int)n;
        n = get(h, 124);
    }
    return n ? -1 : 0;
}
static int resolve(adf174 *d, const char *p, unsigned *id, unsigned char *b)
{
    *id = ADF_ROOT;
    if (!root(d, b))
        return 0;
    while (*p)
    {
        char s[31];
        unsigned n = 0;
        while (*p && *p != '/')
        {
            if (n == 30)
                return 0;
            s[n++] = *p++;
        }
        s[n] = 0;
        if (*p)
            p++;
        if (!name_ok(s))
            return 0;
        int q = lookup(d, *id, b, s);
        if (q <= 0 || !header(d, (unsigned)q, b) || get(b, 127) != 2)
            return 0;
        *id = (unsigned)q;
    }
    return 1;
}
int adf_isdir(adf174 *d, const char *p)
{
    unsigned char b[512];
    unsigned id;
    return adf_probe(d) && resolve(d, p, &id, b);
}
int adf_dir(adf174 *d, const char *p, int (*visit)(void *, const char *, int, unsigned), void *ctx)
{
    unsigned char b[512], h[512], seen[220] = {0};
    unsigned parent;
    if (!adf_probe(d) || !resolve(d, p, &parent, b))
        return 0;
    for (unsigned i = 0; i < 72; i++)
    {
        unsigned n = get(b, i + 6);
        while (n)
        {
            if (!block(n) || seen[n / 8] & (1u << (n % 8)) || !header(d, n, h) || get(h, 1) != n ||
                get(h, 125) != parent)
                return 0;
            seen[n / 8] |= 1u << (n % 8);
            unsigned t = get(h, 127);
            if (t != 2 && t != 0xfffffffdu)
                return 0;
            char s[31];
            for (unsigned j = 0; j < h[432]; j++)
                s[j] = h[433 + j];
            s[h[432]] = 0;
            if (!visit(ctx, s, t == 2, get(h, 81)))
                return 2;
            n = get(h, 124);
        }
    }
    return 1;
}
int adf_mkdir(adf174 *d, const char *p)
{
    char parentpath[128];
    unsigned len = length(p), split = 0;
    if (!len || len >= sizeof parentpath)
        return 0;
    for (unsigned i = 0; i < len; i++)
        if (p[i] == '/')
            split = i + 1;
    for (unsigned i = 0; i < split; i++)
        parentpath[i] = p[i];
    parentpath[split] = 0;
    const char *s = p + split;
    if (!name_ok(s))
        return 0;
    unsigned char r[512], b[512], map[512], h[512];
    unsigned parent;
    if (!d || !d->write || !adf_probe(d) || !root(d, r) || !resolve(d, parentpath, &parent, b) ||
        lookup(d, parent, b, s) != 0)
        return 0;
    unsigned bm = get(r, 79);
    if (!d->read(d->ctx, bm, map) || sum(map) || freebit(map, ADF_ROOT) || freebit(map, bm) ||
        freebit(map, parent))
        return 0;
    unsigned n;
    for (n = 2; n < ADF_BLOCKS; n++)
        if (freebit(map, n))
            break;
    if (n == ADF_BLOCKS)
        return 0;
    /* Mark bitmap invalid before writes. An interrupted update is detectable. */
    put(r, 78, 0);
    fix(r, 5);
    if (!d->write(d->ctx, ADF_ROOT, r))
        return 0;
    zero(h);
    put(h, 0, 2);
    put(h, 1, n);
    put(h, 124, get(b, 6 + hash(s)));
    put(h, 125, parent);
    put(h, 127, 2);
    name_put(h, s);
    fix(h, 5);
    if (!d->write(d->ctx, n, h))
        return 0;
    bit(map, n, 0);
    fix(map, 0);
    if (!d->write(d->ctx, bm, map))
        return 0;
    put(b, 6 + hash(s), n);
    if (parent == ADF_ROOT)
    {
        put(b, 78, 0xffffffffu);
        fix(b, 5);
        return d->write(d->ctx, parent, b);
    }
    fix(b, 5);
    if (!d->write(d->ctx, parent, b))
        return 0;
    put(r, 78, 0xffffffffu);
    fix(r, 5);
    return d->write(d->ctx, ADF_ROOT, r);
}

/* OFS data blocks: type 8, header key, sequence, payload size, next, checksum. */
int adf_read_file(adf174 *d, const char *p, int (*visit)(void *, const unsigned char *, unsigned),
                  void *ctx)
{
    char parentpath[128];
    unsigned len = length(p), split = 0;
    if (!visit || !len || len >= sizeof parentpath || !adf_probe(d))
        return 0;
    for (unsigned i = 0; i < len; i++)
        if (p[i] == '/')
            split = i + 1;
    for (unsigned i = 0; i < split; i++)
        parentpath[i] = p[i];
    parentpath[split] = 0;
    if (!name_ok(p + split))
        return 0;
    unsigned char h[512];
    unsigned parent;
    if (!resolve(d, parentpath, &parent, h))
        return 0;
    int id = lookup(d, parent, h, p + split);
    if (id <= 0 || !header(d, (unsigned)id, h) || get(h, 127) != 0xfffffffdu)
        return 0;
    unsigned remaining = get(h, 81), n = get(h, 4), seq = 1;
    if (remaining > ADF_BLOCKS * 488u)
        return 0;
    while (remaining)
    {
        if (!block(n) || seq >= ADF_BLOCKS || !d->read(d->ctx, n, h) || sum(h) || get(h, 0) != 8 ||
            get(h, 1) != (unsigned)id || get(h, 2) != seq++)
            return 0;
        unsigned bytes = get(h, 3);
        if (!bytes || bytes > 488 || bytes > remaining)
            return 0;
        n = get(h, 4);
        remaining -= bytes;
        if ((remaining && !n) || (!remaining && n) || !visit(ctx, h + 24, bytes))
            return 0;
    }
    return n == 0;
}

/* The preflight freezes the original tree as block identities, not paths.
 * A destination inside the source therefore never enters the traversal. */
typedef struct
{
    uint16_t old, parent, new_id;
} node177;
typedef struct
{
    node177 node[ADF_BLOCKS];
    unsigned count, required;
    unsigned char seen[220], map[512];
    unsigned bitmap;
} tree177;
static int split177(adf174 *d, const char *p, unsigned *parent, unsigned *id, unsigned char *h)
{
    char path[128];
    unsigned n = length(p), split = 0;
    if (!n || n >= sizeof path)
        return 0;
    for (unsigned i = 0; i < n; i++)
        if (p[i] == '/')
            split = i + 1;
    for (unsigned i = 0; i < split; i++)
        path[i] = p[i];
    path[split] = 0;
    if (!name_ok(p + split) || !resolve(d, path, parent, h))
        return 0;
    int i = lookup(d, *parent, h, p + split);
    if (i <= 0 || !header(d, (unsigned)i, h))
        return 0;
    *id = (unsigned)i;
    return 1;
}
static int mark177(tree177 *t, unsigned n)
{
    if (!block(n) || n == ADF_ROOT || n == t->bitmap || freebit(t->map, n) ||
        (t->seen[n / 8] & (1u << (n % 8))))
        return 0;
    t->seen[n / 8] |= 1u << (n % 8);
    return 1;
}
static void name_get177(const unsigned char *b, char *s)
{
    unsigned n = b[432];
    for (unsigned i = 0; i < n; i++)
        s[i] = b[433 + i];
    s[n] = 0;
}
static int collect177(adf174 *d, const char *p, tree177 *t, unsigned *parent, int deleting)
{
    unsigned char h[512], b[512];
    unsigned id;
    if (!adf_probe(d) || !root(d, h))
        return 0;
    t->bitmap = get(h, 79);
    if (!d->read(d->ctx, t->bitmap, t->map) || !split177(d, p, parent, &id, h))
        return 0;
    t->count = 1;
    t->required = 0;
    for (unsigned i = 0; i < sizeof t->seen; i++)
        t->seen[i] = 0;
    if (!mark177(t, id))
        return 0;
    t->node[0] = (node177){(uint16_t)id, 0, 0};
    for (unsigned i = 0; i < t->count; i++)
    {
        unsigned n = t->node[i].old;
        if (!header(d, n, h) || get(h, 1) != n || get(h, 117) || get(h, 118) ||
            (deleting && (get(h, 80) & 1u)))
            return 0;
        char name[31];
        name_get177(h, name);
        if (!name_ok(name))
            return 0;
        t->required++;
        unsigned type = get(h, 127);
        if (type == 2)
        {
            for (unsigned k = 6; k < 78; k++)
            {
                unsigned q = get(h, k);
                while (q)
                {
                    if (t->count == ADF_BLOCKS || !mark177(t, q) || !header(d, q, b) ||
                        get(b, 1) != q || get(b, 125) != n)
                        return 0;
                    char child[31];
                    name_get177(b, child);
                    if (!name_ok(child) || hash(child) != k - 6 || lookup(d, n, h, child) != (int)q)
                        return 0;
                    t->node[t->count++] = (node177){(uint16_t)q, (uint16_t)i, 0};
                    q = get(b, 124);
                }
            }
        }
        else if (type == 0xfffffffdu)
        {
            unsigned q = get(h, 4), remaining = get(h, 81), seq = 0;
            if (remaining > ADF_BLOCKS * 488u)
                return 0;
            while (remaining)
            {
                if (!mark177(t, q) || !d->read(d->ctx, q, b) || sum(b) || get(b, 0) != 8 ||
                    get(b, 1) != n || get(b, 2) != ++seq)
                    return 0;
                unsigned size = get(b, 3);
                if (!size || size > 488 || size > remaining)
                    return 0;
                remaining -= size;
                q = get(b, 4);
                t->required++;
            }
            if (q)
                return 0;
            q = get(h, 126);
            while (q)
            {
                if (!mark177(t, q) || !d->read(d->ctx, q, b) || sum(b) || get(b, 0) != 16 ||
                    get(b, 1) != q || get(b, 125) != n || get(b, 127) != 0xfffffffdu)
                    return 0;
                q = get(b, 126);
            }
            if (seq)
                t->required += (seq - 1) / 72;
        }
        else
            return 0;
    }
    return 1;
}
static unsigned allocate177(unsigned char *map)
{
    for (unsigned n = 2; n < ADF_BLOCKS; n++)
        if (freebit(map, n))
        {
            bit(map, n, 0);
            return n;
        }
    return 0;
}
static int write177(adf174 *d, unsigned n, unsigned char *b)
{
    fix(b, 5);
    return d->write(d->ctx, n, b);
}
static int unique177(adf174 *d, unsigned parent, unsigned char *b, char *name)
{
    int q = lookup(d, parent, b, name);
    if (q == 0)
        return 1;
    if (q < 0)
        return 0;
    char base[31];
    unsigned l = length(name);
    for (unsigned i = 0; i <= l; i++)
        base[i] = name[i];
    for (unsigned k = 1; k < ADF_BLOCKS; k++)
    {
        char digits[4];
        unsigned m = 0, v = k;
        do
        {
            digits[m++] = (char)('0' + v % 10);
            v /= 10;
        } while (v);
        unsigned prefix = l;
        if (prefix + m + 1 > 30)
            prefix = 30 - m - 1;
        for (unsigned j = 0; j < prefix; j++)
            name[j] = base[j];
        name[prefix++] = '.';
        while (m)
            name[prefix++] = digits[--m];
        name[prefix] = 0;
        q = lookup(d, parent, b, name);
        if (!q)
            return 1;
        if (q < 0)
            return 0;
    }
    return 0;
}
static int clone_file177(adf174 *src, adf174 *dst, unsigned old, unsigned id, unsigned char *h,
                         unsigned char *map)
{
    uint16_t ids[ADF_BLOCKS], ext[25];
    unsigned char b[512];
    unsigned q = get(h, 4), n = 0, e = 0;
    while (q)
    {
        if (n == ADF_BLOCKS || !src->read(src->ctx, q, b))
            return 0;
        unsigned a = allocate177(map);
        if (!a)
            return 0;
        ids[n++] = (uint16_t)a;
        q = get(b, 4);
    }
    for (unsigned j = 72; j < n; j += 72)
    {
        unsigned a = allocate177(map);
        if (!a || e >= 25)
            return 0;
        ext[e++] = (uint16_t)a;
    }
    q = get(h, 4);
    for (unsigned j = 0; j < n; j++)
    {
        if (!src->read(src->ctx, q, b) || get(b, 1) != old)
            return 0;
        q = get(b, 4);
        put(b, 1, id);
        put(b, 4, j + 1 < n ? ids[j + 1] : 0);
        if (!write177(dst, ids[j], b))
            return 0;
    }
    put(h, 2, n < 72 ? n : 72);
    put(h, 4, n ? ids[0] : 0);
    put(h, 126, e ? ext[0] : 0);
    for (unsigned j = 0; j < 72; j++)
        put(h, 77 - j, j < n ? ids[j] : 0);
    for (unsigned j = 0; j < e; j++)
    {
        zero(b);
        unsigned start = 72 * (j + 1), count = n - start;
        if (count > 72)
            count = 72;
        put(b, 0, 16);
        put(b, 1, ext[j]);
        put(b, 2, count);
        for (unsigned k = 0; k < count; k++)
            put(b, 77 - k, ids[start + k]);
        put(b, 125, id);
        put(b, 126, j + 1 < e ? ext[j + 1] : 0);
        put(b, 127, 0xfffffffdu);
        if (!write177(dst, ext[j], b))
            return 0;
    }
    return 1;
}
int adf_clone(adf174 *src, const char *path, adf174 *dst, const char *target)
{
    tree177 t;
    unsigned parent, ignored;
    unsigned char r[512], map[512], h[512], b[512];
    if (!dst || !dst->write || !collect177(src, path, &t, &ignored, 0) || !adf_probe(dst) ||
        !root(dst, r) || !resolve(dst, target, &parent, b))
        return 0;
    unsigned bm = get(r, 79);
    if (!dst->read(dst->ctx, bm, map) || freebit(map, parent))
        return 0;
    unsigned available = 0;
    for (unsigned n = 2; n < ADF_BLOCKS; n++)
        available += freebit(map, n);
    if (available < t.required)
        return 0;
    if (!header(src, t.node[0].old, h))
        return 0;
    char top[31];
    name_get177(h, top);
    if (!unique177(dst, parent, b, top))
        return 0;
    for (unsigned i = 0; i < t.count; i++)
    {
        unsigned n = allocate177(map);
        if (!n)
            return 0;
        t.node[i].new_id = (uint16_t)n;
    }
    /* Invalidate the bitmap before publication; on failure never pretend the
  * disk is consistent. No destination entry is replaced. */
    put(r, 78, 0);
    if (!write177(dst, ADF_ROOT, r))
        return 0;
    for (unsigned i = 0; i < t.count; i++)
    {
        unsigned old = t.node[i].old, id = t.node[i].new_id,
                 p = i ? t.node[t.node[i].parent].new_id : parent;
        if (!header(src, old, h) || !header(dst, p, b))
            return 0;
        char name[31];
        if (i)
            name_get177(h, name);
        else
        {
            unsigned j = 0;
            do
            {
                name[j] = top[j];
            } while (top[j++]);
        }
        if (lookup(dst, p, b, name) != 0)
            return 0;
        put(h, 1, id);
        put(h, 124, get(b, 6 + hash(name)));
        put(h, 125, p);
        for (unsigned j = 432; j < 464; j++)
            h[j] = 0;
        name_put(h, name);
        if (get(h, 127) == 2)
        {
            for (unsigned j = 6; j < 78; j++)
                put(h, j, 0);
        }
        else if (!clone_file177(src, dst, old, id, h, map))
            return 0;
        if (!write177(dst, id, h))
            return 0;
        put(b, 6 + hash(name), id);
        if (!write177(dst, p, b))
            return 0;
    }
    fix(map, 0);
    if (!dst->write(dst->ctx, bm, map) || !header(dst, ADF_ROOT, r))
        return 0;
    put(r, 78, 0xffffffffu);
    return write177(dst, ADF_ROOT, r);
}
int adf_inside(adf174 *d, const char *path, const char *target)
{
    unsigned p, id, n;
    unsigned char h[512];
    if (!split177(d, path, &p, &id, h) || !resolve(d, target, &n, h))
        return -1;
    for (unsigned i = 0; i < ADF_BLOCKS; i++)
    {
        if (n == id)
            return 1;
        if (n == ADF_ROOT)
            return 0;
        n = get(h, 125);
        if (!header(d, n, h))
            return -1;
    }
    return -1;
}
int adf_remove(adf174 *d, const char *path)
{
    tree177 t;
    unsigned parent;
    unsigned char r[512], b[512], h[512];
    if (!d || !d->write || !collect177(d, path, &t, &parent, 1) || !root(d, r) ||
        !header(d, parent, b) || !header(d, t.node[0].old, h))
        return 0;
    char name[31];
    name_get177(h, name);
    unsigned n = get(b, 6 + hash(name)), prev = 0, id = t.node[0].old, next = get(h, 124);
    for (unsigned i = 0; n && n != id && i < ADF_BLOCKS; i++)
    {
        if (!header(d, n, h) || get(h, 125) != parent)
            return 0;
        prev = n;
        n = get(h, 124);
    }
    if (n != id)
        return 0;
    put(r, 78, 0);
    if (!write177(d, ADF_ROOT, r))
        return 0;
    if (prev)
    {
        if (!header(d, prev, b))
            return 0;
        put(b, 124, next);
        if (!write177(d, prev, b))
            return 0;
    }
    else
    {
        if (parent == ADF_ROOT)
            put(b, 78, 0);
        put(b, 6 + hash(name), next);
        if (!write177(d, parent, b))
            return 0;
    }
    for (unsigned k = 2; k < ADF_BLOCKS; k++)
        if (t.seen[k / 8] & (1u << (k % 8)))
            bit(t.map, k, 1);
    fix(t.map, 0);
    if (!d->write(d->ctx, t.bitmap, t.map) || !header(d, ADF_ROOT, r))
        return 0;
    put(r, 78, 0xffffffffu);
    return write177(d, ADF_ROOT, r);
}

int adf_space(adf174 *d, unsigned *free_blocks, unsigned *total_blocks)
{
    unsigned char r[512], map[512];
    if (!free_blocks || !total_blocks || !adf_probe(d) || !root(d, r) ||
        !d->read(d->ctx, get(r, 79), map))
        return 0;
    /* Count allocation units, not filename bytes: every directory header
  * consumes one 512-byte block. Boot, root and bitmap are excluded from
  * user capacity; mkdir/delete/copy update this same on-disk bitmap. */
    unsigned n = 0;
    for (unsigned i = 2; i < ADF_BLOCKS; i++)
        n += freebit(map, i);
    *free_blocks = n;
    *total_blocks = ADF_BLOCKS - 4;
    return 1;
}
