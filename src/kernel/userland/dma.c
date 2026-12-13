#include "dma.h"
#include "../../userland/shell32/abi.h"
#define PAGE 4096u
#define MASK 0xfffff000u
static int owned_page(const ul8 *used, const ul8 *owned, ul32 a)
{
    if (a < 0x200000u || a >= DMA115_LIMIT || (a & (PAGE - 1)))
        return 0;
    ul32 n = a / PAGE;
    unsigned bit = 1u << (n & 7);
    return (used[n >> 3] & owned[n >> 3] & bit) != 0;
}
static int contains(ul32 base, ul32 a)
{
    return a >= base && a - base < DMA115_BYTES;
}
static unsigned check_table(ul32 base, const ul8 *used, const ul8 *owned, const ul_platform43 *p,
                            ul32 table, int entries)
{
    if (contains(base, table))
        return DMA115_MAPPING;
    if (!owned_page(used, owned, table))
        return DMA115_MAP_INVALID;
    if (!entries)
        return 0;
    const ul32 *pt = p->phys(p->ctx, table);
    if (!pt)
        return DMA115_MAP_INVALID;
    for (unsigned j = 0; j < 1024; j++)
        if ((pt[j] & 1) && contains(base, pt[j] & MASK))
            return DMA115_MAPPING;
    return 0;
}
unsigned ul_dma_audit115(const rede_net70 *q, const ul8 *used, const ul8 *owned,
                         const ul_platform43 *p, ul32 kd, const ul_processes *ps, ul32 ahci,
                         ul32 *count)
{
    *count = 0;
    if (!q || !used || !owned || !p || !p->phys || !p->kernel_dir || !ps || q->result ||
        q->reserved[0] != N92_ACK0 || q->reserved[1] != N92_ACK1 ||
        q->length > 2 * sizeof(rede_adapter105) || q->length % sizeof(rede_adapter105))
        return DMA115_RECORD;
    ul32 bases[2] = {0};
    unsigned result = 0;
    for (unsigned off = 0; off < q->length; off += sizeof(rede_adapter105))
    {
        rede_adapter105 a;
        for (unsigned i = 0; i < sizeof a; i++)
            ((ul8 *)&a)[i] = q->data[off + i];
        /* A lost NIC can still own DMA buffers; include it in the audit. */
        if (a.status != N92_NIC_READY && a.status != N92_NIC_LOST && !a.dma)
            continue;
        ul32 base = a.dma;
        (*count)++;
        if (base < 0x200000u || base > DMA115_LIMIT - DMA115_BYTES || (base & (PAGE - 1)))
        {
            result |= DMA115_RANGE;
            continue;
        }
        for (unsigned j = 0; j < 2; j++)
            if (bases[j] && (contains(base, bases[j]) || contains(bases[j], base)))
                result |= DMA115_OVERLAP;
        bases[off / sizeof(rede_adapter105)] = base;
        for (ul32 addr = base; addr < base + DMA115_BYTES; addr += PAGE)
            if (!owned_page(used, owned, addr))
                result |= DMA115_OWNERSHIP;
        if (ahci && contains(base, ahci))
            result |= DMA115_AHCI;
        if (contains(base, kd))
            result |= DMA115_MAPPING;
        else if (!owned_page(used, owned, kd))
            result |= DMA115_MAP_INVALID;
        /* Identity mappings of the DMA pages are intentional. Check page table
   * storage and the supervisor arena's backing pages, not identity PTEs. */
        for (unsigned i = 0; i < 1024; i++)
        {
            ul32 de = p->kernel_dir[i];
            if ((de & 1) && !(de & 128))
                result |= check_table(base, used, owned, p, de & MASK, i >= (DMA115_ARENA >> 22) && i < ((DMA115_ARENA+REDE_ARENA_MAX229)>>22));
        }
        for (unsigned i = 0; i < UL_PROCESS_LIMIT; i++)
            if (ps->slots[i].pid && ps->slots[i].space)
            {
                ul32 space = ps->slots[i].space;
                if (contains(base, space))
                {
                    result |= DMA115_MAPPING;
                    continue;
                }
                if (!owned_page(used, owned, space))
                {
                    result |= DMA115_MAP_INVALID;
                    continue;
                }
                const ul32 *d = p->phys(p->ctx, space);
                if (!d)
                {
                    result |= DMA115_MAP_INVALID;
                    continue;
                }
                for (unsigned j = UL_USER_LOW >> 22; j < UL_USER_HIGH >> 22; j++)
                    if ((d[j] & 5) == 5)
                    {
                        if (d[j] & 128)
                            result |= DMA115_MAP_INVALID;
                        else
                            result |= check_table(base, used, owned, p, d[j] & MASK, 1);
                    }
            }
    }
    return result;
}
