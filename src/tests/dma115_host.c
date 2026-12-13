#include "../kernel/userland/dma.h"
#include "../userland/shell32/abi.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static ul8 bitmap[8192], owned[8192];
static ul32 kd[1024], arena[1024], arena2[1024], ud[1024], ut[1024];
static const ul32 d1 = 0x400000, d2 = 0x500000, dir = 0x200000, arena_pa = 0x201000,
                  udir = 0x202000, utab = 0x203000;
static void mark(ul32 a)
{
    ul32 n = a / 4096;
    bitmap[n >> 3] |= 1u << (n & 7);
    owned[n >> 3] |= 1u << (n & 7);
}
static void *phys(void *c, ul32 a)
{
    (void)c;
    if (a == dir)
        return kd;
    if (a == arena_pa)
        return arena;
    if (a == 0x206000) return arena2;
    if (a == udir)
        return ud;
    if (a == utab)
        return ut;
    return 0;
}
static void adapter(rede_net70 *q, unsigned i, ul32 base)
{
    rede_adapter105 a = {0};
    a.index = i;
    a.status = N92_NIC_READY;
    a.dma = base;
    memcpy(q->data + i * sizeof a, &a, sizeof a);
}
int main(void)
{
    rede_net70 q = {0};
    q.length = 2 * sizeof(rede_adapter105);
    q.reserved[0] = N92_ACK0;
    q.reserved[1] = N92_ACK1;
    adapter(&q, 0, d1);
    adapter(&q, 1, d2);
    for (unsigned i = 0; i < 16; i++)
    {
        mark(d1 + i * 4096);
        mark(d2 + i * 4096);
    }
    mark(dir);
    mark(arena_pa);
    mark(udir);
    mark(utab);
    mark(0x204000);
    mark(0x205000);
    kd[DMA115_ARENA >> 22] = arena_pa | 3;
    arena[0] = 0x204000 | 3;
    ud[UL_USER_LOW >> 22] = utab | 7;
    ut[0] = 0x205000 | 7;
    ul_platform43 p = {0};
    p.kernel_dir = kd;
    p.phys = phys;
    ul_processes ps = {0};
    ps.slots[0].pid = 1;
    ps.slots[0].space = udir;
    ul32 count = 0;
 #define AUDIT(a) ul_dma_audit115(&q,bitmap,owned,&p,dir,&ps,(a),&count)
    assert(!AUDIT(0) && count == 2);
    adapter(&q, 1, d1 + 4096);
    assert(AUDIT(0) & DMA115_OVERLAP);
    adapter(&q, 1, d2);
    owned[(d1 / 4096) >> 3] &= ~1u;
    assert(AUDIT(0) & DMA115_OWNERSHIP);
    mark(d1);
    arena[0] = d1 | 3;
    assert(AUDIT(0) & DMA115_MAPPING);
    arena[0] = 0x204000 | 3;
    mark(0x206000);kd[(DMA115_ARENA>>22)+3]=0x206000|3;
    arena2[0]=d1|3;
    assert(AUDIT(0)&DMA115_MAPPING);
    arena2[0]=0;
    assert(!AUDIT(0));
    ut[0] = d2 | 7;
    assert(AUDIT(0) & DMA115_MAPPING);
    ut[0] = 0x205000 | 7;
    assert(AUDIT(d2) & DMA115_AHCI);
    adapter(&q, 1, 0x180000);
    assert(AUDIT(0) & DMA115_RANGE);
    adapter(&q, 1, d2);
    q.length--;
    assert(AUDIT(0) == DMA115_RECORD);
    puts("Stage115: DMA PMM ownership, overlap, arena, process and AHCI audit OK");
    return 0;
}
