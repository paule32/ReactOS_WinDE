/* Exercise the actual FAT ABI dispatcher and media lifecycle with two
 * separate simulated removable disks, a private user address space, and C:. */
#include "../kernel/userland/shell_service.h"
#include "../drivers/usb/media.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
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
static unsigned char disks[2][4096][512];
static int media = -1, writes[2], starts, stops, synced, stop_ok = 1;
static usb_storage65 dev;
int usb_storage_read65(usb_storage65 *d, uint32_t l, uint32_t n, void *p)
{
    assert(d == &dev && n && n <= 64);
    if (media < 0 || !d->ready)
        return -1;
    for(uint32_t i=0;i<n;i++)if(l+i<4096)memcpy((unsigned char *)p+i*512,disks[media][l+i],512);else memset((unsigned char *)p+i*512,0,512);
    return 0;
}
int usb_storage_write65(usb_storage65 *d, uint32_t l, uint32_t n, const void *p)
{
    assert(d == &dev && n && n <= 64 && l < 4096 && n <= 4096-l);
    if (media < 0 || !d->ready || d->write_protected)
        return -1;
    memcpy(disks[media][l], p, n*512);
    writes[media]++;
    return 0;
}
int usb_storage_sync69(usb_storage65 *d)
{
    assert(d == &dev);
    if (media < 0 || !d->ready)
        return -1;
    synced++;
    return 0;
}
static usb_storage65 *start(void *c)
{
    (void)c;
    if (media < 0)
        return 0;
    starts++;
    dev = (usb_storage65){0};
    dev.ready = 1;
    dev.blocks = 70000;
    dev.block_size = 512;
    dev.write_protected = media == 1;
    return &dev;
}
static int online(void *c)
{
    (void)c;
    return media >= 0 && dev.ready;
}
static int stop(void *c)
{
    (void)c;
    stops++;
    dev.ready = 0;
    return stop_ok;
}
static void put(unsigned char *p, unsigned v)
{
    for (int i = 0; i < 4; i++)
        p[i] = v >> (8 * i);
}
static void setup(int m)
{
    unsigned char *b = disks[m][0];
    b[11] = 0;
    b[12] = 2;
    b[13] = 1;
    b[14] = 32;
    b[16] = 2;
    put(b + 32, 70000);
    put(b + 36, 550);
    put(b + 44, 2);
    b[510] = 85;
    b[511] = 170;
    for (int i = 0; i < 2; i++)
    {
        unsigned char *f = disks[m][32 + 550 * i];
        put(f, 0xffffff8);
        put(f + 4, 0xfffffff);
        put(f + 8, 0xfffffff);
    }
}
static ul_shell54 service;
static ul_platform43 platform = {0, kd, pa, pf, ph, ma, mf};
static ul_backend backend;
static ul32 space;
static const ul32 req = 0x63000000, buf = 0x63001ffe;
static ul32 call(rede_request54 *r)
{
    assert(ul_copy46(&platform, space, req, r, sizeof *r, 1));
    ul32 rc = ul_shell_service54(&service, &platform, space, REDE54_FS, req, 0);
    assert(ul_copy46(&platform, space, req, r, sizeof *r, 0));
    return rc;
}
static void op(rede_request54 *r, unsigned n, const char *p, unsigned generation)
{
    memset(r, 0, sizeof *r);
    r->version = REDE54_ABI;
    r->op = n;
    strcpy(r->path, p);
    r->flags = generation << 16;
}
static int c_probe_calls;
static int read_c(void *c, u32 l, void *p)
{
    (void)c;
    (void)l;
    (void)p;
    return -1;
}
static int probe_c(void *c, ul32 *n)
{
    (void)c;
    (void)n;
    c_probe_calls++;
    return -1;
}
int main(void)
{
    setup(0);
    setup(1);
    usb_media69 manager;
    usb_host69 host = {0, start, online, stop};
    usb_media_init69(&manager, &host);
    service.usb_ctx = &manager;
    service.usb_fs = usb_media_lookup69;
    service.usb_eject = usb_media_eject69;
    service.probe = probe_c;
    service.read = read_c;
    assert(ul_platform_backend(&platform, &backend) && backend.create(backend.ctx, &space));
    static ul8 zero[12288];
    assert(backend.map(backend.ctx, space, req, zero, sizeof zero, 0xc0000000));
    rede_request54 r;
    op(&r, R54_MOUNT, "E:", 0);
    assert(call(&r) == REDE54_ERR && !c_probe_calls);
    media = 0;
    op(&r, R54_MOUNT, "E:", 0);
    assert(!call(&r) && r.flags == 0x10000 && r.writable && r.capacity == 70000 && starts == 1);
    op(&r, R54_MKDIR, "E:DATA       ", 1);
    assert(!call(&r));
    op(&r, R54_CREATE, "E:DATA       /TEST    TXT", 1);
    assert(!call(&r));
    assert(ul_copy46(&platform, space, buf, "ABCDE", 5, 1));
    op(&r, R54_EXTEND, "E:DATA       /TEST    TXT", 1);
    r.buffer = buf;
    r.length = 5;
    assert(!call(&r) && r.size == 5);
    op(&r, R54_READ, "E:DATA       /TEST    TXT", 1);
    r.buffer = buf;
    r.length = 5;
    assert(!call(&r) && r.result == 5);
    char text[5];
    assert(ul_copy46(&platform, space, buf, text, 5, 0) && !memcmp(text, "ABCDE", 5));
    op(&r, R54_DATE193, "E:DATA       /TEST    TXT", 1);
    r.offset = REDE54_METADATA354;
    assert(!call(&r) && r.size == 5 && (r.attr & 0x20));
    op(&r, R54_FORMAT_PREPARE, "E:", 1);
    assert(call(&r) == REDE54_ERR && !c_probe_calls);
    op(&r, R54_FORMAT_PREPARE, "D:", 0);
    assert(call(&r) == REDE54_ERR && !c_probe_calls);
    op(&r, R54_FORMAT_PREPARE, "F:", 1);
    assert(call(&r) == REDE54_ERR && !c_probe_calls);
    int before = writes[0];
    media = -1;
    usb_media_poll69(&manager);
    assert(!manager.device && stops == 1);
    op(&r, R54_WRITE, "E:DATA       /TEST    TXT", 1);
    r.buffer = buf;
    r.length = 5;
    assert(call(&r) == REDE54_ERR && writes[0] == before && !c_probe_calls);
    media = 1;
    op(&r, R54_MOUNT, "E:", 0);
    assert(!call(&r) && r.flags == 0x20000 && !r.writable);
    op(&r, R54_CREATE, "E:TEST    TXT", 1);
    assert(call(&r) == REDE54_ERR && !writes[1]);
    op(&r, R54_CREATE, "E:TEST    TXT", 2);
    assert(call(&r) == REDE54_ERR && !writes[1]);
    op(&r, R54_USB_EJECT69, "E:", 1);
    assert(call(&r) == REDE54_ERR && !synced);
    op(&r, R54_USB_EJECT69, "E:", 2);
    assert(!call(&r) && synced == 1 && !manager.device && stops == 2);
    media = 0;
    op(&r, R54_MOUNT, "E:", 0);
    assert(!call(&r) && r.flags == 0x30000);
    op(&r, R54_OPEN, "E:DATA       /TEST    TXT", 3);
    assert(!call(&r) && r.size == 5);
    op(&r, R54_OPEN, "E:DATA       /TEST    TXT", 1);
    assert(call(&r) == REDE54_ERR);
    stop_ok = 0;
    op(&r, R54_USB_EJECT69, "E:", 3);
    assert(call(&r) == REDE54_ERR && !manager.device);
    op(&r, R54_MOUNT, "", 0);
    assert(call(&r) == REDE54_ERR && c_probe_calls == 1);
    backend.destroy(backend.ctx, space);
    for (unsigned i = 1; i < 32; i++)
        assert(!used[i]);
    puts("USB69 media, generation, write protection, FAT32 ABI and C isolation OK");
    return 0;
}
