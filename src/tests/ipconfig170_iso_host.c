/* The real ISO9660 reader, hash gate and PE32 loader; no execution of guest code. */
#include "iso9660.h"
#include "pe_loader.h"
#include "../common/sha25675.h"
#include "net_hashes70.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct
{
    struct
    {
        iso_fs55 *cd;
    } service;
} shell_state54;
#include "image.inc"
#include "net_dll231.inc"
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
    assert(live && p);
    live--;
    free(p);
}
static int rd(void *c, ul32 l, void *b)
{
    return fseek(c, (long)l * ISO_BLOCK, SEEK_SET) || fread(b, 1, ISO_BLOCK, c) != ISO_BLOCK;
}
static iso_fs55 iso;
static ul_shared50 shared;
static ul_processes ps;
static ul_loader50 loader;
static fat32 fs;
static FILE *mount_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long z = ftell(f);
    assert(z > 0 && z % ISO_BLOCK == 0);
    assert(iso_mount_capacity55(&iso, f, rd, (ul32)(z / ISO_BLOCK)));
    return f;
}
int main(int argc, char **argv)
{
    assert(argc == 3);
    FILE *f = mount_file(argv[1]);
    shell_state54 s = {{&iso}};
    ul_platform43 raw = {0, kd, pa, pf, ph, ma, mf};
    assert(ul_shared_init50(&shared, &raw) && ul_process_init(&ps, &shared.backend));
    const char *paths[] = {"DBASE      /NET        /IPCONFIGEXE", "WIN32      /NET        /IPCONFIGEXE"};
    ul8 *bytes = 0;
    ul32 n = 0;
    for (unsigned j = 0; j < 2; j++)
    {
        assert(app_image70(&s, paths[j], &shared.backend, &bytes, &n) && n > 1024);
        mf(0, bytes);
        ul_process *p = ul_spawn_source50(&loader, &ps, &shared.platform, &shared, &fs, paths[j], 0,
                                          "DBASE      ", attach231, &loader, app_image70, &s);
        assert(p && p->state == UL_READY);
        assert(ul_get_auto50(&loader, "KERNEL32.DLL") == 0x61100000 &&
               ul_get_auto50(&loader, "WS2_32.DLL") == 0x61200000);
        assert(ul_user_range(&shared.platform, p->space, p->entry, 1, 0) &&
               !ul_user_range(&shared.platform, p->space, p->entry, 1, 1));
        assert(ul_loader_destroy50(&loader) && ul_process_exit(&ps, p->pid, 0) &&
               ul_process_reap(&ps, p->pid));
        assert(!live);
        for (unsigned i = 1; i < 512; i++)
        {
            assert(!used[i]);
        }
    }
    assert(!app_image70(&s, "DBASE      /GIPCFG  EXE", &shared.backend, &bytes, &n) && !bytes &&
           !n);
    fclose(f);
    f = mount_file(argv[2]);
    for (unsigned j = 0; j < 2; j++)
        assert(!app_image70(&s, paths[j], &shared.backend, &bytes, &n) && !bytes && !n && !live);
    fclose(f);
    puts("Stage 170: both PE32 paths, imports, user pages and swapped-image rejection OK");
    return 0;
}
