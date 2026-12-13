#include "launch.h"
static int acceptable(const ul_pe *p, ul32 base)
{
    return base >= UL_USER_LOW && base < UL_STACK_TOP - UL_STACK_SIZE &&
           p->size <= UL_STACK_TOP - UL_STACK_SIZE - base && !(base & 4095);
}
static int install(ul_backend *b, ul32 space, const ul_pe *p, const ul8 *m, ul32 base)
{
    if (!b->map(b->ctx, space, base, m, 4096, 0x40000000u))
        return 0;
    for (ul32 i = 0; i < p->count; i++)
    {
        const ul_section *s = &p->sec[i];
        if (!b->map(b->ctx, space, base + s->va, m + s->va, (s->span + 4095) & ~4095u, s->flags))
            return 0;
    }
    return 1;
}
ul_process *ul_fat_spawn_linked(ul_processes *t, fat32 *fs, const char *path, ul32 base,
                                const ul_dependency45 *deps, ul32 count)
{
    ul_backend *b;
    ul_modules *mods = 0;
    ul8 *f = 0, *image = 0, *owned[UL_MODULE_LIMIT] = {0};
    ul_pe p, d;
    ul_process *s = 0;
    ul32 n, space = 0, mask, i;
    int created = 0, ok = 0;
    if (!t || !fs || !path || count > UL_MODULE_LIMIT || (count && !deps) || !t->next_pid)
        return 0;
    b = &t->ops;
    if (!b->alloc || !b->release || !b->create || !b->map || !b->destroy)
        return 0;
    for (i = 0; i < UL_PROCESS_LIMIT; i++)
    {
        if (!t->slots[i].pid)
        {
            s = &t->slots[i];
            break;
        }
    }
    if (!s)
        return 0;
    mods = b->alloc(b->ctx, sizeof(*mods));
    if (!mods)
        goto done;
    ul_modules_init(mods);
    if (!ul_fat_image(fs, path, b, &f, &n) || !ul_pe_parse(f, n, &p) || (p.flags & UL_DLL) ||
        ul_pe_packed120(&p, f))
        goto done;
    if (!base)
        base = p.base;
    if (!acceptable(&p, base))
        goto done;
    image = b->alloc(b->ctx, p.size);
    if (!image || !ul_pe_map(f, n, &p, image, p.size, base))
        goto done;
    b->release(b->ctx, f);
    f = 0;
    for (i = 0; i < count; i++)
    {
        ul32 db;
        ul_module *m;
        if (!deps[i].name || !deps[i].path || ul_module_get(mods, deps[i].name))
            goto done;
        if (!ul_fat_image(fs, deps[i].path, b, &f, &n) || !ul_pe_parse(f, n, &d) ||
            !(d.flags & UL_DLL) || d.entry)
            goto done;
        db = deps[i].base ? deps[i].base : d.base;
        if (!acceptable(&d, db) || (db < base + p.size && base < db + d.size))
            goto done;
        owned[i] = b->alloc(b->ctx, d.size);
        if (!owned[i])
            goto done;
        m = ul_module_load(mods, deps[i].name, f, n, owned[i], d.size, db);
        if (!m)
            goto done;
        b->release(b->ctx, f);
        f = 0;
    }
    if (!ul_module_bind(mods, &p, image, &mask) || !b->create(b->ctx, &space))
        goto done;
    created = 1;
    if (!install(b, space, &p, image, base))
        goto done;
    for (i = 0; i < UL_MODULE_LIMIT; i++)
    {
        ul_module *m = &mods->slots[i];
        if (m->refs && !install(b, space, &m->pe, m->image, m->base))
            goto done;
    }
    if (!b->map(b->ctx, space, UL_STACK_TOP - UL_STACK_SIZE, 0, UL_STACK_SIZE, 0xc0000000u))
        goto done;
    *s =
        (ul_process){t->next_pid++, space, UL_READY, base + p.entry, UL_STACK_TOP, 0, base, p.size, 0};
    ok = 1;
done:
    if (!ok && created)
        b->destroy(b->ctx, space);
    if (f)
        b->release(b->ctx, f);
    if (image)
        b->release(b->ctx, image);
    for (i = 0; i < count; i++)
        if (owned[i])
            b->release(b->ctx, owned[i]);
    if (mods)
        b->release(b->ctx, mods);
    return ok ? s : 0;
}
