/* Native host invocation of the real tool, real supervisor FS service and FAT32.
 * The syscall shim maps a user request/buffer instead of executing int 0x80. */
#include "../kernel/userland/shell_service.h"
#include "../native/textui/format.h"
#include "../userland/amiga/adf.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef SECTORS
#define SECTORS 131072u
#endif
static unsigned char disk[SECTORS][512];
static unsigned writes179, reads179;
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
static int rd(void *c, u32 l, void *b)
{
    (void)c;
    if (l >= SECTORS)
        return -1;
    reads179++;
    memcpy(b, disk[l], 512);
    return 0;
}
static int wr(void *c, u32 l, void *b)
{
    (void)c;
    if (l >= SECTORS)
        return -1;
    writes179++;
    memcpy(disk[l], b, 512);
    return 0;
}
static int probe(void *c, ul32 *n)
{
    (void)c;
    *n = SECTORS;
    return 0;
}
static ul_shell54 service;
static ul_platform43 p = {0, kd, pa, pf, ph, ma, mf};
static ul32 space;
#define REQ 0x63000000u
#define BUF (REQ+4096)
uint32_t RedeFsCall(rede_request54 *r)
{
    rede_request54 q = *r;
    unsigned io = q.op == R54_READ || q.op == R54_WRITE || q.op == R54_EXTEND || q.op == R54_RENAME117 || q.op == R54_REPLACE117;
    /* The production ABI carries a 32-bit pointer. This host test recovers the
  * upper bits of a nearby stack address, then copies into simulated pages. */
    void *host = 0;
    if (io)
    {
        uintptr_t a = (uintptr_t)r, b = (a & ~(uintptr_t)UINT32_MAX) | r->buffer;
        /* Cooperative tools also carry sector buffers in their static PE data.
         * On the host, reconstruct that address from the test image region. */
        if ((a > b ? a-b : b-a) >= 65536)
            b = ((uintptr_t)disk & ~(uintptr_t)UINT32_MAX) | r->buffer;
        host = (void *)b;
        q.buffer = BUF;
        assert(q.length <= 4096);
        if (q.op != R54_READ)
            assert(ul_copy46(&p, space, BUF, host, q.length, 1));
    }
    assert(ul_copy46(&p, space, REQ, &q, sizeof q, 1));
    ul32 rc = ul_shell_service54(&service, &p, space, REDE54_FS, REQ, 0);
    assert(ul_copy46(&p, space, REQ, &q, sizeof q, 0));
    if (io && q.op == R54_READ && !rc)
    {
        assert(q.result <= 4096);
        assert(ul_copy46(&p, space, BUF, host, q.result, 0));
    }
    *r = q;
    return rc;
}
extern int app_entry(rede_app70 *);
static rede_app70 run(const char *name, const char *arg)
{
    rede_app70 q = {0};
    q.version = REDE_APP70_ABI;
    q.op = APP70_START;
    strcpy(q.program, name);
    strcpy(q.input, arg);
    assert(!app_entry(&q));
    for (unsigned i = 0; q.status == APP70_RUNNING; i++)
    {
        assert(i < 1760);
        q.op = APP70_STEP;
        q.length = 0;
        assert(!app_entry(&q));
    }
    assert(q.length < APP70_OUT);
    q.output[q.length] = 0;
    return q;
}
static void expect(const char *n, const char *a, unsigned status, const char *msg)
{
    rede_app70 q = run(n, a);
    if (q.status != status || !strstr((char *)q.output, msg))
    {
        fprintf(stderr, "%s %s: %u [%s]\n", n, a, q.status, q.output);
        abort();
    }
}
static const char name[] = "AMIGA      /ADF        /TEST    ADF";
static int image_read(void *c, unsigned n, unsigned char *b)
{
    fatfile f;
    u32 got;
    return !fat_open(c, name, &f) && !fat_seek(&f, n * 512) && !fat_read(&f, b, 512, &got) &&
           got == 512;
}
static int image_write(void *c, unsigned n, const unsigned char *b)
{
    fatfile f;
    u32 got;
    return !fat_open(c, name, &f) && !fat_seek(&f, n * 512) && !fat_write(&f, b, 512, &got) &&
           got == 512;
}
static void be(unsigned char *b, unsigned i, unsigned v)
{
    b += 4 * i;
    b[0] = v >> 24;
    b[1] = v >> 16;
    b[2] = v >> 8;
    b[3] = v;
}
static unsigned getbe(const unsigned char *b, unsigned i)
{
    b += 4 * i;
    return (unsigned)b[0] << 24 | (unsigned)b[1] << 16 | (unsigned)b[2] << 8 | b[3];
}
static void checksum(unsigned char *b, unsigned i)
{
    unsigned sum = 0;
    be(b, i, 0);
    for (unsigned n = 0; n < 128; n++)
        sum += getbe(b, n);
    be(b, i, 0u - sum);
}
static unsigned count;
static int payload(void *c, const unsigned char *b, unsigned n)
{
    (void)c;
    for (unsigned i = 0; i < n; i++)
        assert(b[i] == (unsigned char)((count + i) % 251));
    count += n;
    return 1;
}
int main(void)
{
    ul_backend backend;
    assert(ul_platform_backend(&p, &backend) && backend.create(backend.ctx, &space));
    assert(backend.map(backend.ctx, space, REQ, 0, 8192, 0xc0000000u));
    assert(!format_volume(0, rd, wr, SECTORS));
    service.probe = probe;
    service.read = rd;
    service.write = wr;
    expect("FORMAT.EXE", "test.adf|", APP70_DONE, "image created");
    expect("FORMAT.EXE", "test.adf|", APP70_FAILED, "already exists");
    expect("DIR.EXE", "test.adf|:MOUNT", APP70_DONE, "mounted");
    expect("MKDIR.EXE", "test.adf|Tools", APP70_DONE, "Directory created");
    expect("MKDIR.EXE", "test.adf|Tools/Graphics", APP70_DONE, "Directory created");
    expect("MKDIR.EXE", "test.adf|TOOLS", APP70_FAILED, "MKDIR failed");
    expect("DIR.EXE", "test.adf|:CD/Tools", APP70_DONE, "");
    expect("DIR.EXE", "test.adf|:CD/Missing", APP70_FAILED, "Directory not found");
    /* Clear service state and mount again: no directory state is in RAM. */
    service.mounted = 0;
    memset(&service.fs, 0, sizeof service.fs);
    expect("DIR.EXE", "test.adf|:MOUNT", APP70_DONE, "mounted");
    expect("DIR.EXE", "test.adf|", APP70_DONE, "Tools <DIR>");
    expect("DIR.EXE", "test.adf|Tools", APP70_DONE, "Graphics <DIR>");
    fatfile f;
    assert(!fat_open(&service.fs, name, &f) && f.size == ADF_BYTES);
    assert(fat_dos_directory(&service.fs, "TOOLS      "));
    adf174 d = {&service.fs, image_read, image_write,0};
    assert(adf_probe(&d));
    unsigned char r[512], h[512] = {0};
    assert(image_read(&service.fs, ADF_ROOT, r));
    /* Independently synthesize a standard two-block OFS file to test data reads. */
    unsigned hash = 4;
    for (const char *s = "FILE"; *s; s++)
        hash = (hash * 13 + (unsigned)*s) & 2047;
    hash %= 72;
    be(h, 0, 2);
    be(h, 1, 100);
    be(h, 4, 101);
    be(h, 81, 600);
    h[432] = 4;
    memcpy(h + 433, "File", 4);
    be(h, 124, getbe(r, 6 + hash));
    be(h, 125, ADF_ROOT);
    be(h, 127, 0xfffffffdu);
    checksum(h, 5);
    assert(image_write(&service.fs, 100, h));
    be(r, 6 + hash, 100);
    checksum(r, 5);
    assert(image_write(&service.fs, ADF_ROOT, r));
    unsigned char map[512];
    assert(image_read(&service.fs, 881, map));
    for (unsigned n = 100; n <= 102; n++)
    {
        unsigned i = 1 + (n - 2) / 32;
        be(map, i, getbe(map, i) & ~(1u << ((n - 2) % 32)));
    }
    checksum(map, 0);
    assert(image_write(&service.fs, 881, map));
    for (unsigned i = 0; i < 2; i++)
    {
        memset(h, 0, sizeof h);
        unsigned bytes = i ? 112 : 488;
        be(h, 0, 8);
        be(h, 1, 100);
        be(h, 2, i + 1);
        be(h, 3, bytes);
        be(h, 4, i ? 0 : 102);
        for (unsigned j = 0; j < bytes; j++)
            h[24 + j] = (unsigned char)((488 * i + j) % 251);
        checksum(h, 5);
        assert(image_write(&service.fs, 101 + i, h));
    }
    assert(adf_read_file(&d, "file", payload, 0) && count == 600);
    h[25] ^= 1;
    assert(image_write(&service.fs, 102, h));
    count = 0;
    assert(!adf_read_file(&d, "File", payload, 0) && count == 488);
    /* Bitmap corruption prevents mount and mutations. */
    assert(image_read(&service.fs, 881, map));
    map[5] ^= 1;
    assert(image_write(&service.fs, 881, map));
    expect("DIR.EXE", "test.adf|:MOUNT", APP70_FAILED, "Invalid or unsupported ADF");
    expect("MKDIR.EXE", "test.adf|Broken", APP70_FAILED, "Invalid or unsupported ADF");
    backend.destroy(backend.ctx, space);
    for (unsigned i = 1; i < 32; i++)
        assert(!used[i]);
    puts(
        "Stage176: actual supervisor FAT32 API, persistent ADF, mount, MKDIR, DIR, OFS payload and corrupt-image rejection OK");
    return 0;
}
