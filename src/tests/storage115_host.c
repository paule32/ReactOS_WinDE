/* Exercise the real supervisor file service, with a sparse in-memory disk and
 * actual IPv4 stack in the same process. No privileged I/O, no writes. */
#include "../kernel/userland/shell_service.h"
#include "../kernel/userland/dma.h"
#include "../native/network/net.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define SECTORS 70000u
#define FAT1 32u
#define SPF 550u
#define FAT2 (FAT1+SPF)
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
static ul8 boot[512], fat1[512], fat2[512];
static unsigned writes, probes, reads, probe_fail, read_once, fail_lba = 0xffffffffu;
static ata_diagnostic ata;
static void put32(ul8 *p, ul32 v)
{
    for (unsigned i = 0; i < 4; i++)
        p[i] = (ul8)(v >> (i * 8));
}
static void reset_disk(void)
{
    memset(boot, 0, sizeof boot);
    memset(fat1, 0, sizeof fat1);
    memcpy(boot + 3, "REDE2026", 8);
    boot[12] = 2;
    boot[13] = 1;
    boot[14] = 32;
    boot[16] = 2;
    put32(boot + 32, SECTORS);
    put32(boot + 36, SPF);
    put32(boot + 44, 2);
    put32(boot + 67, 0x52454445);
    boot[510] = 85;
    boot[511] = 170;
    put32(fat1, 0xffffff8);
    put32(fat1 + 4, 0xfffffff);
    put32(fat1 + 8, 0xfffffff);
    memcpy(fat2, fat1, sizeof fat1);
}
static const ata_diagnostic *diagnostic(void)
{
    return &ata;
}
static int probe(void *c, ul32 *n)
{
    (void)c;
    probes++;
    ata = (ata_diagnostic){0, 0xec, 0, 0, 0, 0};
    if (probe_fail)
    {
        ata.reason = 1;
        return -1;
    }
    *n = SECTORS;
    return 0;
}
static int rd(void *c, u32 l, void *b)
{
    (void)c;
    reads++;
    ata = (ata_diagnostic){l, 0x20, 0, 0, 0, 0};
    if (l == fail_lba || read_once)
    {
        if (read_once)
            read_once--;
        ata.status = 0x41;
        ata.error = 4;
        ata.reason = 3;
        ata.phase = 1;
        return -1;
    }
    if (l >= SECTORS)
        return -1;
    memset(b, 0, 512);
    if (!l)
        memcpy(b, boot, 512);
    else if (l == FAT1)
        memcpy(b, fat1, 512);
    else if (l == FAT2)
        memcpy(b, fat2, 512);
    return 0;
}
static int wr(void *c, u32 l, void *b)
{
    (void)c;
    (void)l;
    (void)b;
    writes++;
    return -1;
}
static ul_shell54 service;
static ul_platform43 p = {0, kd, pa, pf, ph, ma, mf};
static ul32 space;
static const ul32 req = 0x63000000;
static void op(rede_request54 *r, unsigned n)
{
    memset(r, 0, sizeof *r);
    r->version = REDE54_ABI;
    r->op = n;
}
static ul32 call(rede_request54 *r)
{
    assert(ul_copy46(&p, space, req, r, sizeof *r, 1));
    ul32 rc = ul_shell_service54(&service, &p, space, REDE54_FS, req, 0);
    assert(ul_copy46(&p, space, req, r, sizeof *r, 0));
    return rc;
}
static void expect(rede_request54 *r, unsigned n, unsigned result)
{
    op(r, n);
    assert(call(r) == (result ? REDE54_ERR : 0));
    assert(r->result == result);
}
static net_state network;
static unsigned net_frames;
static int tx(void *c, const u8 *f, u32 n)
{
    (void)c;
    (void)f;
    assert(n >= 60);
    net_frames++;
    return 0;
}
static int netcall(rede_net70 *r)
{
    return net_request70(&network, r);
}
static void netop(rede_net70 *r, unsigned n)
{
    memset(r, 0, sizeof *r);
    r->version = REDE_NET70_ABI;
    r->op = n;
}
static ul32 netreq(rede_net70 *r)
{
    assert(ul_copy46(&p, space, req, r, sizeof *r, 1));
    ul32 rc = ul_shell_service54(&service, &p, space, REDE_NET70, req, 0);
    assert(ul_copy46(&p, space, req, r, sizeof *r, 0));
    return rc;
}
static unsigned fake_dma(void *c, ul32 *count)
{
    *count = 2;
    return *(unsigned *)c;
}
int main(void)
{
    reset_disk();
    ul_backend backend;
    assert(ul_platform_backend(&p, &backend) && backend.create(backend.ctx, &space));
    assert(backend.map(backend.ctx, space, req, 0, 4096, 0xc0000000u));
    service.probe = probe;
    service.read = rd;
    service.write = wr;
    service.ata_diag115 = diagnostic;
    service.net_call70 = netcall;
    rede_request54 r;
    expect(&r, R54_MOUNT, D115_OK);
    assert(service.mounted && r.writable && r.capacity == SECTORS);
    unsigned initial_reads = reads, initial_probes = probes, initial_epoch = service.dos_epoch288;
    op(&r, R54_MOUNT);
    r.flags = REDE290_MOUNT_REUSE;
    assert(!call(&r) && !r.result && r.writable && reads == initial_reads && probes == initial_probes);
    assert(service.dos_epoch288 == initial_epoch);
    /* Reuse cannot bypass a read-only lock or an outstanding format ticket. */
    service.fs.write = 0;
    service.locked = 1;
    op(&r, R54_MOUNT); r.flags = REDE290_MOUNT_REUSE;
    assert(!call(&r) && !r.writable && reads == initial_reads);
    service.locked = 0; service.fs.write = wr;
    service.format_pending = 1;
    op(&r, R54_MOUNT); r.flags = REDE290_MOUNT_REUSE;
    assert(call(&r) == REDE54_ERR && r.result == D115_PENDING && reads == initial_reads);
    service.format_pending = 0;
    expect(&r, R54_MOUNT, D115_OK);
    assert(reads - initial_reads == 2 + 2 * SPF && probes == initial_probes + 1);
    printf("Project290: cached mount 0 reads; explicit mount %u reads\n", reads-initial_reads);
    expect(&r, R54_DISKINFO115, D115_OK);
    assert(r.offset == SECTORS && r.length == 1 && r.attr == 2 && r.writable && service.mounted);
    expect(&r, R54_CHECK115, D115_OK);
    assert(r.size == SECTORS - FAT2 - SPF - 1 && service.mounted);
    /* The new read-only operations cannot cancel an outstanding format ticket. */
    service.format_pending = 1;
    unsigned old = probes;
    expect(&r, R54_DISKINFO115, D115_PENDING);
    expect(&r, R54_CHECK115, D115_PENDING);
    expect(&r, R54_MOUNT, D115_PENDING);
    assert(service.format_pending && probes == old && service.mounted);
    service.format_pending = 0;
    /* Real in-process IP stack and DNS configuration, interleaved with FAT. */
    const u8 mac[6] = {0x52, 0x54, 0, 0x12, 0x34, 0x56};
    net_init(&network, mac, tx, 0, 0, 100);
    rede_net70 q;
    netop(&q, N105_CONFIG);
    q.handle = 1;
    q.ip = 0x0a00020f;
    q.mask = 0xffffff00;
    q.gateway = 0x0a000202;
    q.dns = 0x0a000203;
    assert(!netreq(&q) && !q.result);
    netop(&q, N113_DNS_CONTROL);
    q.handle = 3;
    q.ip = 0xc0a80a01;
    q.dns = 0x08080808;
    assert(!netreq(&q) && !q.result);
    netop(&q, N70_PING_START);
    q.peer = 0x7f000001;
    assert(!netreq(&q) && !q.result);
    netop(&q, N70_PING_POLL);
    assert(!netreq(&q) && !q.result && (q.state & N92_REPLY));
    netop(&q, N70_RESET);
    assert(!netcall(&q) && !q.result); /* app cleanup */
    expect(&r, R54_MOUNT, D115_OK);
    assert(service.mounted && r.writable);
    netop(&q, N113_DNS_CONTROL);
    assert(!netreq(&q) && !q.result);
    rede_dns113 dns;
    memcpy(&dns, q.data, sizeof dns);
    assert(dns.primary == 0xc0a80a01 && dns.secondary == 0x08080808);
    /* Missing device: no stale writable mount and no useless retry. */
    probe_fail = 1;
    old = probes;
    expect(&r, R54_MOUNT, D115_PROBE);
    assert(!service.mounted && !service.fs.write && !r.capacity && probes == old + 1);
    assert(r.flags == 0x010000ecu);
    probe_fail = 0;
    expect(&r, R54_MOUNT, D115_OK);
    /* A single read error is retried once, then fully revalidated. */
    old = probes;
    read_once = 1;
    expect(&r, R54_MOUNT, D115_OK);
    assert(probes == old + 2 && service.mounted);
    fail_lba = 0;
    expect(&r, R54_DISKINFO115, D115_READ);
    assert(!service.mounted && !service.fs.write && r.flags == 0x03044120u);
    expect(&r, R54_MOUNT, D115_READ);
    fail_lba = 0xffffffffu;
    expect(&r, R54_MOUNT, D115_OK);
    /* Foreign and blank media are not written or automatically reformatted. */
    memset(boot, 0, 512);
    expect(&r, R54_MOUNT, D115_BLANK);
    boot[0] = 1;
    expect(&r, R54_MOUNT, D115_SIGNATURE);
    reset_disk();
    put32(boot + 28, 1);
    expect(&r, R54_MOUNT, D115_OFFSET);
    put32(boot + 28, 0);
    put32(boot + 32, SECTORS - 1);
    expect(&r, R54_MOUNT, D115_CAPACITY);
    reset_disk();
    boot[13] = 3;
    expect(&r, R54_MOUNT, D115_GEOMETRY);
    reset_disk();
    put32(boot + 44, 0);
    expect(&r, R54_MOUNT, D115_ROOT);
    reset_disk();
    put32(fat2 + 8, 3);
    expect(&r, R54_DISKINFO115, D115_MIRROR);
    assert(r.buffer == FAT2);
    expect(&r, R54_MOUNT, D115_MIRROR);
    assert(!service.mounted && !service.fs.write);
    reset_disk();
    fail_lba = FAT2;
    expect(&r, R54_MOUNT, D115_FATIO);
    assert(r.buffer == FAT2 && r.flags == 0x03044120u);
    fail_lba = FAT2 + SPF;
    expect(&r, R54_CHECK115, D115_FATIO);
    assert(r.buffer == FAT2 + SPF);
    fail_lba = 0xffffffffu;
    put32(fat1 + 12, 1);
    put32(fat2 + 12, 1);
    expect(&r, R54_CHECK115, D115_SCAN);
    assert(r.buffer == 3);
    reset_disk();
    put32(fat1 + 8, 2);
    put32(fat2 + 8, 2);
    expect(&r, R54_CHECK115, D115_ROOT_CHAIN);
    assert(r.buffer == 2);
    reset_disk();
    /* A previous uncertain write lock is never cleared by these operations. */
    service.locked = 1;
    expect(&r, R54_MOUNT, D115_OK);
    assert(!r.writable && service.locked);
    expect(&r, R54_CHECK115, D115_OK);
    assert(!r.writable && service.locked);
    unsigned flags = 0;
    service.dma_ctx115 = &flags;
    service.dma_audit115 = fake_dma;
    expect(&r, R54_DMAINFO115, D115_OK);
    assert(r.offset == 2 && !r.flags);
    flags = DMA115_OVERLAP;
    expect(&r, R54_DMAINFO115, D115_DMA);
    assert(r.flags == flags);
    op(&r, R54_CHECK115);
    strcpy(r.path, "E:");
    assert(call(&r) == REDE54_ERR);
    assert(writes == 0);
    backend.destroy(backend.ctx, space);
    for (unsigned i = 1; i < 32; i++)
        assert(!used[i]);
    puts(
        "Stage115: mount diagnostics, read-only FAT check, retry, write lock, network reset and DNS coexistence OK");
    return 0;
}
