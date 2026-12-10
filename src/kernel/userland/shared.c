#include "shared.h"
#define P 1u
#define W 2u
#define U 4u
#define ADDR 0xfffff000u
static ul32 allocpage(void *c)
{
    ul_shared50 *s = c;
    return s->original.page_alloc(s->original.ctx);
}
static void freepage(void *c, ul32 p)
{
    ul_shared50 *s = c;
    for (ul32 i = 0; i < UL_SHARED_LIMIT; i++)
    {
        ul_shared_page50 *a = &s->pages[i];
        if (a->refs && a->phys == p)
        {
            if (--a->refs)
                return;
            *a = (ul_shared_page50){0};
            break;
        }
    }
    s->original.page_free(s->original.ctx, p);
}
static void *physical(void *c, ul32 p)
{
    ul_shared50 *s = c;
    return s->original.phys(s->original.ctx, p);
}
static void *allocate(void *c, ul32 n)
{
    ul_shared50 *s = c;
    return s->original.alloc(s->original.ctx, n);
}
static void release(void *c, void *p)
{
    ul_shared50 *s = c;
    s->original.release(s->original.ctx, p);
}
int ul_shared_init50(ul_shared50 *s, const ul_platform43 *p)
{
    ul_backend b;
    if (!s || !p || !ul_platform_backend((ul_platform43 *)p, &b))
        return 0;
    *s = (ul_shared50){0};
    s->original = *p;
    s->platform =
        (ul_platform43){s, p->kernel_dir, allocpage, freepage, physical, allocate, release};
    return ul_platform_backend(&s->platform, &s->backend);
}
static ul32 hash(const ul8 *p)
{
    ul32 h = 2166136261u;
    for (ul32 i = 0; i < 4096; i++)
        h = (h ^ p[i]) * 16777619u;
    return h;
}
static int same(const ul8 *a, const ul8 *b)
{
    if (!a || !b)
        return 0;
    for (ul32 i = 0; i < 4096; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
static ul32 *pte(ul_shared50 *s, ul32 space, ul32 va)
{
    ul32 *d = physical(s, space), *pt;
    if (!d || va < UL_USER_LOW || va >= UL_USER_HIGH || (d[va >> 22] & (P | U)) != (P | U) ||
        (d[va >> 22] & 128u))
        return 0;
    pt = physical(s, d[va >> 22] & ADDR);
    return pt ? &pt[(va >> 12) & 1023] : 0;
}
static int share(ul_shared50 *s, ul32 *e)
{
    ul32 p, h;
    ul8 *bytes;
    ul_shared_page50 *empty = 0;
    if (!e || (*e & (P | W | U)) != (P | U))
        return 0;
    p = *e & ADDR;
    bytes = physical(s, p);
    if (!bytes)
        return 0;
    h = hash(bytes);
    for (ul32 i = 0; i < UL_SHARED_LIMIT; i++)
    {
        ul_shared_page50 *a = &s->pages[i];
        if (!a->refs)
        {
            if (!empty)
                empty = a;
            continue;
        }
        if (a->phys == p)
            return 0;
        if (a->hash == h && a->refs != 0xffffffffu && same(bytes, physical(s, a->phys)))
        {
            a->refs++;
            *e = (*e & ~ADDR) | a->phys;
            freepage(s, p);
            return 1;
        }
    }
    if (empty)
        *empty = (ul_shared_page50){p, h, 1};
    return 0;
}
ul32 ul_share_module50(ul_shared50 *s, ul32 space, const ul_pe *p, ul32 base)
{
    ul32 count = 0;
    if (!s || !p || !(p->flags & UL_DLL) || p->count > UL_MAX_SECTIONS || base < UL_USER_LOW ||
        base >= UL_USER_HIGH || p->size > UL_USER_HIGH - base)
        return 0;
    for (ul32 i = 0; i < p->count; i++)
    {
        const ul_section *a = &p->sec[i];
        if ((a->flags & 0xe0000000u) != 0x60000000u || !a->span || a->va >= p->size ||
            a->span > p->size - a->va)
            continue;
        for (ul32 j = 0; j < a->span; j += 4096)
            count += (ul32)share(s, pte(s, space, base + a->va + j));
    }
    return count;
}
