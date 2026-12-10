/* Exercise the real PE loader for the new dependency chain (not a CPU emulator). */
#include "pe_loader.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static ul32 pages[512][1024], used[512], kd[1024], live;
static ul32 pa(void *c)
{
    (void)c;
    for (unsigned i = 1; i < 512; i++)
        if (!used[i])
        {
            used[i] = 1;
            return i * 4096;
        }
    return 0;
}
static void pf(void *c, ul32 a)
{
    (void)c;
    assert(a / 4096 < 512 && used[a / 4096]);
    used[a / 4096] = 0;
}
static void *ph(void *c, ul32 a)
{
    (void)c;
    return a < 512 * 4096 ? pages[a / 4096] : 0;
}
static void *ma(void *c, ul32 n)
{
    (void)c;
    void *p = malloc(n);
    if (p)
        live++;
    return p;
}
static void mf(void *c, void *p)
{
    (void)c;
    assert(live);
    live--;
    free(p);
}
static ul_shared50 shared;
static ul_processes ps;
static ul_loader50 loader;
static fat32 fs;
static int source(void *ctx, const char *path, const ul_backend *b, ul8 **out, ul32 *n)
{
    char name[16], full[1024];
    const char *p = path;
    *out = 0;
    *n = 0;
    if (strncmp(p, "DBASE      /", 12))
        return 0;
    p += 12;
    if (strlen(p) != 11)
        return 0;
    unsigned j = 0;
    for (unsigned i = 0; i < 8; i++)
        if (p[i] != ' ')
            name[j++] = p[i];
    name[j++] = '.';
    for (unsigned i = 8; i < 11; i++)
        if (p[i] != ' ')
            name[j++] = p[i];
    name[j] = 0;
    if (strcmp(name, "WDMHOST.EXE") && strcmp(name, "USER32.DLL") && strcmp(name, "WDM.DLL") &&
        strcmp(name, "KERNEL32.DLL"))
        return 0;
    int size = snprintf(full, sizeof full, "%s/%s", (const char *)ctx, name);
    if (size < 0 || (unsigned)size >= sizeof full)
        return 0;
    FILE *f = fopen(full, "rb");
    if (!f)
        return 0;
    if (fseek(f, 0, SEEK_END))
    {
        fclose(f);
        return 0;
    }
    long z = ftell(f);
    if (z <= 0 || z > 1048576 || fseek(f, 0, SEEK_SET))
    {
        fclose(f);
        return 0;
    }
    ul8 *m = b->alloc(b->ctx, (ul32)z);
    if (!m)
    {
        fclose(f);
        return 0;
    }
    if (fread(m, 1, (size_t)z, f) != (size_t)z)
    {
        b->release(b->ctx, m);
        fclose(f);
        return 0;
    }
    fclose(f);
    *out = m;
    *n = (ul32)z;
    return 1;
}
int main(int argc, char **argv)
{
    assert(argc == 2);
    ul_platform43 raw = {0, kd, pa, pf, ph, ma, mf};
    assert(ul_shared_init50(&shared, &raw) && ul_process_init(&ps, &shared.backend));
    ul_process *p =
        ul_spawn_source50(&loader, &ps, &shared.platform, &shared, &fs, "DBASE      /WDMHOST EXE",
                          0, "DBASE      ", 0, 0, source, argv[1]);
    assert(p && p->state == UL_READY);
    assert(p->space && p->entry >= 0x62500000u);
    assert(ul_get_auto50(&loader, "USER32.DLL") == 0x61600000u);
    assert(ul_get_auto50(&loader, "WDM.DLL") == 0x61500000u);
    assert(ul_get_auto50(&loader, "KERNEL32.DLL") == 0x61100000u);
    ul32 addr;
    assert(ul_export_auto50(&loader, 0x61500000u, "WdmDispatch", 0, &addr));
    assert(ul_user_range(&shared.platform, p->space, addr, 1, 0) &&
           !ul_user_range(&shared.platform, p->space, addr, 1, 1));
    assert(ul_export_auto50(&loader, 0x61600000u, "UserDesktopDispatch", 0, &addr));
    assert(ul_export_auto50(&loader, 0x61100000u, "RedeDesktopVersion", 0, &addr));
    assert(ul_user_range(&shared.platform, p->space, UL_STACK_TOP - UL_STACK_SIZE, 68, 1));
    ul32 pid = p->pid;
    assert(ul_loader_destroy50(&loader) && ul_process_exit(&ps, pid, 0) &&
           ul_process_reap(&ps, pid));
    assert(!live);
    for (unsigned i = 1; i < 512; i++)
        assert(!used[i]);
    puts("WDM PE loader chain and page permissions OK");
    return 0;
}
