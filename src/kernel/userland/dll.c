#include "dll.h"
#ifdef REDE_KMOD91
#include "../kmod/dispatch.h"
#define PE_EXPORT91 static_export91
#define PE_BIND91 static_bind91
#else
#define PE_EXPORT91 ul_module_export
#define PE_BIND91 ul_module_bind
#endif
static void zero(void *p, ul32 n)
{
    ul8 *q = p;
    while (n--)
        *q++ = 0;
}
static unsigned up(unsigned c)
{
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}
static int same(const char *a, const char *b, int fold)
{
    while (*a && *b)
    {
        if ((fold ? up((ul8)*a) : (ul8)*a) != (fold ? up((ul8)*b) : (ul8)*b))
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}
static const char *str_at(const ul_pe *p, const ul8 *m, ul32 r)
{
    ul32 i;
    for (i = 0; i < 512; i++)
    {
        if (r > 0xffffffffu - i || !ul_pe_range(p, r + i, 1))
            return 0;
        if (!m[r + i])
            return (const char *)m + r;
    }
    return 0;
}
static ul32 g16(const ul8 *p)
{
    return (ul32)p[0] | ((ul32)p[1] << 8);
}
void ul_modules_init(ul_modules *t)
{
    zero(t, sizeof(*t));
}
ul_module *ul_module_get(ul_modules *t, const char *n)
{
    ul32 i;
    if (!n || !*n)
        return 0;
    for (i = 0; i < UL_MODULE_LIMIT; i++)
        if (t->slots[i].refs && same(t->slots[i].name, n, 1))
            return &t->slots[i];
    return 0;
}
int PE_EXPORT91(const ul_module *s, const char *name, ul32 ord, ul32 *out)
{
    const ul_pe *p = &s->pe;
    const ul8 *m = s->image, *e;
    ul32 r = p->dir[0][0], z = p->dir[0][1], nf, nn, ft, nt, ot, k, i, base;
    if (!s->refs || !out || z < 40)
        return 0;
    e = m + r;
    base = ul_get32(e + 16);
    nf = ul_get32(e + 20);
    nn = ul_get32(e + 24);
    ft = ul_get32(e + 28);
    nt = ul_get32(e + 32);
    ot = ul_get32(e + 36);
    if (!nf || nf > 65536 || nn > 65536 || !ul_pe_range(p, ft, nf * 4))
        return 0;
    if (name)
    {
        if (!nn || !ul_pe_range(p, nt, nn * 4) || !ul_pe_range(p, ot, nn * 2))
            return 0;
        for (i = 0; i < nn; i++)
        {
            const char *n = str_at(p, m, ul_get32(m + nt + i * 4));
            if (!n)
                return 0;
            if (same(n, name, 0))
                break;
        }
        if (i == nn)
            return 0;
        k = g16(m + ot + i * 2);
    }
    else
    {
        if (ord < base)
            return 0;
        k = ord - base;
    }
    if (k >= nf)
        return 0;
    k = ul_get32(m + ft + k * 4);
    if (!k || !ul_pe_range(p, k, 1) || (k >= r && k - r < z))
        return 0;
    *out = s->base + k;
    return 1;
}
static int release(ul_modules *t, ul32 i)
{
    ul_module *s = &t->slots[i];
    ul32 mask;
    if (!s->refs)
        return 0;
    if (--s->refs)
        return 1;
    mask = s->deps;
    zero(s, sizeof(*s));
    ul_module_unbind(t, mask);
    return 1;
}
void ul_module_unbind(ul_modules *t, ul32 mask)
{
    ul32 i;
    for (i = 0; i < UL_MODULE_LIMIT; i++)
        if (mask & (1u << i))
            release(t, i);
}
int PE_BIND91(ul_modules *t, const ul_pe *p, ul8 *m, ul32 *out)
{
    ul32 r = p->dir[1][0], z = p->dir[1][1], i, mask = 0;
    if (!out)
        return 0;
    *out = 0;
    if (!r)
        return 1;
    for (i = 0; i + 20 <= z; i += 20)
    {
        ul8 *d = m + r + i;
        ul32 ilt = ul_get32(d), nr = ul_get32(d + 12), iat = ul_get32(d + 16), j, bit;
        const char *n;
        ul_module *s;
        if (!ilt && !nr && !iat && !ul_get32(d + 4) && !ul_get32(d + 8))
        {
            *out = mask;
            return 1;
        }
        if (!nr || !iat || ul_get32(d + 4) || ul_get32(d + 8))
            goto bad;
        n = str_at(p, m, nr);
        if (!n || (s = ul_module_get(t, n)) == 0)
            goto bad;
        bit = 1u << (unsigned)(s - t->slots);
        if (!(mask & bit))
        {
            if (s->refs == 0xffffffffu)
                goto bad;
            s->refs++;
            mask |= bit;
        }
        if (!ilt)
            ilt = iat;
        for (j = 0; j < 65536; j++)
        {
            ul32 a, b, v, addr;
            if (ilt > 0xffffffffu - j * 4 || iat > 0xffffffffu - j * 4)
                goto bad;
            a = ilt + j * 4;
            b = iat + j * 4;
            if (!ul_pe_range(p, a, 4) || !ul_pe_range(p, b, 4))
                goto bad;
            v = ul_get32(m + a);
            if (!v)
                break;
            if (v & 0x80000000u)
            {
                if (v & 0x7fff0000u || !ul_module_export(s, 0, v & 65535, &addr))
                    goto bad;
            }
            else
            {
                const char *sym;
                if (!ul_pe_range(p, v, 2) || (sym = str_at(p, m, v + 2)) == 0 ||
                    !ul_module_export(s, sym, 0, &addr))
                    goto bad;
            }
            ul_put32(m + b, addr);
        }
        if (j == 65536)
            goto bad;
    }
bad:
    ul_module_unbind(t, mask);
    return 0;
}
ul_module *ul_module_load(ul_modules *t, const char *n, const ul8 *f, ul32 len, ul8 *m, ul32 cap,
                          ul32 base)
{
    ul_module *s;
    ul_pe p;
    ul32 i, j, mask;
    if (!n || !*n)
        return 0;
    for (j = 0; n[j]; j++)
    {
        if (j >= UL_MODULE_NAME - 1 || n[j] == '/' || n[j] == '\\' || n[j] == ':')
            return 0;
    }
    s = ul_module_get(t, n);
    if (s)
    {
        if (s->refs == 0xffffffffu)
            return 0;
        s->refs++;
        return s;
    }
    if (!ul_pe_parse(f, len, &p) || !(p.flags & UL_DLL) || ul_pe_packed120(&p, f))
        return 0;
    if (!base)
        base = p.base;
    if (base < UL_USER_LOW || base >= UL_USER_HIGH || p.size > UL_USER_HIGH - base)
        return 0;
    s = 0;
    for (i = 0; i < UL_MODULE_LIMIT; i++)
    {
        ul_module *a = &t->slots[i];
        if (!a->refs)
        {
            if (!s)
                s = a;
        }
        else if (base < a->base + a->pe.size && a->base < base + p.size)
            return 0;
    }
    if (!s || !ul_pe_map(f, len, &p, m, cap, base) || !ul_module_bind(t, &p, m, &mask))
        return 0;
    for (i = 0; i <= j; i++)
        s->name[i] = n[i];
    s->pe = p;
    s->image = m;
    s->base = base;
    s->refs = 1;
    s->deps = mask;
    return s;
}
int ul_module_free(ul_modules *t, ul_module *s)
{
    ul32 i;
    for (i = 0; i < UL_MODULE_LIMIT; i++)
        if (s == &t->slots[i])
            return release(t, i);
    return 0;
}

#ifdef REDE_KMOD91
int ul_module_export(const ul_module *m, const char *n, ul32 ord, ul32 *out)
{
    const pe_service91 *s = pe_dispatch91_acquire();
    if (!s)
        return static_export91(m, n, ord, out);
    int r = s->user_export(m, n, ord, out);
    pe_dispatch91_release();
    return r;
}
int ul_module_bind(ul_modules *t, const ul_pe *p, ul8 *m, ul32 *out)
{
    const pe_service91 *s = pe_dispatch91_acquire();
    if (!s)
        return static_bind91(t, p, m, out);
    int r = s->user_bind(t, p, m, out);
    pe_dispatch91_release();
    return r;
}
#endif
