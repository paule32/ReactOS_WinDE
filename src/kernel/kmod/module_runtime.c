#include "module_runtime.h"
static uint32_t rd(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static unsigned w(const unsigned char *p)
{
    return p[0] | (unsigned)p[1] << 8;
}
static int eq(const char *a, const char *b)
{
    while (*a && *b)
    {
        char x = *a++, y = *b++;
        if (x >= 'A' && x <= 'Z')
            x += 32;
        if (y >= 'A' && y <= 'Z')
            y += 32;
        if (x != y)
            return 0;
    }
    return *a == *b;
}
static const unsigned char *rva(const kmod_image91 *m, uint32_t a, size_t n, unsigned flags)
{
    const unsigned char *p = m->raw;
    for (unsigned i = 0; i < m->info.count; i++)
    {
        const unsigned char *s = p + m->info.sections + 40 * i;
        uint32_t v = rd(s + 12), z = rd(s + 16);
        if (a >= v && a - v <= z && n <= z - (a - v) && (rd(s + 36) & flags) == flags)
            return p + rd(s + 20) + (a - v);
    }
    return 0;
}
static int name(kmod_image91 *m, uint32_t a, char *out)
{
    for (unsigned i = 0; i < KMOD_NAME91; i++)
    {
        if (a > UINT32_MAX - i)
            return -1;
        const unsigned char *p = rva(m, a + i, 1, 0x40000000);
        if (!p)
            return -1;
        unsigned c = *p;
        out[i] = (char)c;
        if (!c)
            return i ? 0 : -1;
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return -1;
    }
    return -1;
}
static int start(void *ctx)
{
    kmod_image91 *m = ctx;
    void *p = m->mem.alloc(m->mem.ctx, m->info.size);
    if (!p)
        return -1;
    if ((uintptr_t)p > UINT32_MAX ||
        pe_map(m->raw, m->length, p, m->info.size, (uint32_t)(uintptr_t)p))
        goto fail;
    const unsigned char *raw = m->raw;
    if (m->mem.protect(m->mem.ctx, p, m->info.size, 0))
        goto fail;
    if (m->mem.protect(m->mem.ctx, p, m->info.headers, 1))
        goto fail;
    for (unsigned i = 0; i < m->info.count; i++)
    {
        const unsigned char *s = raw + m->info.sections + i * 40;
        unsigned f = rd(s + 36), n = rd(s + 8), r = rd(s + 16);
        if (r > n)
            n = r;
        unsigned prot = ((f >> 30) & 1) | ((f >> 30) & 2) | ((f >> 27) & 4);
        if (n && m->mem.protect(m->mem.ctx, (unsigned char *)p + rd(s + 12), n, prot))
            goto fail;
    }
    if (((int (*)(const void *, unsigned))((unsigned char *)p + m->init))(m->api, m->handle))
        goto fail;
    m->image = p;
    return 0;
fail:
    m->mem.free(m->mem.ctx, p, m->info.size);
    return -1;
}
static int stop(void *ctx)
{
    kmod_image91 *m = ctx;
    if (!m->image)
        return -1;
    if (((int (*)(void))((unsigned char *)m->image + m->stop))())
        return -1;
    m->mem.free(m->mem.ctx, m->image, m->info.size);
    m->image = 0;
    return 0;
}
int kmod_image_register91(kmod_runtime91 *r, const void *raw, size_t n)
{
    if (!r || !r->memory.alloc || !r->memory.free || !r->memory.protect ||
        r->manager.count >= KMOD_MAX)
        return -1;
    unsigned id = r->manager.count;
    kmod_image91 *m = &r->images[id];
    *m = (kmod_image91){0};
    m->raw = raw;
    m->length = n;
    m->mem = r->memory;
    m->api = r->api;
    m->handle = id;
    if (pe_inspect(raw, n, &m->info) || (m->info.type != PE_KMOD && m->info.type != PE_SYS) ||
        m->info.size > 16u * 1024 * 1024)
        return -1;
    const unsigned char *p = raw, *opt = p + rd(p + 60) + 24, *h = 0;
    unsigned os = w(opt - 4);
    if (rd(opt + 32) != 4096 || m->info.size % 4096 || m->info.headers > 4096)
        return -1;
    /* Bootstrap accepts only import-free, TLS-free trusted modules. */
    unsigned dirs = rd(opt + 92);
    if (dirs > (os - 96) / 8)
        return -1;
    for (unsigned j = 0; j < dirs; j++)
        if (j != 5 && (rd(opt + 96 + j * 8) || rd(opt + 100 + j * 8)))
            return -1;
    for (unsigned i = 0; i < m->info.count; i++)
    {
        const unsigned char *s = p + m->info.sections + i * 40;
        unsigned f = rd(s + 36), v = rd(s + 12), z = rd(s + 8), rs = rd(s + 16);
        if (rs > z)
            z = rs;
        if (v % 4096 || v < 4096 || z > m->info.size - v || ((f & 0xa0000000) == 0xa0000000))
            return -1;
        if (s[0] == '.' && s[1] == 'k' && s[2] == 'm' && s[3] == 'o' && s[4] == 'd' && !s[5] &&
            !s[6] && !s[7])
        {
            if (h)
                return -1;
            h = p + rd(s + 20);
        }
    }
    if (!h || w(h + 14) != 0 || rd(h + 8) != (unsigned)m->info.type)
        return -1;
    m->init = rd(h + 32);
    m->stop = rd(h + 36);
    if (!rva(m, m->init, 1, 0x20000000) || !rva(m, m->stop, 1, 0x20000000) ||
        name(m, rd(h + 40), m->name))
        return -1;
    for (unsigned i = 0; i < 4; i++)
        m->version[i] = w(h + 16 + i * 2);
    kmod91 s = {0};
    s.name = m->name;
    s.start = start;
    s.stop = stop;
    s.ctx = m;
    unsigned count = rd(h + 48), a = rd(h + 44);
    if (count > KMOD_DEPS)
        return -1;
    if (count)
    {
        const unsigned char *d = rva(m, a, count * 4, 0x40000000);
        if (!d)
            return -1;
        for (unsigned i = 0; i < count; i++)
        {
            if (name(m, rd(d + 4 * i), m->deps[i]))
                return -1;
            for (unsigned j = 0; j < i; j++)
                if (eq(m->deps[i], m->deps[j]))
                    return -1;
            s.deps[i] = m->deps[i];
        }
    }
    return kmod_register91(&r->manager, &s);
}
static char *append(char *p, const char *s)
{
    while (*s)
        *p++ = *s++;
    *p = 0;
    return p;
}
static char *num(char *p, unsigned n)
{
    char b[10];
    unsigned i = 0;
    do
    {
        b[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i)
        *p++ = b[--i];
    *p = 0;
    return p;
}
int kmod_command91(kmod_runtime91 *r, const char *c, const char *a,
                   void (*out)(void *, const char *), void *ctx)
{
    if (!r || !c || !a || !out)
        return 0;
    int list = eq(c, "modlist") || eq(c, "drvlist"), info = eq(c, "modinfo") || eq(c, "peinfo"),
        deps = eq(c, "moddeps"), load = eq(c, "modload") || eq(c, "modstart"),
        unload = eq(c, "modunload") || eq(c, "modstop");
    if (!(list || info || deps || load || unload))
        return 0;
    int drivers = eq(c, "drvlist");
    if (drivers)
    {
        int found = 0;
        for (unsigned i = 0; i < r->manager.count; i++)
            if (r->images[i].info.type == PE_SYS)
                found = 1;
        if (!found)
        {
            out(ctx, "No SYS drivers managed by KMOD runtime");
            return 1;
        }
    }
    int id = -1;
    for (unsigned i = 0; i < r->manager.count; i++)
        if (eq(a, r->manager.slots[i].name))
            id = (int)i;
    if (!list && id < 0)
    {
        out(ctx, "Module not registered");
        return 1;
    }
    if (load || unload)
    {
        int v = load ? kmod_load91(&r->manager, (unsigned)id)
                     : kmod_unload91(&r->manager, (unsigned)id);
        out(ctx, v ? "Module operation failed" : "OK");
        return 1;
    }
    for (unsigned i = 0; i < r->manager.count; i++)
    {
        if ((!list && i != (unsigned)id) || (drivers && r->images[i].info.type != PE_SYS))
            continue;
        kmod91 *s = &r->manager.slots[i];
        if (deps)
        {
            unsigned count = 0;
            for (unsigned j = 0; j < KMOD_DEPS; j++)
                if (s->deps[j])
                {
                    out(ctx, s->deps[j]);
                    count++;
                }
            if (!count)
                out(ctx, "No dependencies");
            continue;
        }
        char b[192];
        char *p = append(b, s->name);
        p = append(p, s->state == 2 ? " RUNNING refs=" : " STOPPED refs=");
        p = num(p, s->refs);
        p = append(p, " pins=");
        p = num(p, s->pins);
        if (info)
        {
            kmod_image91 *m = &r->images[i];
            p = append(p, " PE32 type=");
            p = num(p, m->info.type);
            p = append(p, " ABI=1.0 version=");
            for (unsigned j = 0; j < 4; j++)
            {
                if (j)
                    p = append(p, ".");
                p = num(p, m->version[j]);
            }
        }
        out(ctx, b);
    }
    return 1;
}
