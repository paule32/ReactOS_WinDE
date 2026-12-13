#include "pe_loader.h"
#define P 1u
#define U 4u
#define ADDR 0xfffff000u
static int state(ul_loader50 *t, int exited)
{
    ul_process *p;
    if (!t || !t->processes || !(p = ul_process_find(t->processes, t->pid)) || p->space != t->space)
        return 0;
    return p->state == UL_READY || (t->suspended && p->state == UL_RUNNING) ||
           (exited && p->state == UL_EXITED);
}
static unsigned up(unsigned c)
{
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}
static int letter(unsigned c)
{
    return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
}
static int equal(const char *a, const char *b)
{
    while (*a && *b && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}
/* Canonical import name and packed 8.3 pathname. Strict, local-only names. */
static int filename(const char *s, char out[13], char packed[12])
{
    ul32 i = 0, j;
    unsigned c;
    if (!s)
        return 0;
    for (j = 0; j < 11; j++)
        packed[j] = ' ';
    while (s[i] && s[i] != '.')
    {
        if (i >= 8 || !letter(c = up((ul8)s[i])))
            return 0;
        packed[i] = (char)c;
        out[i] = (char)c;
        i++;
    }
    if (!i || s[i] != '.')
        return 0;
    out[i++] = '.';
    int spool = i == 9;
    for (j = 0; spool && j < 8; j++)
        if (packed[j] != "WINSPOOL"[j]) spool = 0;
    const char *ext = spool ? "DRV" : "DLL";
    for (j = 0; j < 3; j++)
    {
        c = up((ul8)s[i + j]);
        if (c != (ul8) ext[j])
            return 0;
        out[i + j] = (char)c;
        packed[8 + j] = (char)c;
    }
    if (s[i + 3])
        return 0;
    out[i + 3] = 0;
    packed[11] = 0;
    return 1;
}
static int directory(ul_loader50 *t, const char *s)
{
    ul32 n = 0;
    if (!s)
        return 0;
    while (s[n])
    {
        if (n >= UL_LOADER_PATH - 13u)
            return 0;
        if (n % 12 == 11)
        {
            if (s[n] != '/')
                return 0;
        }
        else if (s[n] != ' ' && !letter((ul8)s[n]))
            return 0;
        t->directory[n] = s[n];
        n++;
    }
    if (n && n % 12 != 11)
        return 0;
    t->directory[n] = 0;
    return 1;
}
static void fullpath(ul_loader50 *t, const char name[12], char out[UL_LOADER_PATH])
{
    ul32 i = 0, j;
    while (t->directory[i])
    {
        out[i] = t->directory[i];
        i++;
    }
    if (i)
        out[i++] = '/';
    for (j = 0; j < 12; j++)
        out[i + j] = name[j];
}
static int vacant(ul_loader50 *t, ul32 base, ul32 size)
{
    ul_platform43 *p = t->platform;
    ul32 *d = p->phys(p->ctx, t->space);
    if (!d || !size || (size & 4095) || (base & 65535) || base < UL_USER_LOW ||
        base >= UL_IMAGE_LIMIT50 || size > UL_IMAGE_LIMIT50 - base)
        return 0;
    for (ul32 i = 0; i < t->depth; i++)
    {
        ul_pending50 *a = &t->pending[i];
        if (a->size && base < a->base + a->size && a->base < base + size)
            return 0;
    }
    for (ul32 i = 0; i < size; i += 4096)
    {
        ul32 va = base + i, v = d[va >> 22];
        if (v)
        {
            ul32 *pt;
            if ((v & 7) != 7 || (v & 128))
                return 0;
            pt = p->phys(p->ctx, v & ADDR);
            if (!pt || pt[(va >> 12) & 1023])
                return 0;
        }
    }
    return 1;
}
static ul32 choose(ul_loader50 *t, const ul_pe *p, ul32 wanted)
{
    if (wanted)
        return vacant(t, wanted, p->size) ? wanted : 0;
    if (vacant(t, p->base, p->size))
        return p->base;
    if (!p->dir[5][0])
        return 0;
    for (ul32 a = 0x60000000u; a < UL_IMAGE_LIMIT50; a += 65536u)
        if (vacant(t, a, p->size))
            return a;
    return 0;
}
static void unmap(ul_loader50 *t, ul32 base, ul32 size)
{
    ul_platform43 *p = t->platform;
    ul32 *d = p->phys(p->ctx, t->space);
    if (!d)
        return;
    for (ul32 i = 0; i < size; i += 4096)
    {
        ul32 va = base + i, v = d[va >> 22], *pt, *e;
        if ((v & 7) != 7 || (v & 128))
            continue;
        pt = p->phys(p->ctx, v & ADDR);
        if (!pt)
            continue;
        e = &pt[(va >> 12) & 1023];
        if (*e & P)
        {
            ul32 pa = *e & ADDR;
            *e = 0;
            p->page_free(p->ctx, pa);
        }
    }
}
static int install(ul_loader50 *t, const ul_pe *p, const ul8 *m, ul32 base)
{
    ul_backend *b = &t->processes->ops;
    if (!b->map(b->ctx, t->space, base, m, 4096, 0x40000000u))
        return 0;
    for (ul32 i = 0; i < p->count; i++)
    {
        const ul_section *s = &p->sec[i];
        if (!b->map(b->ctx, t->space, base + s->va, m + s->va, (s->span + 4095) & ~4095u, s->flags))
            return 0;
    }
    return 1;
}
static ul_module *bybase(ul_loader50 *t, ul32 b)
{
    for (ul32 i = 0; i < UL_MODULE_LIMIT; i++)
        if (t->modules.slots[i].refs && t->modules.slots[i].base == b)
            return &t->modules.slots[i];
    return 0;
}
static int drop(ul_loader50 *t, ul32 k);
static void unpin(ul_loader50 *t, ul32 mask)
{
    for (ul32 i = 0; i < UL_MODULE_LIMIT; i++)
        if (mask & (1u << i))
            (void)drop(t, i);
}
static int drop(ul_loader50 *t, ul32 k)
{
    ul_module *m = &t->modules.slots[k];
    ul32 mask, bit = 1u << k, result = 0;
    ul8 *image;
    int ok = 1;
    if (!m->refs)
        return 0;
    if (--m->refs)
        return 1;
    mask = m->deps;
    image = m->image;
    /* Keep it registered and mapped throughout PROCESS_DETACH. */
    if ((t->initialized & bit) && m->pe.entry)
    {
        m->refs = 1;
        if (!t->invoke ||
            !t->invoke(t->opaque, t->pid, m->base + m->pe.entry, m->base, UL_DLL_DETACH, &result))
            ok = 0;
        m->refs = 0;
    }
    t->initialized &= ~bit;
    t->pack120[k] = (ul_pack120){0};
    unmap(t, m->base, m->pe.size);
    t->processes->ops.release(t->processes->ops.ctx, image);
    *m = (ul_module){0};
    for (ul32 i = 0; i < UL_MODULE_LIMIT; i++)
    {
        if ((mask & (1u << i)) && !drop(t, i))
            ok = 0;
    }
    return ok;
}
static const char *name_at(const ul_pe *p, const ul8 *m, ul32 r)
{
    for (ul32 i = 0; i < 13; i++)
    {
        if (r > 0xffffffffu - i || !ul_pe_range(p, r + i, 1))
            return 0;
        if (!m[r + i])
            return (const char *)m + r;
    }
    return 0;
}
static ul_module *ensure(ul_loader50 *, const char *);
/* Pin one temporary reference per distinct dependency, to keep rollback
 * safe even if ul_module_bind rejects a malformed IAT. */
static int imports(ul_loader50 *t, const ul_pe *p, ul8 *m, ul32 *out)
{
    ul32 r = p->dir[1][0], z = p->dir[1][1], mask = 0;
    *out = 0;
    if (!r)
        return 1;
    for (ul32 i = 0; i + 20 <= z; i += 20)
    {
        ul8 *d = m + r + i;
        ul32 nr = ul_get32(d + 12), bit;
        const char *n;
        char canonical[13], packed[12];
        ul_module *a;
        if (!ul_get32(d) && !ul_get32(d + 4) && !ul_get32(d + 8) && !nr && !ul_get32(d + 16))
        {
            *out = mask;
            return 1;
        }
        if (!nr || !ul_get32(d + 16) || ul_get32(d + 4) || ul_get32(d + 8) ||
            (n = name_at(p, m, nr)) == 0 || !filename(n, canonical, packed))
            break;
        a = ul_module_get(&t->modules, canonical);
        if (a && (mask & (1u << (ul32)(a - t->modules.slots))))
            continue;
        a = ensure(t, canonical);
        if (!a)
            break;
        bit = 1u << (ul32)(a - t->modules.slots);
        mask |= bit;
    }
    unpin(t, mask);
    return 0;
}
static ul_module *ensure(ul_loader50 *t, const char *name)
{
    char canonical[13], packed[12], path[UL_LOADER_PATH];
    ul_module *m = 0, *slot = 0;
    ul_backend *b = &t->processes->ops;
    ul_pe *p = 0;
    ul8 *f = 0, *image = 0;
    ul32 n, base = 0, temp = 0, mask = 0, k, result = 0, level;
    int mapped = 0, pinned = 0;
    ul_pack120 pack = {0};
    if (!filename(name, canonical, packed))
        return 0;
    m = ul_module_get(&t->modules, canonical);
    if (m)
    {
        if (m->refs == 0xffffffffu)
            return 0;
        m->refs++;
        return m;
    }
    if (t->depth >= UL_MODULE_LIMIT)
        return 0;
    for (ul32 i = 0; i < t->depth; i++)
        if (equal(t->pending[i].name, canonical))
            return 0;
    level = t->depth++;
    t->pending[level] = (ul_pending50){0};
    for (k = 0; canonical[k]; k++)
        t->pending[level].name[k] = canonical[k];
    fullpath(t, packed, path);
    p = b->alloc(b->ctx, sizeof(*p));
    if (!p ||
        !(t->source ? t->source(t->source_ctx, path, b, &f, &n)
                    : ul_fat_image(t->fs, path, b, &f, &n)) ||
        !ul_pe_parse(f, n, p) || !(p->flags & UL_DLL) || (p->entry && !t->invoke))
        goto done;
    base = choose(t, p, 0);
    if (!base)
        goto done;
    t->pending[level].base = base;
    t->pending[level].size = p->size;
    image = b->alloc(b->ctx, p->size);
    if (!image || !ul_pe_map(f, n, p, image, p->size, base) ||
        !ul_pack_info120(p, image, base, &pack))
        goto done;
    b->release(b->ctx, f);
    f = 0;
    if (!imports(t, p, image, &temp) || !ul_module_bind(&t->modules, p, image, &mask))
        goto done;
    pinned = 1;
    unpin(t, temp);
    temp = 0;
    for (k = 0; k < UL_MODULE_LIMIT; k++)
    {
        if (!t->modules.slots[k].refs)
        {
            slot = &t->modules.slots[k];
            break;
        }
    }
    if (!slot)
        goto done;
    mapped = 1;
    if (!install(t, p, image, base))
        goto done;
    *slot = (ul_module){0};
    for (ul32 j = 0; canonical[j]; j++)
        slot->name[j] = canonical[j];
    slot->pe = *p;
    slot->image = image;
    slot->base = base;
    slot->refs = 1;
    slot->deps = mask;
    t->pack120[k] = pack;
    /* The dependency graph is already mapped and initialized. The callback
  * may read the exports, but reentrant loads are blocked by busy. */
    if (p->entry && (!t->invoke(t->opaque, t->pid, base + p->entry, base, UL_DLL_ATTACH, &result) ||
                     !result || t->pack120[k].state == CAB120_PENDING))
    {
        *slot = (ul_module){0};
        t->pack120[k] = (ul_pack120){0};
        goto done;
    }
    t->initialized |= 1u << k;
    if (t->shared)
        (void)ul_share_module50(t->shared, t->space, p, base);
    m = slot;
    image = 0;
    mapped = 0;
    pinned = 0;
done:
    if (mapped)
        unmap(t, base, p->size);
    if (pinned)
        unpin(t, mask);
    unpin(t, temp);
    if (f)
        b->release(b->ctx, f);
    if (image)
        b->release(b->ctx, image);
    if (p)
        b->release(b->ctx, p);
    t->pending[level] = (ul_pending50){0};
    t->depth--;
    return m;
}
int ul_loader_init50(ul_loader50 *t, ul_processes *ps, ul_platform43 *p, ul_shared50 *shared,
                     fat32 *fs, ul32 pid, const char *dir, ul_dll_entry50 call, void *opaque)
{
    ul_process *s;
    if (!t || !ps || !p || !fs || ps->ops.ctx != p || (shared && p != &shared->platform) ||
        (s = ul_process_find(ps, pid)) == 0 || s->state != UL_READY)
        return 0;
    *t = (ul_loader50){0};
    if (!directory(t, dir))
        return 0;
    t->processes = ps;
    t->platform = p;
    t->shared = shared;
    t->fs = fs;
    t->pid = pid;
    t->space = s->space;
    t->invoke = call;
    t->opaque = opaque;
    return 1;
}
ul32 ul_load_auto50(ul_loader50 *t, const char *name)
{
    ul_module *m;
    ul32 k, result = 0;
    if (!state(t, 0) || t->busy)
        return 0;
    t->busy = 1;
    m = ensure(t, name);
    if (m)
    {
        k = (ul32)(m - t->modules.slots);
        if (t->explicit_refs[k] != 0xffffffffu)
        {
            t->explicit_refs[k]++;
            result = m->base;
        }
        else
            (void)drop(t, k);
    }
    t->busy = 0;
    return result;
}
ul32 ul_get_auto50(ul_loader50 *t, const char *name)
{
    ul_module *m;
    char canonical[13], packed[12];
    if (!t || !t->processes || !filename(name, canonical, packed) ||
        (m = ul_module_get(&t->modules, canonical)) == 0)
        return 0;
    return m->base;
}
int ul_export_auto50(ul_loader50 *t, ul32 base, const char *name, ul32 ordinal, ul32 *out)
{
    ul_module *m;
    if (!t || !t->processes || (m = bybase(t, base)) == 0 ||
        t->pack120[m - t->modules.slots].state == CAB120_PENDING)
        return 0;
    return ul_module_export(m, name, ordinal, out);
}
static int contains_resume(ul_loader50 *t, ul32 k, ul32 seen)
{
    ul_module *m = &t->modules.slots[k];
    ul32 bit = 1u << k;
    if (seen & bit)
        return 0;
    if (t->resume_eip >= m->base && t->resume_eip - m->base < m->pe.size)
        return 1;
    for (ul32 i = 0; i < UL_MODULE_LIMIT; i++)
    {
        if ((m->deps & (1u << i)) && contains_resume(t, i, seen | bit))
            return 1;
    }
    return 0;
}
int ul_free_auto50(ul_loader50 *t, ul32 base)
{
    ul_module *m;
    ul32 k;
    int ok;
    if (!state(t, 1) || t->busy || (m = bybase(t, base)) == 0)
        return 0;
    k = (ul32)(m - t->modules.slots);
    if (!t->explicit_refs[k] || (t->suspended && contains_resume(t, k, 0)))
        return 0;
    t->busy = 1;
    t->explicit_refs[k]--;
    ok = drop(t, k);
    t->busy = 0;
    return ok;
}
int ul_loader_destroy50(ul_loader50 *t)
{
    int ok = 1;
    if (!state(t, 1) || t->busy || t->suspended)
        return 0;
    t->busy = 1;
    for (ul32 i = 0; i < UL_MODULE_LIMIT; i++)
    {
        if ((t->root_deps & (1u << i)) && !drop(t, i))
            ok = 0;
    }
    t->root_deps = 0;
    for (ul32 i = 0; i < UL_MODULE_LIMIT; i++)
    {
        ul32 n = t->explicit_refs[i];
        if (n)
        {
            ul_module *m = &t->modules.slots[i];
            if (m->refs < n)
            {
                ok = 0;
                continue;
            }
            m->refs -= n - 1;
            t->explicit_refs[i] = 0;
            if (!drop(t, i))
                ok = 0;
        }
    }
    for (ul32 i = 0; i < UL_MODULE_LIMIT; i++)
    {
        if (t->modules.slots[i].refs)
            ok = 0;
    }
    t->busy = 0;
    if (ok)
        *t = (ul_loader50){0};
    return ok;
}
ul_process *ul_spawn_source50(ul_loader50 *t, ul_processes *ps, ul_platform43 *p,
                              ul_shared50 *shared, fat32 *fs, const char *path, ul32 wanted,
                              const char *dir, ul_dll_entry50 call, void *opaque,
                              ul_image_source50 source, void *source_ctx)
{
    ul_process *s = 0;
    ul_backend *b;
    ul8 *f = 0, *image = 0;
    ul_pe *pe = 0;
    ul32 n, base, space = 0, temp = 0, mask = 0;
    int initialized = 0, ok = 0;
    ul32 error=UL_SPAWN_SLOTS229;
    if (t) t->spawn_error229=error;
    if (!t || !ps || !p || !fs || !path || !ps->next_pid || ps->ops.ctx != p)
        return 0;
    b = &ps->ops;
    for (ul32 i = 0; i < UL_PROCESS_LIMIT; i++)
    {
        if (!ps->slots[i].pid)
        {
            s = &ps->slots[i];
            break;
        }
    }
    if (!s)
        return 0;
    error=UL_SPAWN_MEMORY229;
    pe=b->alloc(b->ctx,sizeof(*pe));
    if(!pe) goto done;
    error=UL_SPAWN_SOURCE229;
    if(!(source ? source(source_ctx,path,b,&f,&n) : ul_fat_image(fs,path,b,&f,&n))) goto done;
    error=UL_SPAWN_PE229;
    if(!ul_pe_parse(f,n,pe) || (pe->flags&UL_DLL)) goto done;
    error=UL_SPAWN_MEMORY229;
    if(!b->create(b->ctx,&space)) goto done;
    *s = (ul_process){ps->next_pid++, space, UL_READY, 0, UL_STACK_TOP, 0, 0, 0, 0};
    if (!ul_loader_init50(t, ps, p, shared, fs, s->pid, dir, call, opaque))
        goto done;
    t->source = source;
    t->source_ctx = source_ctx;
    initialized = 1;
    t->busy = 1;
    error=UL_SPAWN_MAPPING229;
    base = choose(t, pe, wanted);
    if (!base) goto done;
    error=UL_SPAWN_MEMORY229;
    image = b->alloc(b->ctx, pe->size);
    if (!image) goto done;
    error=UL_SPAWN_PE229;
    if (!ul_pe_map(f, n, pe, image, pe->size, base) ||
        !ul_pack_info120(pe, image, base, &t->root_pack120))
        goto done;
    b->release(b->ctx, f);
    f = 0;
    s->entry = base + pe->entry;
    s->base = base;
    s->size = pe->size;
    /* Reserve EXE's range while recursively choosing DLL addresses. */
    t->depth = 1;
    t->pending[0] = (ul_pending50){"", base, pe->size};
    error=UL_SPAWN_MAPPING229;
    if (!b->map(b->ctx, space, UL_STACK_TOP - UL_STACK_SIZE, 0, UL_STACK_SIZE, 0xc0000000u) ||
        !b->map(b->ctx, space, UL_DLL_STACK_TOP - UL_DLL_STACK_SIZE, 0, UL_DLL_STACK_SIZE,
                0xc0000000u)) goto done;
    error=UL_SPAWN_IMPORT229;
    if (!imports(t, pe, image, &temp) || !ul_module_bind(&t->modules, pe, image, &mask)) goto done;
    t->root_deps = mask;
    unpin(t, temp);
    temp = 0;
    t->depth = 0;
    error=UL_SPAWN_MAPPING229;
    if (!install(t, pe, image, base))
        goto done;
    ok = 1;
done:
    if (initialized)
    {
        t->depth = 0;
        t->busy = 0;
        unpin(t, temp);
        if (!ok)
            (void)ul_loader_destroy50(t);
    }
    if (!ok && space)
    {
        b->destroy(b->ctx, space);
        *s = (ul_process){0};
    }
    if (f)
        b->release(b->ctx, f);
    if (image)
        b->release(b->ctx, image);
    if (pe)
        b->release(b->ctx, pe);
    t->spawn_error229=ok?UL_SPAWN_NONE229:error;
    return ok ? s : 0;
}

ul_process *ul_spawn_auto50(ul_loader50 *t, ul_processes *ps, ul_platform43 *p, ul_shared50 *shared,
                            fat32 *fs, const char *path, ul32 wanted, const char *dir,
                            ul_dll_entry50 call, void *opaque)
{
    return ul_spawn_source50(t, ps, p, shared, fs, path, wanted, dir, call, opaque, 0, 0);
}

ul32 ul_loader_pack120(ul_loader50 *t, ul32 base, ul32 meta, ul32 op)
{
    ul_module *cab;
    int caller = 0;
    if (!t || !t->suspended || (cab = ul_module_get(&t->modules, "CABINET.DLL")) == 0 ||
        t->resume_eip < cab->base)
        return CAB120_ERROR;
    ul32 r = t->resume_eip - cab->base;
    for (ul32 i = 0; i < cab->pe.count; i++)
    {
        const ul_section *s = &cab->pe.sec[i];
        if ((s->flags & 0xe0000000u) == 0x60000000u && r >= s->va && r - s->va < s->size)
        {
            caller = 1;
            break;
        }
    }
    if (!caller)
        return CAB120_ERROR;
    if (t->root_pack120.state && t->root_pack120.base == base)
        return ul_pack_gate120(t->platform, t->space, &t->root_pack120, base, meta, op);
    for (ul32 i = 0; i < UL_MODULE_LIMIT; i++)
        if (t->modules.slots[i].refs && t->pack120[i].state && t->pack120[i].base == base)
            return ul_pack_gate120(t->platform, t->space, &t->pack120[i], base, meta, op);
    return CAB120_ERROR;
}
