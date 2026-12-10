#include "../kernel/userland/boot/pagefile.h"
#include "../kernel/userland/process_runtime.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern int fat_dos_attr(fat32 *, const char *, u8, u8, u8 *);
#define SECTORS 16384u
#define SPF (SECTORS/128u)
#define DATA (1u+2u*SPF)
#define PAGES 9u
static unsigned char disk[SECTORS][512], pool[PAGES][4096], used[PAGES];
static ul32 kd[1024];
static ul_processes ps;
static int fail_read, fail_write;
static int rd(void *c, u32 l, void *b)
{
    (void)c;
    if (l >= SECTORS || fail_read)
        return -1;
    memcpy(b, disk[l], 512);
    return 0;
}
static int wr(void *c, u32 l, void *b)
{
    (void)c;
    if (l >= SECTORS || fail_write)
        return -1;
    memcpy(disk[l], b, 512);
    return 0;
}
static ul32 pa(void *c)
{
    (void)c;
    for (unsigned i = 1; i < PAGES; i++)
        if (!used[i])
        {
            used[i] = 1;
            return i * 4096;
        }
    return 0;
}
static void pf(void *c, ul32 p)
{
    (void)c;
    assert(p / 4096 < PAGES && used[p / 4096]);
    used[p / 4096] = 0;
}
static void *phys(void *c, ul32 p)
{
    (void)c;
    return p / 4096 < PAGES ? pool[p / 4096] + p % 4096 : 0;
}
static void *alloc(void *c, ul32 n)
{
    (void)c;
    return malloc(n);
}
static void release(void *c, void *p)
{
    (void)c;
    free(p);
}
static ul32 *pte(ul32 space, ul32 va)
{
    ul32 *d = phys(0, space), *pt = phys(0, d[va >> 22] & ~4095u);
    return &pt[(va >> 12) & 1023];
}
int main(void)
{
    fat32 fs = {0, rd, wr, SECTORS, 1, DATA, SECTORS - DATA, 2, SPF, 1, 2};
    memset(disk[1] + 8, 255, 4);
    memcpy(disk[1 + SPF], disk[1], 512);
    ul_platform43 t = {0, kd, pa, pf, phys, alloc, release};
    ul_pagefile144 file = {0};
    fatfile f;
    u32 n;
    u8 attr = 0;
    static unsigned char a[4096], b[4096];
    assert(!fat_create(&fs, PAGEFILE144_NAME, &f));
    assert(!fat_write_extend(&f, "KEEP", 4, &n) && n == 4);
    assert(!ul_pagefile_open144(&file, &fs, &t, 32));
    assert(!fat_open(&fs, PAGEFILE144_NAME, &f) && f.size == 4 && !fat_read(&f, b, 4, &n) &&
           !memcmp(b, "KEEP", 4));
    assert(!fat_delete(&fs, PAGEFILE144_NAME));
    assert(ul_pagefile_open144(&file, &fs, &t, 32));
    assert(!fat_open(&fs, PAGEFILE144_NAME, &f) && f.size == 33 * 4096);
    assert(!fat_dos_attr(&fs, PAGEFILE144_NAME, 0, 0, &attr) && (attr & 7) == 7);
    memset(a, 0x71, sizeof a);
    assert(ul_pagefile_write144(&file, 0, a) && ul_pagefile_read144(&file, 0, b) &&
           !memcmp(a, b, sizeof a));
    ul_pagefile_close144(&file);
    assert(ul_pagefile_open144(&file, &fs, &t, 32));
    ul_backend be;
    ul32 x, y;
    assert(ul_platform_backend(&t, &be) && be.create(be.ctx, &x) && be.create(be.ctx, &y));
    ps.slots[0] = (ul_process){.pid = 1, .space = x, .state = UL_READY};
    ps.slots[1] = (ul_process){.pid = 2, .space = y, .state = UL_READY};
    unsigned char bitmap[4];
    ul_swap144 sw = {.platform = &t,
                     .processes = &ps,
                     .ctx = &file,
                     .read = ul_pagefile_read144,
                     .write = ul_pagefile_write144,
                     .bitmap = bitmap,
                     .slots = 32};
    assert(ul_swap_bind144(&sw));
    ul32 va = ul_vm_alloc(&t, x, 10 * 4096), vb = ul_vm_alloc(&t, y, 4 * 4096);
    assert(va == UL_VM_LOW && vb == va && sw.used && sw.page_out && !ul_swap_unbind144(&sw));
    for (unsigned j = 0; j < 2; j++)
        for (unsigned i = 0; i < (j ? 4u : 10u); i++)
        {
            memset(a, 17 + j * 50 + i, sizeof a);
            assert(ul_copy46(&t, j ? y : x, va + i * 4096, a, 4096, 1));
        }
    for (unsigned j = 0; j < 2; j++)
        for (unsigned i = 0; i < (j ? 4u : 10u); i++)
        {
            memset(a, 17 + j * 50 + i, sizeof a);
            assert(ul_copy46(&t, j ? y : x, va + i * 4096, b, 4096, 0) && !memcmp(a, b, sizeof a));
        }
    assert(sw.page_in > 0);
    unsigned i = 0;
    while (i < 10 && (*pte(x, va + i * 4096) & 1))
        i++;
    assert(i < 10);
    ul32 target = va + i * 4096, old = *pte(x, target), errors = sw.io_errors;
    fail_read = 1;
    assert(!ul_swap_pagein144(&t, x, target) && *pte(x, target) == old &&
           sw.io_errors == errors + 1);
    fail_read = 0;
    assert(ul_swap_pagein144(&t, x, target));
    memset(a, 17 + i, 4096);
    assert(ul_copy46(&t, x, target, b, 4096, 0) && !memcmp(a, b, 4096));
    fail_write = 1;
    assert(!ul_vm_alloc(&t, x, 5 * 4096));
    fail_write = 0;
    assert(!ul_vm_alloc(&t, x, 100 * 4096));
    for (i = 0; i < 10; i++)
    {
        memset(a, 17 + i, 4096);
        assert(ul_copy46(&t, x, va + i * 4096, b, 4096, 0) && !memcmp(a, b, 4096));
    }
    assert(!ul_user_range(&t, y, va + 8 * 4096, 4096, 0));
    assert(ul_vm_free(&t, x, va));
    be.destroy(be.ctx, x);
    ps.slots[0].pid = 0;
    be.destroy(be.ctx, y);
    ps.slots[1].pid = 0;
    assert(!sw.used && ul_swap_unbind144(&sw));
    for (i = 1; i < PAGES; i++)
        assert(!used[i]);
    ul_pagefile_close144(&file);
    puts(
        "Stage144: FAT pagefile, isolation, eviction, page-in, IO failure, rollback and cleanup OK");
    return 0;
}
