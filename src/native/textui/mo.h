#ifndef REDE_MO30_H
#define REDE_MO30_H
/* GNU MO revision 0, either byte order. Views refer to immutable file bytes.
 * No hash table needed: lookup works with unsorted catalogs too. */
struct mo_string
{
    const u8 *p;
    u32 n;
};
struct mo_catalog
{
    const u8 *p;
    u32 size, count, ids, translations;
    int big;
};
static u32 mo_word(const u8 *p, int big)
{
    if (big)
        return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}
static int mo_range(u32 off, u32 n, u32 size)
{
    return off <= size && n <= size - off;
}
static int mo_record(const struct mo_catalog *m, u32 table, u32 i, struct mo_string *v)
{
    if (i >= m->count)
        return 0;
    const u8 *r = m->p + table + i * 8;
    u32 n = mo_word(r, m->big), off = mo_word(r + 4, m->big);
    if (!mo_range(off, n, m->size) || n == m->size - off || m->p[off + n])
        return 0;
    v->p = m->p + off;
    v->n = n;
    return 1;
}
static int mo_equal(struct mo_string a, struct mo_string b)
{
    if (a.n != b.n)
        return 0;
    for (u32 i = 0; i < a.n; i++)
        if (a.p[i] != b.p[i])
            return 0;
    return 1;
}
static int mo_open(struct mo_catalog *m, const u8 *p, u32 size)
{
    m->p = 0;
    m->count = 0;
    if (!p || size < 28)
        return 0;
    u32 magic = mo_word(p, 0);
    if (magic != 0x950412deu && magic != 0xde120495u)
        return 0;
    int big = magic == 0xde120495u;
    if (mo_word(p + 4, big) != 0)
        return 0;
    u32 n = mo_word(p + 8, big), ids = mo_word(p + 12, big), tr = mo_word(p + 16, big);
    if (n > size / 8 || !mo_range(ids, n * 8, size) || !mo_range(tr, n * 8, size))
        return 0;
    u32 hn = mo_word(p + 20, big), ho = mo_word(p + 24, big);
    if (hn && (hn > size / 4 || !mo_range(ho, hn * 4, size)))
        return 0;
    struct mo_catalog c = {p, size, n, ids, tr, big};
    struct mo_string a, b;
    for (u32 i = 0; i < n; i++)
        if (!mo_record(&c, ids, i, &a) || !mo_record(&c, tr, i, &b))
            return 0;
    *m = c;
    return 1;
}
static int mo_lookup(const struct mo_catalog *m, struct mo_string key, struct mo_string *value)
{
    if (!m->p)
        return 0;
    for (u32 i = 0; i < m->count; i++)
    {
        struct mo_string a;
        if (mo_record(m, m->ids, i, &a) && mo_equal(a, key))
            return mo_record(m, m->translations, i, value);
    }
    return 0;
}
#endif
