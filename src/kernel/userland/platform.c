#include "platform.h"
#define P 1u
#define W 2u
#define U 4u
#define ADDR 0xfffff000u
#define VM_OWN 0x200u
#define VM_FIRST 0x400u
#define VM_LAST 0x800u
static ul_swap144 *swap144;
static void clear(void *p, ul32 n)
{
    ul8 *q = p;
    while (n--)
        *q++ = 0;
}
static void *memalloc(void *c, ul32 n)
{
    ul_platform43 *t = c;
    return t->alloc(t->ctx, n);
}
static void memfree(void *c, void *p)
{
    ul_platform43 *t = c;
    t->release(t->ctx, p);
}
static ul32 page_raw(ul_platform43 *t)
{
    ul32 a = t->page_alloc(t->ctx);
    if (!a)
        return 0;
    if ((a & 4095) || !t->phys(t->ctx, a))
    {
        t->page_free(t->ctx, a);
        return 0;
    }
    clear(t->phys(t->ctx, a), 4096);
    return a;
}
/* Encoded non-present PTEs retain VM_OWN/FIRST/LAST and U/W. High bits
 * contain slot+1, never a physical frame. Slot 0 is represented by 0x1000. */
static int swap_bit(ul_swap144 *s, ul32 k)
{
    return k < s->slots && ((s->bitmap[k >> 3] >> (k & 7)) & 1u);
}
static void swap_mark(ul_swap144 *s, ul32 k, int used)
{
    if (used)
    {
        s->bitmap[k >> 3] |= (ul8)(1u << (k & 7));
        s->used++;
    }
    else
    {
        s->bitmap[k >> 3] &= (ul8) ~(1u << (k & 7));
        s->used--;
    }
}
static int swap_slot(ul_platform43 *t, ul32 e, ul32 *k)
{
    ul_swap144 *s = swap144;
    ul32 slot = (e & ADDR) >> 12;
    if (!s || s->platform != t || (e & (P | W | U | VM_OWN)) != (W | U | VM_OWN) || !slot ||
        !swap_bit(s, slot - 1))
        return 0;
    *k = slot - 1;
    return 1;
}
int ul_swap_bind144(ul_swap144 *s)
{
    if (swap144 || !s || !s->platform || !s->processes || !s->bitmap || s->slots < 2 ||
        s->slots > 0xffffeu || !s->read || !s->write)
        return 0;
    clear(s->bitmap, (s->slots + 7) / 8);
    s->used = s->page_in = s->page_out = s->io_errors = s->cursor = 0;
    s->busy = 0;
    swap144 = s;
    return 1;
}
int ul_swap_unbind144(ul_swap144 *s)
{
    if (!s || swap144 != s || s->used || s->busy)
        return 0;
    swap144 = 0;
    return 1;
}
static int swap_evict(ul_platform43 *t, int for_pagein)
{
    ul_swap144 *s = swap144;
    if (!s || s->platform != t || s->busy || s->used >= s->slots - (for_pagein ? 0u : 1u))
        return 0;
    ul32 slot = 0;
    while (slot < s->slots && swap_bit(s, slot))
        slot++;
    if (slot == s->slots)
        return 0;
    /* Round-robin across process, PDE and PTE. Skip whole absent tables. */
    const ul32 pages = (UL_VM_HIGH - UL_VM_LOW) / 4096, limit = pages * UL_PROCESS_LIMIT;
    ul32 at = s->cursor % limit, scanned = 0;
    while (scanned < limit)
    {
        ul32 proc = at / pages, idx = at % pages, va = UL_VM_LOW + idx * 4096;
        ul_process *p = &s->processes->slots[proc];
        ul32 advance = 1, *e = 0;
        if (!p->pid || p->state == UL_EXITED)
            advance = pages - idx;
        else
        {
            ul32 *d = t->phys(t->ctx, p->space);
            ul32 de = d ? d[va >> 22] : 0;
            if ((de & 7u) == 7u && !(de & 128u))
            {
                ul32 *pt = t->phys(t->ctx, de & ADDR);
                if (pt)
                    e = &pt[(va >> 12) & 1023];
            }
            else
                advance = 1024u - ((va >> 12) & 1023u);
        }
        if (e && (*e & (P | W | U | VM_OWN)) == (P | W | U | VM_OWN))
        {
            ul32 pa = *e & ADDR;
            void *data = t->phys(t->ctx, pa);
            if (data)
            {
                s->busy = 1;
                int ok = s->write(s->ctx, slot, data);
                s->busy = 0;
                if (!ok)
                {
                    s->io_errors++;
                    return 0;
                }
                swap_mark(s, slot, 1);
                *e = ((slot + 1) << 12) | (*e & (W | U | VM_OWN | VM_FIRST | VM_LAST));
                t->page_free(t->ctx, pa);
                s->page_out++;
                s->cursor = (at + 1) % limit;
                return 1;
            }
        }
        if (advance > limit - scanned)
        {
            advance = limit - scanned;
        }
        scanned += advance;
        at = (at + advance) % limit;
    }
    return 0;
}
static ul32 page(ul_platform43 *t)
{
    ul_swap144 *s = swap144;
    if (s && s->platform == t && s->free_pages && *s->free_pages < 32u)
        (void)swap_evict(t, 0);
    ul32 pa = page_raw(t);
    if (!pa && swap_evict(t, 0))
        pa = page_raw(t);
    return pa;
}
static void page_drop(ul_platform43 *t, ul32 e)
{
    ul32 slot;
    if (e & P)
        t->page_free(t->ctx, e & ADDR);
    else if (swap_slot(t, e, &slot))
        swap_mark(swap144, slot, 0);
}
static ul32 *user_pte144(ul_platform43 *t, ul32 space, ul32 va)
{
    if (!t || va < UL_USER_LOW || va >= UL_USER_HIGH)
        return 0;
    ul32 *d = t->phys(t->ctx, space);
    if (!d)
        return 0;
    ul32 de = d[va >> 22];
    if ((de & (P | U)) != (P | U) || (de & 128u))
        return 0;
    ul32 *pt = t->phys(t->ctx, de & ADDR);
    return pt ? &pt[(va >> 12) & 1023] : 0;
}
int ul_swap_pagein144(ul_platform43 *t, ul32 space, ul32 va)
{
    ul32 *e = user_pte144(t, space, va), slot;
    ul_swap144 *s = swap144;
    if (!e || !s || s->busy || va < UL_VM_LOW || va >= UL_VM_HIGH || !swap_slot(t, *e, &slot))
        return 0;
    ul32 pa = page_raw(t);
    if (!pa && swap_evict(t, 1))
        pa = page_raw(t);
    if (!pa)
        return 0;
    s->busy = 1;
    int ok = s->read(s->ctx, slot, t->phys(t->ctx, pa));
    s->busy = 0;
    if (!ok)
    {
        s->io_errors++;
        t->page_free(t->ctx, pa);
        return 0;
    }
    *e = pa | P | (*e & (W | U | VM_OWN | VM_FIRST | VM_LAST));
    swap_mark(s, slot, 0);
    s->page_in++;
    return 1;
}
int ul_swap_resident144(ul_platform43 *t, ul32 space, ul32 va)
{
    ul32 *e = user_pte144(t, space, va);
    return e && ((*e & P) || ul_swap_pagein144(t, space, va));
}
static int create(void *c, ul32 *out)
{
    ul_platform43 *t = c;
    ul32 a, i, *d; /* Existing supervisor PDEs (heap, UI, framebuffer) stay reserved. */
    for (i = UL_USER_LOW >> 22; i < UL_USER_HIGH >> 22; i++)
    {
        if (t->kernel_dir[i] & U)
            return 0;
    }
    a = page(t);
    if (!a)
        return 0;
    d = t->phys(t->ctx, a);
    for (i = 0; i < 1024; i++)
        d[i] = t->kernel_dir[i] & ~U;
    *out = a;
    return 1;
}
static int map(void *c, ul32 a, ul32 va, const ul8 *src, ul32 n, ul32 flags)
{
    ul_platform43 *t = c;
    ul32 *d = t->phys(t->ctx, a), i, j, b, *pt, k;
    ul8 *p;
    if (!d || !n || (n & 4095) || (va & 4095) || va < UL_USER_LOW || va >= UL_USER_HIGH ||
        n > UL_USER_HIGH - va || (flags & 0xa0000000u) == 0xa0000000u)
        return 0;
    for (i = 0; i < n; i += 4096)
    {
        j = (va + i) >> 22;
        k = ((va + i) >> 12) & 1023;
        if (!d[j])
        {
            b = page(t);
            if (!b)
                return 0;
            d[j] = b | P | W | U;
        }
        if ((d[j] & (P | U)) != (P | U))
            return 0;
        pt = t->phys(t->ctx, d[j] & ADDR);
        if (!pt || pt[k])
            return 0;
        b = page(t);
        if (!b)
            return 0;
        p = t->phys(t->ctx, b);
        if (src)
        {
            ul32 x;
            for (x = 0; x < 4096; x++)
                p[x] = src[i + x];
        }
        pt[k] = b | P | U | ((flags & 0x80000000u) ? W : 0);
    }
    return 1;
}
static void destroy(void *c, ul32 a)
{
    ul_platform43 *t = c;
    ul32 *d = t->phys(t->ctx, a), i, j, *pt;
    if (!d)
        return;
    for (i = UL_USER_LOW >> 22; i < UL_USER_HIGH >> 22; i++)
    {
        if ((d[i] & (P | U)) != (P | U))
            continue;
        pt = t->phys(t->ctx, d[i] & ADDR);
        for (j = 0; j < 1024; j++)
            if (pt[j])
                page_drop(t, pt[j]);
        t->page_free(t->ctx, d[i] & ADDR);
    }
    t->page_free(t->ctx, a);
}
int ul_platform_backend(ul_platform43 *t, ul_backend *b)
{
    if (!t || !b || !t->kernel_dir || !t->page_alloc || !t->page_free || !t->phys || !t->alloc ||
        !t->release)
        return 0;
    *b = (ul_backend){t, memalloc, memfree, create, map, destroy};
    return 1;
}
int ul_fat_image(fat32 *fs, const char *path, const ul_backend *b, ul8 **out, ul32 *n)
{
    fatfile f;
    ul8 *m;
    u32 got;
    if (!out || !n)
        return 0;
    *out = 0;
    *n = 0;
    if (!fs || !path || !b || !b->alloc || !b->release || fat_open(fs, path, &f) || !f.size ||
        f.size > UL_MAX_IMAGE)
        return 0;
    m = b->alloc(b->ctx, f.size);
    if (!m)
        return 0;
    if (fat_read(&f, m, f.size, &got) || got != f.size)
    {
        b->release(b->ctx, m);
        return 0;
    }
    *out = m;
    *n = f.size;
    return 1;
}
ul_process *ul_fat_spawn(ul_processes *t, fat32 *fs, const char *path, ul32 base)
{
    ul8 *m;
    ul32 n;
    ul_process *p;
    if (!t || !ul_fat_image(fs, path, &t->ops, &m, &n))
        return 0;
    p = ul_process_create(t, m, n, base);
    t->ops.release(t->ops.ctx, m);
    return p;
}

int ul_user_range(ul_platform43 *t, ul32 space, ul32 va, ul32 n, int write)
{
    ul32 *d, *pt, a, last, need = P | U | (write ? W : 0);
    if (!t || !n || va < UL_USER_LOW || va >= UL_USER_HIGH || n > UL_USER_HIGH - va)
        return 0;
    d = t->phys(t->ctx, space);
    if (!d)
        return 0;
    last = (va + n - 1) & ADDR;
    for (a = va & ADDR;; a += 4096)
    {
        ul32 pde = d[a >> 22];
        if ((pde & need) != need || (pde & 128))
            return 0;
        pt = t->phys(t->ctx, pde & ADDR);
        if (!pt)
            return 0;
        ul32 e = pt[(a >> 12) & 1023], slot;
        if ((e & need) != need && (!(a >= UL_VM_LOW && a < UL_VM_HIGH) || !swap_slot(t, e, &slot) ||
                                   (e & (need & ~P)) != (need & ~P)))
            return 0;
        if (a == last)
            return 1;
    }
}

/* Private page-backed allocations. PTE software bits encode ownership and
 * boundaries; only the kernel changes these bits. Writable data pages;
 * non-PAE i386 paging cannot enforce NX. */
static ul32 *vm_pte(ul_platform43 *t, ul32 *d, ul32 va, int create_table)
{
    ul32 *e = &d[va >> 22];
    if (!*e && create_table)
    {
        ul32 pa = page(t);
        if (!pa)
            return 0;
        *e = pa | P | W | U;
    }
    if ((*e & 7u) != 7u || (*e & 128u))
        return 0;
    ul32 *pt = t->phys(t->ctx, *e & ADDR);
    return pt ? &pt[(va >> 12) & 1023] : 0;
}
static void vm_prune(ul_platform43 *t, ul32 *d, ul32 lo, ul32 hi)
{
    for (ul32 i = lo >> 22; i <= hi >> 22; i++)
    {
        ul32 e = d[i];
        if ((e & 7u) != 7u || (e & 128u))
            continue;
        ul32 *pt = t->phys(t->ctx, e & ADDR);
        if (!pt)
            continue;
        unsigned k = 0;
        while (k < 1024 && !pt[k])
            k++;
        if (k == 1024)
        {
            d[i] = 0;
            t->page_free(t->ctx, e & ADDR);
        }
    }
}
static void vm_clear(ul_platform43 *t, ul32 *d, ul32 base, ul32 n)
{
    for (ul32 i = 0; i < n; i += 4096)
    {
        ul32 *e = vm_pte(t, d, base + i, 0);
        if (e && (*e & VM_OWN))
        {
            ul32 old = *e;
            *e = 0;
            page_drop(t, old);
        }
    }
}
ul32 ul_vm_alloc(ul_platform43 *t, ul32 space, ul32 n)
{
    if (!t || !n || n > UL_VM_HIGH - UL_VM_LOW)
        return 0;
    n = (n + 4095u) & ADDR;
    ul32 *d = t->phys(t->ctx, space);
    if (!d)
        return 0;
    ul32 start = 0, run = 0;
    for (ul32 va = UL_VM_LOW; va < UL_VM_HIGH; va += 4096)
    {
        ul32 pde = d[va >> 22];
        ul32 *e = vm_pte(t, d, va, 0);
        if ((pde && !e) || (e && *e))
        {
            run = 0;
            continue;
        }
        if (!run)
            start = va;
        run += 4096;
        if (run == n)
            break;
    }
    if (run != n)
        return 0;
    ul32 i = 0;
    for (; i < n; i += 4096)
    {
        ul32 *e = vm_pte(t, d, start + i, 1);
        if (!e || *e)
            break;
        ul32 pa = page(t);
        if (!pa)
            break;
        *e = pa | P | W | U | VM_OWN | (i ? 0 : VM_FIRST) | (i + 4096 == n ? VM_LAST : 0);
    }
    if (i != n)
    {
        vm_clear(t, d, start, i);
        vm_prune(t, d, start, start + i);
        return 0;
    }
    return start;
}
int ul_vm_free(ul_platform43 *t, ul32 space, ul32 base)
{
    if (!t || base < UL_VM_LOW || base >= UL_VM_HIGH || (base & 4095))
        return 0;
    ul32 *d = t->phys(t->ctx, space);
    if (!d)
        return 0;
    ul32 n = 0;
    for (ul32 va = base; va < UL_VM_HIGH; va += 4096)
    {
        ul32 *e = vm_pte(t, d, va, 0);
        ul32 slot;
        if (!e || (*e & (W | U | VM_OWN | VM_FIRST)) != (W | U | VM_OWN | (n ? 0 : VM_FIRST)) ||
            (!(*e & P) && !swap_slot(t, *e, &slot)))
            return 0;
        n += 4096;
        if (*e & VM_LAST)
        {
            vm_clear(t, d, base, n);
            vm_prune(t, d, base, base + n - 1);
            return 1;
        }
    }
    return 0;
}
