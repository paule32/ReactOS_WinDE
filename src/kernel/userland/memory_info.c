#include "memory_info.h"
#define PMM_PAGES142 65536u
#define PTE_USER_PRESENT142 5u
#define PTE_ADDRESS142 0xfffff000u
int ul_memory_info142(const ul_processes *ps, const ul_shared50 *sh, const ul8 *bitmap, ul32 total,
                      ul32 free, rede_memory *r)
{
    if (!ps || !sh || !sh->platform.phys || !bitmap || !r || free > total || total > PMM_PAGES142)
        return -1;
    *r = (rede_memory){0};
    r->version = REDE_MEMORY_ABI;
    r->total_pages = total;
    r->free_pages = free;
    ul32 run = 0, actual_free = 0;
    for (ul32 i = 0; i < PMM_PAGES142; i++)
    {
        if (bitmap[i >> 3] & (1u << (i & 7)))
            run = 0;
        else
        {
            actual_free++;
            run++;
            if (run > r->largest_run)
                r->largest_run = run;
        }
    }
    if (actual_free != free)
        return -1;
    for (unsigned j = 0; j < UL_SHARED_LIMIT; j++)
        if (sh->pages[j].phys && sh->pages[j].refs > 1)
        {
            r->shared_pages++;
            r->shared_refs += sh->pages[j].refs;
        }
    for (unsigned i = 0; i < UL_PROCESS_LIMIT; i++)
    {
        const ul_process *p = &ps->slots[i];
        if (!p->pid || p->state == UL_EXITED)
            continue;
        if (r->process_count == REDE_MEMORY_PROCESSES)
            return -1;
        rede_mem_process *m = &r->processes[r->process_count++];
        m->pid = p->pid;
        m->image_bytes = p->size;
        const ul32 *d = sh->platform.phys(sh->platform.ctx, p->space);
        if (!d)
            return -1;
        for (unsigned j = UL_USER_LOW >> 22; j < UL_USER_HIGH >> 22; j++)
            if ((d[j] & PTE_USER_PRESENT142) == PTE_USER_PRESENT142)
            {
                if (d[j] & 128u)
                    return -1; /* User page tables are 4 KiB only. */
                const ul32 *t = sh->platform.phys(sh->platform.ctx, d[j] & PTE_ADDRESS142);
                if (!t)
                    return -1;
                for (unsigned k = 0; k < 1024; k++)
                    if ((t[k] & PTE_USER_PRESENT142) == PTE_USER_PRESENT142)
                    {
                        m->mapped_pages++;
                        ul32 page = t[k] & PTE_ADDRESS142;
                        for (unsigned a = 0; a < UL_SHARED_LIMIT; a++)
                            if (sh->pages[a].phys == page && sh->pages[a].refs > 1)
                            {
                                m->shared_pages++;
                                break;
                            }
                    }
            }
    }
    return 0;
}
