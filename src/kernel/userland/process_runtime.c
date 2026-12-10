#include "process_runtime.h"
int ul_copy46(ul_platform43 *t, ul32 space, ul32 va, void *buf, ul32 n, int to_user)
{
    ul8 *b = buf;
    ul32 *d, *pt, pa, k;
    if (!n)
        return 1;
    if (!buf || !ul_user_range(t, space, va, n, to_user))
        return 0;
    d = t->phys(t->ctx, space);
    while (n)
    {
        if (!ul_swap_resident144(t, space, va))
            return 0;
        pt = t->phys(t->ctx, d[va >> 22] & ~4095u);
        pa = pt[(va >> 12) & 1023] & ~4095u;
        ul8 *p = t->phys(t->ctx, pa);
        if (!p)
            return 0;
        k = 4096 - (va & 4095);
        if (k > n)
            k = n;
        p += va & 4095;
        for (ul32 i = 0; i < k; i++)
        {
            if (to_user)
                p[i] = b[i];
            else
                b[i] = p[i];
        }
        va += k;
        b += k;
        n -= k;
    }
    return 1;
}
int ul_run46(ul_processes *t, ul_platform43 *p, ul32 pid, ul_enter46 enter, void *ctx)
{
    ul_process *s;
    ul32 code = 0;
    if (!t || !p || !enter || (s = ul_process_find(t, pid)) == 0 || s->state != UL_READY ||
        !ul_user_range(p, s->space, s->entry, 1, 0) ||
        !ul_user_range(p, s->space, s->stack - 4, 4, 1))
        return 0;
    if (!ul_process_start(t, pid))
        return 0;
    int ok = enter(ctx, s->space, s->entry, s->stack, &code);
    ul_process_exit(t, pid, ok ? code : 0xffffffffu);
    return ok != 0;
}
