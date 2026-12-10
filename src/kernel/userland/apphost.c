#include "apphost.h"
#include <stddef.h>
#if defined(__i386__)
#include "../../userland/tvision/tvision.h"
/* app.h includes tvision.h through the build include path. */
#include "../../userland/apps/app.h"
_Static_assert(sizeof(ul_app_wire49) == sizeof(app45), "app45 wire size");
_Static_assert(offsetof(ul_app_wire49, fields) == offsetof(app45, fields), "app45 wire layout");
#endif
#define MAGIC 0x35345041u
static ul_process *process(ul_app_host49 *h)
{
    ul_process *p;
    if (!h || !h->ready || !h->invoker ||
        !(p = ul_process_find(h->invoker->service.processes, h->pid)) || p->space != h->space ||
        p->state != UL_READY)
        return 0;
    return p;
}
static int readstate(ul_app_host49 *h, ul_app_wire49 *s)
{
    if (!process(h) ||
        !ul_copy46(h->invoker->service.platform, h->space, UL_APP_STATE49, s, sizeof(*s), 0))
        return 0;
    return s->magic == MAGIC && s->cells == UL_APP_SURFACE49 && s->cols == 80 && s->rows == 25 &&
           s->data == UL_APP_DATA49 && s->capacity == h->capacity && s->size <= s->capacity &&
           s->field_count <= 128 && s->dirty <= 1;
}
int ul_app_prepare49(ul_app_host49 *h, ul_invoker50 *i, ul32 pid, const char *path, ul32 cap,
                     ul32 year, ul32 month, ul32 day)
{
    ul_process *p;
    ul_backend *b;
    ul_app_wire49 s = {0};
    ul8 *buf = 0;
    ul32 n = 0, status;
    int ok = 0;
    if (!h || !i || !i->service.processes || !i->service.platform || !path || !cap ||
        cap > UL_APP_LIMIT49 || !(p = ul_process_find(i->service.processes, pid)) ||
        p->state != UL_READY)
        return 0;
    *h = (ul_app_host49){0};
    b = &i->service.processes->ops;
    if (*path)
    {
        fatfile f;
        u32 got;
        if (!i->service.fs || fat_open(i->service.fs, path, &f) || f.size > cap)
            return 0;
        n = f.size;
        if (n)
        {
            buf = b->alloc(b->ctx, n);
            if (!buf || fat_read(&f, buf, n, &got) || got != n)
                goto done;
        }
    }
    if (!b->map(b->ctx, p->space, UL_APP_STATE49, 0, 4096, 0xc0000000u) ||
        !b->map(b->ctx, p->space, UL_APP_SURFACE49, 0, 4096, 0xc0000000u) ||
        !b->map(b->ctx, p->space, UL_APP_DATA49, 0, (cap + 4095) & ~4095u, 0xc0000000u))
        goto done;
    s.magic = MAGIC;
    s.cells = UL_APP_SURFACE49;
    s.cols = 80;
    s.rows = 25;
    s.data = UL_APP_DATA49;
    s.size = n;
    s.capacity = cap;
    s.year = year;
    s.month = month;
    s.day = day;
    if (!ul_copy46(i->service.platform, p->space, UL_APP_STATE49, &s, sizeof s, 1) ||
        (n && !ul_copy46(i->service.platform, p->space, UL_APP_DATA49, buf, n, 1)))
        goto done;
    *h = (ul_app_host49){i, pid, p->space, cap, 1};
    ok = ul_app_event49(h, 1, 0, &status) && status == 1;
done:
    if (buf)
        b->release(b->ctx, buf);
    if (!ok)
        h->ready = 0;
    return ok;
}
int ul_app_event49(ul_app_host49 *h, ul32 event, ul32 key, ul32 *out)
{
    ul_process *p = process(h);
    ul_app_wire49 s;
    ul32 arg = UL_APP_STATE49;
    if (!p || !out || event < 1 || event > 4 || !readstate(h, &s))
        return 0;
    s.event = event;
    s.key = key;
    if (!ul_copy46(h->invoker->service.platform, h->space, UL_APP_STATE49, &s, sizeof s, 1) ||
        !ul_call_entry50(h->invoker, h->pid, p->entry, &arg, 1, 0, out) || *out > 2 ||
        !readstate(h, &s))
    {
        h->ready = 0;
        return 0;
    }
    return 1;
}
int ul_app_surface49(ul_app_host49 *h, ul16 *out)
{
    return process(h) && out &&
           ul_copy46(h->invoker->service.platform, h->space, UL_APP_SURFACE49, out,
                     UL_APP_CELLS49 * 2, 0);
}
int ul_app_save49(ul_app_host49 *h, const char *path, int replace)
{
    ul_app_wire49 s;
    ul32 status, got = 0;
    ul8 *data = 0;
    ul_backend *b;
    fatfile f;
    fat32 *fs;
    int created = 0, ok = 0;
    ul8 sector[512];
    if (!process(h) || !path || !*path || !(fs = h->invoker->service.fs) || !fs->write ||
        !ul_app_event49(h, 4, 0, &status) || !status || !readstate(h, &s))
        return 0;
    if (status == 1 && !s.dirty)
        return 1;
    b = &h->invoker->service.processes->ops;
    if (s.size)
    {
        data = b->alloc(b->ctx, s.size);
        if (!data ||
            !ul_copy46(h->invoker->service.platform, h->space, UL_APP_DATA49, data, s.size, 0))
            goto done;
    }
    if (!fat_open(fs, path, &f))
    {
        if (!replace || f.dir_off > 480 || fs->read(fs->ctx, f.dir_lba, sector) ||
            (sector[f.dir_off + 11] & 1))
            goto done;
    }
    else
    {
        if (fat_create(fs, path, &f))
            goto done;
        created = 1;
    }
    if (s.size && (fat_write_extend(&f, data, s.size, &got) || got != s.size))
        goto done;
    if (f.size != s.size && fat_truncate(&f, s.size))
        goto done;
    s.dirty = 0;
    ok = ul_copy46(h->invoker->service.platform, h->space, UL_APP_STATE49, &s, sizeof s, 1);
done:
    if (!ok && created)
        (void)fat_delete(fs, path);
    if (data)
        b->release(b->ctx, data);
    return ok;
}
