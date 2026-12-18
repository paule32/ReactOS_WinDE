#include "process.h"
static void zero(void *p, ul32 n)
{
    ul8 *q = p;
    while (n--)
        *q++ = 0;
}
int ul_process_init(ul_processes *t, const ul_backend *b)
{
    if (!t || !b || !b->alloc || !b->release || !b->create || !b->map || !b->destroy)
        return 0;
    zero(t, sizeof(*t));
    t->ops = *b;
    t->next_pid = 1;
    return 1;
}
ul_process *ul_process_find(ul_processes *t, ul32 pid)
{
    ul32 i;
    if (!pid)
        return 0;
    for (i = 0; i < UL_PROCESS_LIMIT; i++)
        if (t->slots[i].pid == pid)
            return &t->slots[i];
    return 0;
}
ul_process *ul_process_create(ul_processes *t, const ul8 *f, ul32 n, ul32 base)
{
    ul_pe p;
    ul_process *s = 0;
    ul8 *m;
    ul32 i, space, pid;
    if (!ul_pe_parse(f, n, &p) || (p.flags & UL_DLL) || p.dir[1][0])
        return 0;
    if (!base)
        base = p.base;
    if (base < UL_USER_LOW || base >= UL_STACK_TOP - UL_STACK_SIZE ||
        p.size > UL_STACK_TOP - UL_STACK_SIZE - base || (base & 4095))
        return 0;
    for (i = 0; i < UL_PROCESS_LIMIT; i++)
        if (!t->slots[i].pid)
        {
            s = &t->slots[i];
            break;
        }
    if (!s || !t->next_pid)
        return 0;
    pid = t->next_pid++;
    m = t->ops.alloc(t->ops.ctx, p.size);
    if (!m)
        return 0;
    if (!ul_pe_map(f, n, &p, m, p.size, base) || !t->ops.create(t->ops.ctx, &space))
    {
        t->ops.release(t->ops.ctx, m);
        return 0;
    }
    if (!t->ops.map(t->ops.ctx, space, base, m, 4096, 0x40000000u))
        goto fail;
    for (i = 0; i < p.count; i++)
    {
        ul_section *a = &p.sec[i];
        ul32 span = (a->span + 4095) & ~4095u;
        if (!t->ops.map(t->ops.ctx, space, base + a->va, m + a->va, span, a->flags))
            goto fail;
    }
    if (!t->ops.map(t->ops.ctx, space, UL_STACK_TOP - UL_STACK_SIZE, 0, UL_STACK_SIZE, 0xc0000000u))
        goto fail;
    t->ops.release(t->ops.ctx, m);
    s->pid = pid;
    s->space = space;
    s->state = UL_READY;
    s->entry = base + p.entry;
    s->stack = UL_STACK_TOP;
    s->base = base;
    s->size = p.size;
    s->last_error = 0;
    return s;
fail:
    t->ops.destroy(t->ops.ctx, space);
    t->ops.release(t->ops.ctx, m);
    return 0;
}
int ul_process_start(ul_processes *t, ul32 pid)
{
    ul_process *s = ul_process_find(t, pid);
    if (!s || s->state != UL_READY)
        return 0;
    s->state = UL_RUNNING;
    return 1;
}
int ul_process_exit(ul_processes *t, ul32 pid, ul32 code)
{
    ul_process *s = ul_process_find(t, pid);
    if (!s || s->state == UL_EXITED)
        return 0;
    s->state = UL_EXITED;
    s->exit_code = code;
    return 1;
}
int ul_process_reap(ul_processes *t, ul32 pid)
{
    ul_process *s = ul_process_find(t, pid);
    if (!s || s->state != UL_EXITED)
        return 0;
    t->ops.destroy(t->ops.ctx, s->space);
    if (t->dos288[s-t->slots]) {
        t->ops.release(t->ops.ctx, t->dos288[s-t->slots]);
        t->dos288[s-t->slots]=0;
    }
    zero(s, sizeof(*s));
    return 1;
}
