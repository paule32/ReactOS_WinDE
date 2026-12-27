#include "../../../include/boot_api50.h"
/* Opt-in hardware selftest; only the dedicated, generated fixture disk.
 * This deliberately is NOT a general untrusted process scheduler. */
#include "../invoke.h"
#include "probe_hashes50.h"
#include "boot_support.h"
static int hash_file(fat32 *fs, const char *path, ul32 expected, ul32 size)
{
    fatfile f;
    ul8 buf[512];
    ul32 h = 2166136261u, got;
    if (fat_open(fs, path, &f) || f.size != size)
        return 0;
    while (f.pos < f.size)
    {
        if (fat_read(&f, buf, sizeof buf, &got) || !got)
            return 0;
        for (ul32 i = 0; i < got; i++)
            h = (h ^ buf[i]) * 16777619u;
    }
    return h == expected;
}
static int fixture_disk(fat32 *fs)
{
    for (ul32 i = 0; i < sizeof probe_hashes / sizeof probe_hashes[0]; i++)
    {
        if (!hash_file(fs, probe_hashes[i].name, probe_hashes[i].hash, probe_hashes[i].size))
            return 0;
    }
    return 1;
}
static ul32 pte(boot_env50 *e, ul32 sp, ul32 va)
{
    ul32 *d = phys(e, sp), *pt;
    if (!d || (d[va >> 22] & 5) != 5)
        return 0;
    pt = phys(e, d[va >> 22] & PTE_ADDR);
    return pt ? pt[(va >> 12) & 1023] : 0;
}
static void init_invoker(ul_invoker50 *i, ul_shared50 *sh, ul_processes *ps, ul_loader50 *l,
                         fat32 *fs, boot_env50 *e)
{
    *i = (ul_invoker50){0};
    i->service.platform = &sh->platform;
    i->service.processes = ps;
    i->service.loader = l;
    i->service.fs = fs;
    i->enter = ul_cpu_enter46;
    i->esp0 = e->esp0;
}
static int close_process(ul_processes *ps, ul_loader50 *l)
{
    ul_process *p = ul_process_find(ps, l->pid);
    ul32 pid;
    int ok;
    if (!p)
        return !l->processes;
    pid = p->pid;
    if (p->state == UL_READY)
        ul_process_exit(ps, pid, 0);
    ok = ul_loader_destroy50(l);
    if (!ul_process_reap(ps, pid))
        ok = 0;
    return ok;
}
static int boot_test(boot_env50 *e, fat32 *fs)
{
    ul_shared50 *sh = allocate(e, sizeof(*sh));
    ul_processes *ps = allocate(e, sizeof(*ps));
    ul_loader50 *a = allocate(e, sizeof(*a)), *b = allocate(e, sizeof(*b));
    ul_invoker50 ia, ib;
    ul_process *x = 0, *y = 0;
    ul32 result, code, private_a, private_b, saved0 = *e->esp0;
    int initialized = 0, ok = 0;
    ul_platform43 raw = {e, e->directory, e->pa, e->pf, phys, allocate, release};
    if (!sh || !ps || !a || !b)
        goto done;
    zero(a, sizeof(*a));
    zero(b, sizeof(*b));
    if (!ul_shared_init50(sh, &raw) || !ul_process_init(ps, &sh->backend))
        goto done;
    initialized = 1;
    init_invoker(&ia, sh, ps, a, fs, e);
    init_invoker(&ib, sh, ps, b, fs, e);
    message("UL50 LOAD A\n");
    x = ul_spawn_auto50(a, ps, &sh->platform, sh, fs, "PROBE   EXE", 0, "", ul_dll_invoke50, &ia);
    if (!x)
        goto done;
    message("UL50 LOAD B\n");
    y = ul_spawn_auto50(b, ps, &sh->platform, sh, fs, "PROBE   EXE", 0, "", ul_dll_invoke50, &ib);
    if (!y)
        goto done;
    code = pte(e, x->space, 0x61001000) & PTE_ADDR;
    private_a = pte(e, x->space, 0x61003000) & PTE_ADDR;
    private_b = pte(e, y->space, 0x61003000) & PTE_ADDR;
    if (!code || code != (pte(e, y->space, 0x61001000) & PTE_ADDR) || !private_a || !private_b ||
        private_a == private_b)
        goto done;
    message("UL50 SHARED RX OK\n");
    if (!ul_exec50(&ia, x->pid, &result) || result != 42)
        goto done;
    message("UL50 RING3 A OK\n");
    if (!close_process(ps, a))
        goto done;
    x = 0;
    if (!ul_exec50(&ib, y->pid, &result) || result != 42)
        goto done;
    message("UL50 RING3 B OK\n");
    if (!close_process(ps, b))
        goto done;
    y = 0;
    x = ul_spawn_auto50(a, ps, &sh->platform, sh, fs, "FAULT   EXE", 0, "", ul_dll_invoke50, &ia);
    if (!x)
        goto done;
    if (ul_exec50(&ia, x->pid, &result) || result != 0xc000000eu || cr3() != (ul32)e->directory ||
        ul_cpu_current46 || *e->esp0 != saved0)
        goto done;
    if (!close_process(ps, a))
        goto done;
    x = 0;
    message("UL50 USER FAULT CONTAINED\n");
    for (ul32 i = 0; i < UL_SHARED_LIMIT; i++)
        if (sh->pages[i].refs)
            goto done;
    ok = 1;
done:
    if (initialized)
    {
        if (a->processes && a->pid && !close_process(ps, a))
            ok = 0;
        if (b->processes && b->pid && !close_process(ps, b))
            ok = 0;
    }
    release(e, b);
    release(e, a);
    release(e, ps);
    release(e, sh);
    if (((block50 *)ARENA)->size != arena_committed178 || ((block50 *)ARENA)->used)
        ok = 0;
    return ok;
}
static int boot_main(boot_env50 *e)
{
    ul16 tr;
    ul32 before, lo, hi, handler;
    int ok;
    fat32 fs;
    ata_disk disk = {0x1f0, 0x3f6, 1, 0, 0};
    __asm__ volatile("str %0" : "=r"(tr));
    if (!e || !e->directory || !e->esp0 || !e->idt || !e->pa || !e->pf || !e->free_pages ||
        tr != 0x28 || cr3() != (ul32)e->directory)
        return 0;
    if (ata_pio_identify(&disk) || fat_mount(&fs, &disk, ata_pio_read, 0, disk.sectors) ||
        !fixture_disk(&fs))
    {
        message("UL50 SELFTEST SKIP (dedicated fixture disk missing/mismatch)\n");
        return 2;
    }
    before = *e->free_pages;
    if (!arena_start(e))
        return 0;
    lo = e->idt[0x80 * 2];
    hi = e->idt[0x80 * 2 + 1];
    handler = (ul32)ul_cpu_gate46;
    e->idt[0x80 * 2] = (handler & 65535u) | (8u << 16);
    e->idt[0x80 * 2 + 1] = (handler & 0xffff0000u) | 0xee00u;
    ok = boot_test(e, &fs);
    e->idt[0x80 * 2] = lo;
    e->idt[0x80 * 2 + 1] = hi;
    arena_stop(e);
    if (*e->free_pages != before)
        ok = 0;
    message(ok ? "UL50 SELFTEST OK\n" : "UL50 SELFTEST FAIL\n");
    return ok;
}
__attribute__((section(".ul_api"), used)) const struct
{
    ul32 magic, version;
    int (*entry)(boot_env50 *);
    void (*fault)(ul32);
} ul_boot_api = {REDE_BOOT_API_MAGIC, REDE_BOOT_PROBE_VERSION, boot_main, ul_cpu_abort46};

_Static_assert(sizeof(ul_boot_api)==(2u+REDE_BOOT_PROBE_ENTRIES)*sizeof(ul32),
               "Ring-3 boot module API table size");
