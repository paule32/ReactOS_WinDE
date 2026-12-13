#include "iso9660.h"
#include "pe_loader.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
static ul32 reads, fail_lba = 0xffffffffu;
static int rd(void *c, ul32 l, void *b)
{
    reads++;
    return l == fail_lba || fseek(c, (long)l * ISO_BLOCK, SEEK_SET) ||
           fread(b, 1, ISO_BLOCK, c) != ISO_BLOCK;
}
static iso_fs55 iso;
static ul_shared50 shared;
static ul_processes ps;
static ul_loader50 loader;
static fat32 fs;
int main(int argc, char **argv)
{
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f);
    assert(!fseek(f, 0, SEEK_END));
    long z = ftell(f);
    assert(z > 0 && z % ISO_BLOCK == 0);
    ul32 blocks = (ul32)(z / ISO_BLOCK);
    int mounted = iso_mount_capacity55(&iso, f, rd, blocks);
    if (!strcmp(argv[2], "badmount"))
    {
        assert(!mounted);
        fclose(f);
        return 0;
    }
    assert(mounted && iso.blocks <= blocks);
    iso_node55 node, dir;
    char name[256];
    if (!strcmp(argv[2], "badlookup"))
    {
        assert(!iso_lookup55(&iso, "/DBASE/SHELL32.EXE", &node));
        fclose(f);
        return 0;
    }
    assert(iso_lookup55(&iso, "/", &dir) && (dir.flags & 2));
    assert(iso_lookup55(&iso, "/dbase/", &dir) && (dir.flags & 2));
    ul32 pos = 0, files = 0, old = reads;
    int r;
    while ((r = iso_next55(&iso, &dir, &pos, &node, name)) == 1)
        if (!(node.flags & 2))
            files++;
    assert(!r && files >= 3 && reads - old <= dir.size / ISO_BLOCK + 1);
    assert(!iso_lookup55(&iso, "/DBASE/NOFILE.EXE", &node));
    assert(!iso_lookup55(&iso, "/DBASE/SHELL32.EXE/", &node));
    assert(!iso_lookup55(&iso, "/DBASE/SHELL32.EXE/FOO", &node));
    assert(!iso_lookup55(&iso, "/DBASE//SHELL32.EXE", &node));
    assert(iso_lookup55(&iso, "/readme.txt", &node) && node.size == 4100);
    ul8 text[30];
    assert(iso_read55(&iso, &node, 2040, text, sizeof text));
    for (unsigned i = 0; i < sizeof text; i++)
        assert(text[i] == (ul8)((2040 + i) * 13u + 7u));
    assert(!iso_read55(&iso, &node, 4099, text, 2));
    assert(!iso_read55(&iso, &node, 0xffffffffu, text, 1));
    assert(iso_read55(&iso, &node, node.size, 0, 0));
    assert(!iso_read55(&iso, &dir, 0, text, 1));
    fail_lba = node.lba + 2;
    assert(!iso_read55(&iso, &node, 4096, text, 4));
    fail_lba = 0xffffffffu;
    assert(iso_read55(&iso, &node, 4096, text, 4));
    ul_platform43 raw = {0, kd, pa, pf, ph, ma, mf};
    assert(ul_shared_init50(&shared, &raw) && ul_process_init(&ps, &shared.backend));
    ul8 *image = 0;
    ul32 n = 0;
    assert(iso_image55(&iso, "DBASE      /SHELL32 EXE", &shared.backend, &image, &n));
    ul_pe pe;
    assert(ul_pe_parse(image, n, &pe) && !(pe.flags & UL_DLL));
    mf(0, image);
    assert(!iso_image55(&iso, "DBASE      /MISSING EXE", &shared.backend, &image, &n) && !image &&
           !n);
    assert(!iso_image55(&iso, "DBASE      /X", &shared.backend, &image, &n));
    assert(iso_lookup55(&iso, "/DBASE/SHELL32.EXE", &node));
    fail_lba = node.lba + 1;
    assert(!iso_image55(&iso, "DBASE      /SHELL32 EXE", &shared.backend, &image, &n) && !live);
    fail_lba = 0xffffffffu;
    ul_process *p =
        ul_spawn_source50(&loader, &ps, &shared.platform, &shared, &fs, "DBASE      /SHELL32 EXE",
                          0, "DBASE      ", attach231, &loader, iso_image55, &iso);
    assert(p && p->state == UL_READY);
    assert(ul_get_auto50(&loader, "TVISION.DLL") == 0x61000000 &&
           ul_get_auto50(&loader, "KERNEL32.DLL") == 0x61100000);
    ul32 addr;
    assert(ul_export_auto50(&loader, 0x61100000, "RedeReadFile", 0, &addr));
    assert(ul_export_auto50(&loader, 0x61100000, "RedeCdStat", 0, &addr));
    assert(ul_export_auto50(&loader, 0x61100000, "RedeCdRead", 0, &addr));
    assert(ul_export_auto50(&loader, 0x61100000, "RedeCdNext", 0, &addr));
    assert(ul_export_auto50(&loader, 0x61000000, "TButton", 0, &addr));
    assert(ul_loader_destroy50(&loader) && ul_process_exit(&ps, p->pid, 0) &&
           ul_process_reap(&ps, p->pid));
    assert(!live);
    for (unsigned i = 1; i < 512; i++)
        assert(!used[i]);
    fclose(f);
    puts("ISO lookup/read/cache/bounds and actual PE32 imports OK");
    return 0;
}
