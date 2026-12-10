#include "module.h"
/* Empty-page preflight and rollback of only the image's own pages. Empty
 * page tables stay allocated until process reap, not until DLL unload. */
static int vacant(ul_dynamic47 *t, ul32 base, ul32 size)
{
    ul_platform43 *p = t->platform;
    ul32 *d = p->phys(p->ctx, t->space);
    if (!d)
        return 0;
    for (ul32 i = 0; i < size; i += 4096)
    {
        ul32 va = base + i, v = d[va >> 22];
        if (v)
        {
            if ((v & 7) != 7 || (v & 128))
                return 0;
            ul32 *pt = p->phys(p->ctx, v & ~4095u);
            if (!pt || pt[(va >> 12) & 1023])
                return 0;
        }
    }
    return 1;
}
static void unmap(ul_dynamic47 *t, ul32 base, ul32 size)
{
    ul_platform43 *p = t->platform;
    ul32 *d = p->phys(p->ctx, t->space);
    for (ul32 i = 0; i < size; i += 4096)
    {
        ul32 va = base + i, v = d[va >> 22];
        if ((v & 7) != 7 || (v & 128))
            continue;
        ul32 *pt = p->phys(p->ctx, v & ~4095u);
        ul32 *e = &pt[(va >> 12) & 1023];
        if (*e & 1)
        {
            ul32 a = *e & ~4095u;
            *e = 0;
            p->page_free(p->ctx, a);
        }
    }
}
static int alive(ul_dynamic47 *t)
{
    ul_process *p;
    if (!t || !t->processes)
        return 0;
    p = ul_process_find(t->processes, t->pid);
    return p && p->space == t->space && p->state != UL_EXITED;
}
int ul_dynamic_init47(ul_dynamic47 *t, ul_processes *ps, ul_platform43 *p, ul32 pid)
{
    ul_process *s;
    if (!t || !ps || !p || !(s = ul_process_find(ps, pid)) || s->state != UL_READY ||
        ps->ops.ctx != p)
        return 0;
    *t = (ul_dynamic47){0};
    t->processes = ps;
    t->platform = p;
    t->pid = pid;
    t->space = s->space;
    return 1;
}
ul32 ul_get47(ul_dynamic47 *t, const char *name)
{
    ul_module *m;
    if (!alive(t) || (m = ul_module_get(&t->modules, name)) == 0)
        return 0;
    return m->base;
}
static int install(ul_dynamic47 *t, ul_module *m)
{
    ul_backend *b = &t->processes->ops;
    ul_pe *p = &m->pe;
    if (!b->map(b->ctx, t->space, m->base, m->image, 4096, 0x40000000u))
        return 0;
    for (ul32 i = 0; i < p->count; i++)
    {
        ul_section *s = &p->sec[i];
        if (!b->map(b->ctx, t->space, m->base + s->va, m->image + s->va, (s->span + 4095) & ~4095u,
                    s->flags))
            return 0;
    }
    return 1;
}
ul32 ul_load47(ul_dynamic47 *t, fat32 *fs, const char *name, const char *path, ul32 base)
{
    ul_module *m;
    ul_backend *b;
    ul8 *f = 0, *image = 0;
    ul32 n, result = 0, k;
    ul_pe p;
    if (!alive(t) || !name || !path || !fs)
        return 0;
    m = ul_module_get(&t->modules, name);
    if (m)
    {
        k = (ul32)(m - t->modules.slots);
        if (m->refs == 0xffffffffu || t->explicit_refs[k] == 0xffffffffu)
            return 0;
        m->refs++;
        t->explicit_refs[k]++;
        return m->base;
    }
    b = &t->processes->ops;
    if (!ul_fat_image(fs, path, b, &f, &n) || !ul_pe_parse(f, n, &p) || !(p.flags & UL_DLL) ||
        p.entry)
        goto done;
    if (!base)
        base = p.base;
    if ((base & 4095) || base < UL_USER_LOW || base >= UL_STACK_TOP - UL_STACK_SIZE ||
        p.size > UL_STACK_TOP - UL_STACK_SIZE - base || !vacant(t, base, p.size))
        goto done;
    image = b->alloc(b->ctx, p.size);
    if (!image)
        goto done;
    m = ul_module_load(&t->modules, name, f, n, image, p.size, base);
    if (!m)
        goto done;
    if (!install(t, m))
    {
        unmap(t, base, p.size);
        ul_module_free(&t->modules, m);
        goto done;
    }
    k = (ul32)(m - t->modules.slots);
    t->explicit_refs[k] = 1;
    result = base;
    image = 0;
done:
    if (f)
        b->release(b->ctx, f);
    if (image)
        b->release(b->ctx, image);
    return result;
}
static ul_module *by_base(ul_dynamic47 *t, ul32 base)
{
    for (ul32 i = 0; i < UL_MODULE_LIMIT; i++)
        if (t->modules.slots[i].refs && t->modules.slots[i].base == base)
            return &t->modules.slots[i];
    return 0;
}
int ul_export47(ul_dynamic47 *t, ul32 base, const char *name, ul32 ord, ul32 *out)
{
    ul_module *m;
    if (!alive(t) || (m = by_base(t, base)) == 0)
        return 0;
    return ul_module_export(m, name, ord, out);
}
int ul_free47(ul_dynamic47 *t, ul32 base)
{
    ul_module *m;
    ul32 k, oldbase[UL_MODULE_LIMIT], size[UL_MODULE_LIMIT];
    ul8 *image[UL_MODULE_LIMIT];
    if (!alive(t) || (m = by_base(t, base)) == 0)
        return 0;
    k = (ul32)(m - t->modules.slots);
    if (!t->explicit_refs[k])
        return 0;
    for (ul32 i = 0; i < UL_MODULE_LIMIT; i++)
    {
        ul_module *s = &t->modules.slots[i];
        image[i] = s->refs ? s->image : 0;
        oldbase[i] = s->base;
        size[i] = s->pe.size;
    }
    t->explicit_refs[k]--;
    ul_module_free(&t->modules, m);
    for (ul32 i = 0; i < UL_MODULE_LIMIT; i++)
        if (image[i] && !t->modules.slots[i].refs)
        {
            unmap(t, oldbase[i], size[i]);
            t->processes->ops.release(t->processes->ops.ctx, image[i]);
        }
    return 1;
}
/* Must run before process reap. Can run after exit; all threads stopped. */
void ul_dynamic_destroy47(ul_dynamic47 *t)
{
    if (!t || !t->processes)
        return;
    ul_process *s = ul_process_find(t->processes, t->pid);
    for (ul32 i = 0; i < UL_MODULE_LIMIT; i++)
    {
        ul_module *m = &t->modules.slots[i];
        if (m->refs)
        {
            if (s && s->space == t->space)
                unmap(t, m->base, m->pe.size);
            t->processes->ops.release(t->processes->ops.ctx, m->image);
        }
    }
    *t = (ul_dynamic47){0};
}
