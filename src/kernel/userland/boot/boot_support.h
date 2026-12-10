/* Shared supervisor virtual arena. One stable PDE, committed on demand. */
#define ARENA 0x56000000u
#ifndef ARENA_SIZE
#define ARENA_SIZE (512u*1024u)
#endif
#define ARENA_MIN (64u*1024u)
#define BLOCK_SIZE 16u
#define PTE_ADDR 0xfffff000u
_Static_assert(ARENA_SIZE >= ARENA_MIN && ARENA_SIZE <= 0x400000u && !(ARENA_SIZE & 4095u),
               "arena must fit one page table");
struct rede_messagebox193;
typedef struct
{
    ul32 *directory, *esp0, *idt;
    ul32 (*pa)(void *);
    void (*pf)(void *, ul32);
    ul32 *free_pages, *total_pages, *ticks;
    const ul8 *pmm_bitmap;
    int (*messagebox193)(const struct rede_messagebox193 *);
} boot_env50;
typedef struct
{
    ul32 size, used, unused1, unused2;
} block50;
static ul32 arena_committed178;
#ifndef REDE_ARENA_HOST178
static void message(const char *s)
{
    while (*s)
    {
        ul8 c = (ul8)*s++;
        __asm__ volatile("outb %0,$0xe9" ::"a"(c));
    }
}
static ul32 cr3(void)
{
    ul32 v;
    __asm__ volatile("mov %%cr3,%0" : "=r"(v));
    return v;
}
static void flush(void)
{
    ul32 v = cr3();
    __asm__ volatile("mov %0,%%cr3" ::"r"(v) : "memory");
}
static void *phys(void *c, ul32 a)
{
    (void)c;
    return a >= 0x200000u && a < 0x10000000u ? (void *)a : 0;
}
#else
static void flush(void);
static void *phys(void *, ul32);
#endif
static void zero(void *p, ul32 n)
{
    ul8 *b = p;
    while (n--)
        *b++ = 0;
}
/* Caller runs on supervisor CR3, with user contexts suspended. The PDE is
 * installed before process creation and remains unchanged until teardown. */
static int arena_commit178(boot_env50 *e, ul32 end)
{
    if (end > ARENA_SIZE || end < arena_committed178 || (end & 4095u))
        return 0;
    ul32 *pt = phys(e, e->directory[ARENA >> 22] & PTE_ADDR);
    if (!pt)
        return 0;
    ul32 start = arena_committed178 / 4096u, i = start;
    for (; i < end / 4096u; i++)
    {
        ul32 a = e->pa(e);
        if (!a)
            goto fail;
        void *p = phys(e, a);
        if (!p || (a & 4095u))
        {
            e->pf(e, a);
            goto fail;
        }
        zero(p, 4096);
        pt[i] = a | 3u;
    }
    flush();
    arena_committed178 = end;
    return 1;
fail:
    while (i > start)
    {
        --i;
        ul32 a = pt[i] & PTE_ADDR;
        pt[i] = 0;
        flush();
        e->pf(e, a);
    }
    return 0;
}
static int arena_start(boot_env50 *e)
{
    if (arena_committed178 || e->directory[ARENA >> 22])
        return 0;
    ul32 table = e->pa(e);
    if (!table)
        return 0;
    ul32 *pt = phys(e, table);
    if (!pt || (table & 4095u))
    {
        e->pf(e, table);
        return 0;
    }
    zero(pt, 4096);
    e->directory[ARENA >> 22] = table | 3u;
    if (!arena_commit178(e, ARENA_MIN))
    {
        e->directory[ARENA >> 22] = 0;
        flush();
        e->pf(e, table);
        return 0;
    }
    block50 *b = (void *)(uintptr_t)ARENA;
    b->size = arena_committed178;
    b->used = 0;
    return 1;
}
static void arena_stop(boot_env50 *e)
{
    ul32 table = e->directory[ARENA >> 22] & PTE_ADDR, *pt = phys(e, table);
    e->directory[ARENA >> 22] = 0;
    flush();
    if (!pt)
        return;
    for (ul32 i = 0; i < arena_committed178 / 4096u; i++)
        if (pt[i] & PTE_ADDR)
            e->pf(e, pt[i] & PTE_ADDR);
    e->pf(e, table);
    arena_committed178 = 0;
}
static int arena_valid178(void)
{
    if (!arena_committed178)
        return 0;
    for (ul32 a = ARENA; a < ARENA + arena_committed178;)
    {
        block50 *b = (void *)(uintptr_t)a;
        if (b->size < BLOCK_SIZE || b->size & 15u || b->size > ARENA + arena_committed178 - a ||
            b->used > 1)
            return 0;
        a += b->size;
    }
    return 1;
}
static void *allocate(void *c, ul32 n)
{
    boot_env50 *e = c;
    if (!n || n > ARENA_SIZE - BLOCK_SIZE || !arena_valid178())
        return 0;
    n = ((n + 15u) & ~15u) + BLOCK_SIZE;
    block50 *last = 0;
    for (ul32 a = ARENA;;)
    {
        block50 *b = (void *)(uintptr_t)a;
        last = b;
        if (!b->used && b->size >= n)
        {
            if (b->size - n >= 32)
            {
                block50 *z = (void *)(uintptr_t)(a + n);
                z->size = b->size - n;
                z->used = 0;
                b->size = n;
            }
            b->used = 1;
            return (void *)(uintptr_t)(a + BLOCK_SIZE);
        }
        a += b->size;
        if (a == ARENA + arena_committed178)
            break;
    }
    ul32 old = arena_committed178, extra = n - (last->used ? 0 : last->size);
    if (extra > ARENA_SIZE - old)
        return 0;
    ul32 end = (old + extra + 4095u) & ~4095u;
    if (!arena_commit178(e, end))
        return 0;
    if (last->used)
    {
        last = (void *)(uintptr_t)(ARENA + old);
        last->size = end - old;
        last->used = 0;
    }
    else
        last->size += end - old;
    /* The new block fits; a second scan is bounded and cannot grow again. */
    return allocate(c, n - BLOCK_SIZE);
}
static void release(void *c, void *p)
{
    boot_env50 *e = c;
    if (!p || !arena_valid178())
        return;
    block50 *last = 0;
    int found = 0;
    for (ul32 a = ARENA; a < ARENA + arena_committed178;)
    {
        block50 *b = (void *)(uintptr_t)a;
        if ((void *)(uintptr_t)(a + BLOCK_SIZE) == p && b->used)
        {
            b->used = 0;
            found = 1;
            break;
        }
        a += b->size;
    }
    if (!found)
        return;
    for (ul32 a = ARENA; a < ARENA + arena_committed178;)
    {
        block50 *b = (void *)(uintptr_t)a;
        ul32 n = a + b->size;
        last = b;
        if (n < ARENA + arena_committed178 && !b->used && !((block50 *)(uintptr_t)n)->used)
        {
            b->size += ((block50 *)(uintptr_t)n)->size;
            continue;
        }
        a = n;
    }
    /* Only the free tail can be decommitted; retain its header, and the minimum. */
    if (last && !last->used)
    {
        ul32 off = (ul32)((uintptr_t)last - ARENA), end = (off + BLOCK_SIZE + 4095u) & ~4095u;
        if (end < ARENA_MIN)
            end = ARENA_MIN;
        if (end < arena_committed178)
        {
            ul32 *pt = phys(e, e->directory[ARENA >> 22] & PTE_ADDR);
            if (!pt)
                return;
            last->size = end - off;
            while (arena_committed178 > end)
            {
                arena_committed178 -= 4096u;
                ul32 i = arena_committed178 / 4096u, a = pt[i] & PTE_ADDR;
                pt[i] = 0;
                flush();
                e->pf(e, a);
            }
        }
    }
}
