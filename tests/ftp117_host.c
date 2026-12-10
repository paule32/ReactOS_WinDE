#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/userland/netapps/ftpsrv_multi.c"
static int remaining[2], nextsock[2], last421, old_exists = 1, temp_exists, commit, write_count,
                                               rxstep, stat = WS_ESTABLISHED;
static unsigned char filedata[32];
static char temp_name[256];
uint32_t RedeFsCall(rede_request54 *r)
{
    switch (r->op)
    {
    case R54_MOUNT:
        r->writable = 1;
        return 0;
    case R54_DIR:
        return !strcmp(r->path, "SHARE      ") || !strcmp(r->path, "SHARE      /SUB        ")
                   ? 0
                   : REDE54_ERR;
    case R54_OPEN:
        if (old_exists && strstr(r->path, "OLD     TXT"))
        {
            r->size = 3;
            return 0;
        }
        return REDE54_ERR;
    case R54_ATTR:
        r->attr = 0;
        return 0;
    case R54_CREATE:
        assert(!temp_exists);
        strcpy(temp_name, r->path);
        temp_exists = 1;
        return 0;
    case R54_EXTEND:
        assert(temp_exists && old_exists && !commit && !strcmp(r->path, temp_name));
        memcpy(filedata, (void *)(uintptr_t)r->buffer, r->length);
        write_count += r->length;
        r->result = r->length;
        return 0;
    case R54_REPLACE117:
        assert(temp_exists && old_exists && !strcmp(r->path, temp_name));
        assert(!strcmp((char *)(uintptr_t)r->buffer, clients[0].path));
        temp_exists = 0;
        commit++;
        return 0;
    case R54_DELETE:
        assert(!strcmp(r->path, temp_name));
        temp_exists = 0;
        return 0;
    case R54_RENAME117:
        return 0;
    default:
        return REDE54_ERR;
    }
}
uint32_t RedeNetCall(rede_net70 *r)
{
    r->result = 0;
    r->reserved[0] = N92_ACK0;
    r->reserved[1] = N92_ACK1;
    if (r->op == N105_ADAPTERS)
    {
        rede_adapter105 a[2] = {{0}};
        for (unsigned i = 0; i < 2; i++)
        {
            a[i].index = i;
            a[i].status = N92_NIC_READY;
            a[i].state = 3;
            a[i].ip = 0x0a00020f + (i << 8);
        }
        memcpy(r->data, a, sizeof a);
        r->length = sizeof a;
        r->now = 100;
        r->state = 0;
    }
    else if (r->op == N70_TCP_LISTEN)
        r->handle |= 0x101 + (r->port - 2121);
    else
        assert(0);
    return 0;
}
int RedeSocketRelease(int h)
{
    (void)h;
    return 0;
}
int RedeSocketAccept(int h, uint32_t *p, uint16_t *q)
{
    (void)q;
    unsigned a = ((unsigned)h >> 16) - 1;
    assert(a < 2);
    if ((h & 65535) == 0x101 && remaining[a])
    {
        remaining[a]--;
        *p = 0x0a000202 + (a << 8);
        return FTP117_TAG(a) | ++nextsock[a];
    }
    return N70_AGAIN;
}
int RedeSocketSend(int h, const void *p, uint32_t n)
{
    (void)h;
    if (n >= 3 && !memcmp(p, "421", 3))
        last421++;
    return n;
}
int RedeSocketRecv(int h, void *p, uint32_t n)
{
    (void)n;
    if (h == 0x10040)
    {
        if (rxstep++ == 0)
        {
            memcpy(p, "new", 3);
            return 3;
        }
        stat = WS_CLOSE_WAIT;
        return 0;
    }
    return N70_AGAIN;
}
int RedeSocketStatus(int h)
{
    return h == 0x10040 ? stat : WS_ESTABLISHED;
}
int RedeSocketShutdown(int h)
{
    (void)h;
    stat = WS_CLOSED;
    return 0;
}
static void cmd117(ftp117_session *s, const char *c, const char *e)
{
    strcpy(s->line, c);
    command117(s);
    assert(s->queued >= strlen(e) && !memcmp(s->tx, e, strlen(e)));
    s->queued = 0;
}
int main(void)
{
    rede_app70 r = {0};
    r.op = APP70_START;
    strcpy(r.input, "C:\\SHARE 2121 /all /bg");
    app_entry(&r);
    assert(r.status == APP70_SECRET);
    r.op = APP70_INPUT;
    strcpy(r.input, "password1");
    app_entry(&r);
    assert(r.status == APP70_BACKGROUND && listeners[0].handle && listeners[1].handle);
    remaining[0] = remaining[1] = 16;
    for (unsigned i = 0; i < 16; i++)
        server_tick117();
    assert(active117() == 32);
    for (unsigned i = 0; i < 32; i++)
    {
        assert(clients[i].passport == 2122 + i);
        assert(!clients[i].auth);
        cmd117(&clients[i], "USER rede", "331");
        cmd117(&clients[i], "PASS password1", "230");
        cmd117(&clients[i], "EPSV", "229");
        assert(clients[i].passive > 0);
    }
    remaining[0] = 1;
    server_tick117();
    assert(active117() == 32 && last421 == 1);
    puts(
        "32 independent authenticated sessions, two bindings, unique passive ports, 33rd rejected: OK");
    ftp117_session *s = &clients[0];
    cmd117(s, "CWD SUB", "250");
    assert(strcmp(s->cwd, clients[1].cwd));
    cmd117(s, "CWD ../../..", "250");
    assert(!strcmp(s->cwd, root));
    cmd117(s, "RNFR OLD.TXT", "350");
    cmd117(s, "RNTO NEW.TXT", "250");
    cmd117(&clients[1], "RNTO NEW.TXT", "503");
    puts("CWD, parent confinement and per-client rename state: OK");
    cmd117(s, "TYPE I", "200");
    s->data = 0x10040;
    cmd117(s, "STOR OLD.TXT", "150");
    upload117(s);
    assert(old_exists && temp_exists && !commit && write_count == 3);
    cmd117(s, "ABOR", "226");
    assert(old_exists && !temp_exists && !commit);
    rxstep = 0;
    stat = WS_ESTABLISHED;
    cmd117(s, "EPSV", "229");
    s->data = 0x10040;
    cmd117(s, "STOR OLD.TXT", "150");
    upload117(s);
    upload117(s);
    upload117(s);
    assert(commit == 1 && old_exists && !temp_exists && !memcmp(filedata, "new", 3));
    puts("overwrite staged, abort preserves original, commit after EOF: OK");
    r.op = APP70_STATUS;
    app_entry(&r);
    assert(r.status == APP70_BACKGROUND);
    r.op = APP70_STOP;
    app_entry(&r);
    assert(r.status == APP70_DONE && !active117() && !listeners[0].handle && !listeners[1].handle);
    puts("background status and stop cleanup: OK");
    return 0;
}
