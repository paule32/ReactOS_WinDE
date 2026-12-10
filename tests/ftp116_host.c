#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "../src/userland/netapps/ftpsrv_single.c"
static int exists, dir_exists, write_fail, create_count, delete_count, rxstep,
    stat = WS_ESTABLISHED;
static unsigned written;
static unsigned char contents[32];
static int foreign;
uint32_t RedeFsCall(rede_request54 *r)
{
    switch (r->op)
    {
    case R54_OPEN:
        return exists ? 0 : REDE54_ERR;
    case R54_DIR:
        return dir_exists ? 0 : REDE54_ERR;
    case R54_CREATE:
        if (exists || dir_exists)
            return REDE54_ERR;
        exists = 1;
        create_count++;
        written = 0;
        return 0;
    case R54_EXTEND:
        if (write_fail)
            return REDE54_ERR;
        assert(r->offset == written);
        memcpy(contents + written, (void *)(uintptr_t)r->buffer, r->length);
        written += r->length;
        r->result = r->length;
        return 0;
    case R54_DELETE:
        if (!exists)
            return REDE54_ERR;
        exists = 0;
        delete_count++;
        return 0;
    case R54_MKDIR:
        dir_exists = 1;
        return 0;
    case R54_RMDIR:
        dir_exists = 0;
        return 0;
    default:
        return 0;
    }
}
int RedeNetInfo(rede_net70 *r)
{
    memset(r, 0, sizeof *r);
    r->ip = 0x0a00020f;
    r->now = 10;
    return 0;
}
int RedeSocketRelease(int h)
{
    (void)h;
    return 0;
}
int RedeSocketListen(uint16_t p)
{
    (void)p;
    return 257;
}
int RedeSocketAccept(int h, uint32_t *p, uint16_t *q)
{
    (void)h;
    (void)q;
    if (foreign)
    {
        *p = 2;
        foreign = 0;
        return 3;
    }
    return N70_AGAIN;
}
int RedeSocketSend(int h, const void *p, uint32_t n)
{
    (void)h;
    (void)p;
    return n;
}
int RedeSocketRecv(int h, void *p, uint32_t n)
{
    (void)n;
    if (h != 2)
        return N70_AGAIN;
    if (rxstep == 0)
    {
        memcpy(p, "abc", 3);
        rxstep++;
        return 3;
    }
    if (rxstep == 1)
    {
        rxstep++;
        stat = WS_CLOSE_WAIT;
        return 0;
    }
    return N70_AGAIN;
}
int RedeSocketStatus(int h)
{
    (void)h;
    return stat;
}
int RedeSocketShutdown(int h)
{
    (void)h;
    stat = WS_CLOSED;
    return 0;
}
static rede_app70 req;
static void command(const char *s, const char *expected)
{
    strcpy(line, s);
    cmd(&req);
    assert(queued >= strlen(expected) && !memcmp(tx, expected, strlen(expected)));
    queued = 0;
}
static void setup(void)
{
    client_reset();
    phase = 3;
    ctrl = 1;
    data = 2;
    peer = 1;
    deadline = 1000;
    strcpy(root, "SHARE      ");
    exists = dir_exists = write_fail = rxstep = 0;
    stat = WS_ESTABLISHED;
    req.op = APP70_STEP;
}
int main(void)
{
    setup();
    command("STOR A.TXT", "530");
    assert(!create_count);
    auth = 1;
    command("STOR A.TXT", "504");
    command("TYPE I", "200");
    command("STOR ../A.TXT", "550");
    command("STOR C:\\A.TXT", "550");
    exists = 1;
    command("STOR A.TXT", "550");
    exists = 0;
    command("STOR A.TXT", "150");
    app_entry(&req);
    assert(exists && written == 3 && !memcmp(contents, "abc", 3));
    app_entry(&req);
    app_entry(&req);
    assert(exists && !upload_created && queued >= 3 && !memcmp(tx, "226", 3));
    puts("authenticated binary upload, path confinement, no overwrite, successful EOF: OK");
    setup();
    auth = binary_mode = 1;
    write_fail = 1;
    command("STOR B.TXT", "150");
    app_entry(&req);
    assert(!exists && queued >= 3 && !memcmp(tx, "452", 3));
    puts("failed write cleans incomplete upload: OK");
    setup();
    auth = binary_mode = 1;
    command("STOR B.TXT", "150");
    app_entry(&req);
    assert(exists);
    command("ABOR", "226");
    assert(!exists);
    puts("ABOR cleans incomplete upload: OK");
    setup();
    auth = 1;
    command("MKD SUB", "257");
    assert(dir_exists);
    command("RMD SUB", "250");
    assert(!dir_exists);
    exists = 1;
    command("DELE A.TXT", "250");
    assert(!exists);
    puts("authenticated directory and file management: OK");
    setup();
    auth = 1;
    data = 0;
    passive = 257;
    foreign = 1;
    app_entry(&req);
    assert(!data && passive == 257);
    puts("foreign passive peer rejected: OK");
    return 0;
}
