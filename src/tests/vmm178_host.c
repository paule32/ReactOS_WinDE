#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <stdio.h>
typedef uint32_t ul32;
typedef uint8_t ul8;
#define REDE_ARENA_HOST178 1
#define ARENA_SIZE REDE_ARENA_MAX229
#include "../kernel/userland/boot/boot_support.h"
#define FRAMES 4200
static ul8 data[FRAMES][4096];
static ul8 used[FRAMES];
static ul32 dir[1024], budget = FRAMES, live;
static void *phys(void *c, ul32 a)
{
    (void)c;
    return a >= 4096 && a / 4096 < FRAMES ? data[a / 4096] : 0;
}
static ul32 pa(void *c)
{
    (void)c;
    if (!budget)
        return 0;
    for (ul32 i = 1; i < FRAMES; i++)
        if (!used[i])
        {
            used[i] = 1;
            live++;
            budget--;
            memset(data[i], 0xa5, 4096);
            return i * 4096;
        }
    return 0;
}
static void pf(void *c, ul32 a)
{
    (void)c;
    assert(a / 4096 < FRAMES && used[a / 4096]);
    used[a / 4096] = 0;
    live--;
    budget++;
}
static ul32 previous[ARENA_SIZE/4096u];
static void flush(void)
{
    for (unsigned i = 0; i < ARENA_SIZE/4096u; i++)
    {
        ul32 *pt = phys(0, dir[(ARENA >> 22)+i/1024u] & PTE_ADDR);
        ul32 val = pt ? pt[i%1024u] : 0;
        if (val == previous[i])
            continue;
        void *p = (void *)(uintptr_t)(ARENA + i * 4096u);
        assert(!mprotect(p, 4096, val & 1 ? PROT_READ | PROT_WRITE : PROT_NONE));
        if (val & 1)
            memcpy(p, phys(0, val & PTE_ADDR), 4096);
        previous[i] = val;
    }
}
int main(void)
{
    assert(mmap((void *)(uintptr_t)ARENA, ARENA_SIZE, PROT_NONE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1,
                0) == (void *)(uintptr_t)ARENA);
    boot_env50 e = {.directory = dir, .pa = pa, .pf = pf};
    budget = 5;
    assert(!arena_start(&e) && !live && !arena_committed178 && !dir[ARENA >> 22]);
    budget = FRAMES;
    assert(arena_start(&e) && live == 16+ARENA_TABLES229 && arena_committed178 == ARENA_MIN);
    ul32 pde[ARENA_TABLES229];
    for(unsigned j=0;j<ARENA_TABLES229;j++){pde[j]=dir[(ARENA>>22)+j];assert((pde[j]&7u)==3u);}
    /* Already cloned address spaces keep the same supervisor PDEs. */
    ul32 cloned[1024];memcpy(cloned,dir,sizeof cloned);
    ul8 *a = allocate(&e, 24000);
    assert(a);
    memset(a, 0x33, 24000);
    ul8 *b = allocate(&e, 3 * 1024 * 1024);
    assert(b && arena_committed178 > 3 * 1024 * 1024 && dir[ARENA >> 22] == pde[0]);
    assert(b[1024] == 0 && b[3 * 1024 * 1024 - 1] == 0);
    memset(b, 0x55, 3 * 1024 * 1024);
    assert(a[23999] == 0x33);
    /* Realistic large staging allocation crossing several PDEs. */
    ul8 *large=allocate(&e,6*1024*1024);
    assert(large && arena_committed178>9*1024*1024);
    large[0]=0x71;large[4*1024*1024]=0x72;large[6*1024*1024-1]=0x73;
    for(unsigned j=0;j<ARENA_TABLES229;j++)assert(dir[(ARENA>>22)+j]==pde[j]&&cloned[(ARENA>>22)+j]==pde[j]);
    assert(large[0]==0x71&&large[4*1024*1024]==0x72&&large[6*1024*1024-1]==0x73);
    release(&e,large);
    assert(arena_committed178<4*1024*1024);
    ul32 n = live, commit = arena_committed178;
    budget = 2;
    assert(!allocate(&e, 100000));
    assert(live == n && arena_committed178 == commit && arena_valid178() && b[0] == 0x55);
    budget = FRAMES - live;
    release(&e, b + 1);
    assert(live == n);
    release(&e, b);
    assert(live == 16+ARENA_TABLES229 && arena_committed178 == ARENA_MIN && a[0] == 0x33);
    release(&e, a);
    assert(((block50 *)(uintptr_t)ARENA)->size == ARENA_MIN);
    assert(!allocate(&e, 0) && !allocate(&e, 0xffffffffu));
    a = allocate(&e, ARENA_SIZE - BLOCK_SIZE);
    assert(a && arena_committed178 == ARENA_SIZE);
    assert(!allocate(&e, 1));
    release(&e, a);
    assert(arena_committed178 == ARENA_MIN && live == 16+ARENA_TABLES229);
    arena_stop(&e);
    assert(!live && !arena_committed178 && !dir[ARENA >> 22]);
    assert(arena_start(&e));
    arena_stop(&e);
    assert(!live);
    puts("VMM229: multi-PDE growth, rollback, trim, stable cloned PDEs, zeroing and teardown OK");
    return 0;
}
