#include "shell_service.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static ul32 pages[32][1024], used[32], kd[1024];
static ul32 pa(void *c)
{
    (void)c;
    for (unsigned i = 1; i < 32; i++)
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
    assert(a / 4096 < 32 && used[a / 4096]);
    used[a / 4096] = 0;
}
static void *ph(void *c, ul32 a)
{
    (void)c;
    return a < 32 * 4096 ? pages[a / 4096] : 0;
}
static void *ma(void *c, ul32 n)
{
    (void)c;
    return malloc(n);
}
static void mf(void *c, void *p)
{
    (void)c;
    free(p);
}
static int rd(void *c, ul32 l, void *b)
{
    return fseek(c, (long)l * ISO_BLOCK, SEEK_SET) || fread(b, 1, ISO_BLOCK, c) != ISO_BLOCK;
}
static iso_fs55 iso;
static ul_shell54 service;
static ul_platform43 platform = {0, kd, pa, pf, ph, ma, mf};
static const ul32 req = 0x63000f00, buf = 0x63002ff0;
static ul32 space;
static ul32 call(rede_cd56 *r)
{
    assert(ul_copy46(&platform, space, req, r, sizeof *r, 1));
    ul32 rc = ul_shell_service54(&service, &platform, space, REDE56_CD, req, 0);
    assert(ul_copy46(&platform, space, req, r, sizeof *r, 0));
    return rc;
}
static void op(rede_cd56 *r, unsigned n, const char *p)
{
    memset(r, 0, sizeof *r);
    r->version = REDE54_ABI;
    r->op = n;
    strcpy(r->path, p);
}
int main(int argc, char **argv)
{
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    ul32 size = (ul32)ftell(f);
    assert(iso_mount_capacity55(&iso, f, rd, size / 2048));
    int rock = !strcmp(argv[2], "rock"), bad = !strcmp(argv[2], "badrock"),
        badj = !strcmp(argv[2], "badjoliet");
    assert(iso.rock == (rock || bad));
    assert(iso.joliet == ((rock || bad) ? 0 : 3));
    const char *path = rock || bad ? "D:\\Langer Dateiname \xc3\xa4\xc3\xb6\xc3\xbc.txt"
                                   : "D:\\Donn\xc3\xa9"
                                     "es\\\xe6\x9d\xb1\xe4\xba\xac.txt";
    ul_backend back;
    assert(ul_platform_backend(&platform, &back) && back.create(back.ctx, &space));
    assert(back.map(back.ctx, space, 0x63000000, 0, 4 * 4096, 0xc0000000));
    service.cd = &iso;
    rede_cd56 r;
    op(&r, R56_STAT, path);
    if (bad || badj)
    {
        assert(call(&r) == REDE54_ERR);
        goto done;
    }
    ul32 recorded = ((2026u - 1980u) << 25) | (12u << 21) | (1u << 16);
    ul32 modified = ((2027u - 1980u) << 25) | (12u << 21) | (29u << 16) |
                    (14u << 11) | (37u << 5) | (28u / 2);
    assert(!call(&r) && r.size == 4100 && r.attr == (rock ? 3u : 1u));
    assert(r.result == (rock ? modified : recorded));
    op(&r, R56_READ, path);
    r.offset = 2040;
    r.length = 40;
    r.buffer = buf;
    assert(!call(&r) && r.result == 40 && r.size == 4100);
    ul8 b[40];
    assert(ul_copy46(&platform, space, buf, b, 40, 0));
    for (unsigned i = 0; i < 40; i++)
        assert(b[i] == (ul8)((2040 + i) * 13u + 7u));
    r.offset = 4098;
    assert(!call(&r) && r.result == 2);
    r.offset = 4100;
    assert(!call(&r) && !r.result);
    r.offset = 4101;
    assert(call(&r) == REDE54_ERR);
    r.offset = 0;
    r.buffer = 0x100000;
    assert(call(&r) == REDE54_ERR);
    r.buffer = buf;
    r.length = REDE298_IO + 1;
    assert(call(&r) == REDE54_ERR);
    op(&r, R56_STAT, "C:\\DATA");
    assert(call(&r) == REDE54_ERR);
    op(&r, R56_STAT, "D:relative");
    assert(call(&r) == REDE54_ERR);
    op(&r, R56_STAT, "D:/");
    assert(!call(&r) && r.attr == 17);
    op(&r, R56_STAT, "D:/");
    memset(r.path + 3, 'X', sizeof r.path - 3);
    assert(call(&r) == REDE54_ERR);
    op(&r, R56_NEXT,
       rock ? "D:/"
            : "D:/Donn\xc3\xa9"
              "es");
    unsigned seen = 0;
    for (;;)
    {
        assert(!call(&r));
        if (!r.result)
            break;
        if (!strcmp(r.name, rock ? "Langer Dateiname \xc3\xa4\xc3\xb6\xc3\xbc.txt"
                                 : "\xe6\x9d\xb1\xe4\xba\xac.txt"))
            seen++;
        assert(strcmp(r.name, "link") && strcmp(r.name, "RR_MOVED"));
    }
    assert(seen == 1);
    if (rock)
    {
        iso_node55 n;
        assert(iso_lookup55(&iso, "/Tief/FILE.TXT", &n) && n.size == 4100);
        assert(iso_lookup55(&iso, "/Case.TXT", &n) && n.size == 4100);
        assert(iso_lookup55(&iso, "/case.TXT", &n) && n.size == 2);
        assert(!iso_lookup55(&iso, "/CASE.TXT", &n));
        assert(!iso_lookup55(&iso, "/link", &n));
    }
    assert(ul_shell_service54(&service, &platform, space, REDE56_CD, 0x100000, 0) == REDE54_ERR);
done:
    back.destroy(back.ctx, space);
    for (unsigned i = 1; i < 32; i++)
        assert(!used[i]);
    fclose(f);
    puts("ISO56 namespace and checked D: ABI OK");
    return 0;
}
