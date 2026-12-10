#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define REDE_TEXTUI_MODULE 1
#include "../kernel/userland/shell_service.c"
#define PAGES 1200u
static unsigned char pool[PAGES][4096];
static unsigned char used[PAGES];
static ul32 kd[1024];
static int fail_after = -1;
static ul32 allocpage(void *c)
{
    (void)c;
    if (fail_after == 0)
        return 0;
    if (fail_after > 0)
        fail_after--;
    for (unsigned i = 1; i < PAGES; i++)
        if (!used[i])
        {
            used[i] = 1;
            memset(pool[i], 0xaa, 4096);
            return i * 4096;
        }
    return 0;
}
static void freepage(void *c, ul32 p)
{
    (void)c;
    assert(p / 4096 < PAGES && used[p / 4096]);
    used[p / 4096] = 0;
}
static void *phys(void *c, ul32 p)
{
    (void)c;
    return p / 4096 < PAGES ? pool[p / 4096] : 0;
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
static unsigned count(void)
{
    unsigned n = 0;
    for (unsigned i = 1; i < PAGES; i++)
        n += used[i];
    return n;
}
int main(void)
{
    ul_platform43 t = {0, kd, allocpage, freepage, phys, alloc, release};
    ul_backend b;
    ul32 a, c;
    assert(ul_platform_backend(&t, &b));
    assert(b.create(b.ctx, &a) && b.create(b.ctx, &c));
    assert(count() == 2);
    ul32 n = 2 * 1024 * 1024 + 32, va = ul_vm_alloc(&t, a, n);
    assert(va == UL_VM_LOW);
    assert(ul_user_range(&t, a, va, n, 1) && !ul_user_range(&t, c, va, n, 0));
    ul32 cv = ul_vm_alloc(&t, c, 4096);
    assert(cv == va);
    assert(!ul_vm_free(&t, a, va + 4096));
    assert(ul_vm_free(&t, c, cv));
    assert(!ul_vm_free(&t, c, cv));
    unsigned pages = count();
    fail_after = 5;
    assert(!ul_vm_alloc(&t, a, 1024 * 1024));
    assert(count() == pages);
    fail_after = -1;
    /* A normal image mapping is never released by the dynamic heap API. */
    ul32 mapped = UL_VM_LOW + 3 * 1024 * 1024;
    assert(b.map(b.ctx, a, mapped, 0, 4096, 0x80000000u));
    assert(!ul_vm_free(&t, a, mapped));
    assert(ul_vm_free(&t, a, va));
    assert(ul_user_range(&t, a, mapped, 4096, 1));
    /* The actual clipboard syscall helper copies across two independent page tables. */
    static ul_shell54 shell;
    shell.shell_space70 = a;
    ul32 cb = ul_vm_alloc(&t, c, 1100000u);
    assert(cb);
    static unsigned char pattern[4096], readback[4096];
    for (unsigned i = 0; i < sizeof pattern; i++)
        pattern[i] = (unsigned char)(i * 19u);
    assert(ul_copy46(&t, c, cb, pattern, sizeof pattern, 1));
    assert(ul_copy46(&t, c, cb + 1095904u, pattern, sizeof pattern, 1));
    assert(clipboard143(&shell, &t, c, REDE_CLIP_SET, cb, 1100000u) == 0);
    assert(clipboard143(&shell, &t, c, REDE_CLIP_SIZE, 0, 0) == 1100000u);
    assert(clipboard143(&shell, &t, c, REDE_CLIP_SET, cb, 1100000u + 4096u) == REDE54_ERR &&
           shell.clipboard_size143 == 1100000u);
    fail_after = 0;
    assert(clipboard143(&shell, &t, c, REDE_CLIP_SET, cb, 1100000u) == REDE54_ERR &&
           shell.clipboard_size143 == 1100000u);
    fail_after = -1;
    assert(ul_vm_free(&t, c, cb));
    cb = ul_vm_alloc(&t, c, 1100000u);
    assert(cb);
    assert(clipboard143(&shell, &t, c, REDE_CLIP_GET, cb, 1100000u) == 0);
    assert(ul_copy46(&t, c, cb + 1095904u, readback, sizeof readback, 0) &&
           !memcmp(pattern, readback, sizeof pattern));
    assert(clipboard143(&shell, &t, c, REDE_CLIP_SET, 0, 0) == 0 && !shell.clipboard_size143);
    b.destroy(b.ctx, a);
    b.destroy(b.ctx, c);
    assert(count() == 0);
    puts(
        "Stage143: private page allocation >2 MiB, isolation, exact-base free, OOM rollback, 1.1 MB kernel clipboard and process cleanup OK");
    return 0;
}
