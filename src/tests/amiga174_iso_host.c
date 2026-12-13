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
    iso_fs55 iso;
} shell_state54;
static int app_equal70(const char *a, const char *b)
{
    return !strcmp(a, b);
}
#include "amiga_image.inc"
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
    shell_state54 s = {iso};
    ul_platform43 raw = {0, kd, pa, pf, ph, ma, mf};
    assert(ul_shared_init50(&shared, &raw) && ul_process_init(&ps, &shared.backend));
    const char *paths[] = {AMIGA_DIR174 "/AMISHELLEXE", AMIGA_DIR174 "/FORMAT  EXE",
                           AMIGA_DIR174 "/MKDIR   EXE", AMIGA_DIR174 "/DIR     EXE",
                           AMIGA_DIR174 "/MOUNT   EXE", AMIGA_DIR174 "/FILEOP  EXE",
                           AMIGA_DIR174 "/CLOCK   EXE", AMIGA_DIR174 "/CALC    EXE"};
    ul8 *bytes = 0;
    ul32 n = 0;
    for (unsigned j = 0; j < sizeof paths / sizeof paths[0]; j++)
    {
        assert(amiga_image174(&s, paths[j], &shared.backend, &bytes, &n) && n > 1024);
        mf(0, bytes);
        ul_process *p = ul_spawn_source50(&loader, &ps, &shared.platform, &shared, &fs, paths[j], 0,
                                          AMIGA_DIR174, attach231, &loader, amiga_image174, &s);
        assert(p && p->state == UL_READY);
        if (j == 0)
            assert(ul_get_auto50(&loader, "WDM.DLL") == 0x67000000);
        else if (j < 6)
        {
            assert(ul_get_auto50(&loader, "KERNEL32.DLL") == 0x61100000);
            assert(ul_get_auto50(&loader, "ADF.DLL") == 0x67500000);
        }
        assert(ul_user_range(&shared.platform, p->space, p->entry, 1, 0) &&
               !ul_user_range(&shared.platform, p->space, p->entry, 1, 1));
        assert(ul_loader_destroy50(&loader) && ul_process_exit(&ps, p->pid, 0) &&
               ul_process_reap(&ps, p->pid));
        assert(!live);
        for (unsigned i = 1; i < 512; i++)
            assert(!used[i]);
    }
    iso_node55 sys, entry;
    ul32 cursor = 0;
    char name[256];
    int found_clock = 0, found_calc = 0, rc;
    assert(iso_lookup55(&s.iso, "/AMIGA/APPS", &sys) && (sys.flags & 2));
    while ((rc = iso_next55(&s.iso, &sys, &cursor, &entry, name)) > 0)
    {
        if (!strcmp(name, "CLOCK.EXE"))
            found_clock = 1;
        if (!strcmp(name, "CALC.EXE"))
            found_calc = 1;
    }
    assert(!rc && found_clock && found_calc);
    assert(!amiga_image174(&s, "DBASE      /AMISHELLEXE", &shared.backend, &bytes, &n) && !bytes &&
           !n);
    fclose(f);
    f = mount_file(argv[2]);
    s.iso = iso;
    assert(!amiga_image174(&s, paths[3], &shared.backend, &bytes, &n) && !bytes && !n && !live);
    fclose(f);
    puts("Stage 174: Amiga PE32 paths, imports, user pages and tamper rejection OK");
    return 0;
}
