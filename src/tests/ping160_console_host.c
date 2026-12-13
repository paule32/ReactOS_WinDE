/* The actual GUI DOS model, without a disk or a real network. */
#include <assert.h>
#include <string.h>
#define APP160_ROLE 7
#include "../userland/win32/apps160.c"
uint32_t RedeFsCall(rede_request54 *r)
{
    (void)r;
    return REDE54_ERR;
}
u32 shell_mount_error115(void) { return D115_PROBE; }
int shell_mount54(fat32 *f, u32 *c)
{
    (void)f;
    (void)c;
    return -1;
}
int fat_open(fat32 *f, const char *p, fatfile *out)
{
    (void)f;
    (void)p;
    (void)out;
    return -1;
}
int fat_read(fatfile *f, void *b, u32 n, u32 *got)
{
    (void)f;
    (void)b;
    (void)n;
    *got = 0;
    return -1;
}
uint32_t RedeCdStat(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
uint32_t RedeCdNext(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
uint32_t RedeCdRead(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
uint32_t RedeReadFile(rede_request54 *r)
{
    (void)r;
    return REDE54_ERR;
}
static dos164_wire view164;
#define w view164.panel
static void req(unsigned op, unsigned a, unsigned b)
{
    w.version = PANEL159_ABI;
    w.kind = 7;
    w.op = op;
    w.a = a;
    w.b = b;
    assert(!panel_entry159(&w));
}
static void command(const char *s)
{
    while (*s)
        req(3, (unsigned char)*s++, 0);
    req(3, 13, 0);
}
static void output(const char *s, unsigned status)
{
    unsigned n = (unsigned)strlen(s);
    assert(n <= APP70_OUT);
    memcpy(w.lines, s, n);
    req(4, n, status);
}
static int contains(const char *s)
{
    for (unsigned i = 0; i < view164.rows; i++)
        if (strstr(view164.cells[i], s))
            return 1;
    return 0;
}
int main(void)
{
    req(0, 0, 0);
    command("ping -n 2 127.0.0.1");
    assert(w.mode == 3 && !strcmp(w.status, "-n 2 127.0.0.1"));
    output("Reply from 127.0.0.1\n", APP70_RUNNING);
    assert(!w.mode && contains("Reply from 127.0.0.1"));
    assert(strstr(w.status, "PING running"));
    req(3, 3, 0);
    assert(w.mode == 4);
    output("Cancelled\n", APP70_DONE);
    assert(!w.mode && contains("Cancelled"));
    command("D:\\WIN32\\APPS\\NET\\PING.EXE 8.8.8.8");
    assert(w.mode == 3 && !strcmp(w.status, "8.8.8.8"));
    output("First line\r\nSecond line\n", APP70_FAILED);
    assert(!w.mode && contains("First line") && contains("Second line"));
    command("D:\\WIN32\\APPS\\NET\\ROUTE.EXE print");
    assert(w.mode == 3 && w.selected == 12 && !strcmp(w.status, "print"));
    output("Adapter 0\n", APP70_RUNNING);
    output("Adapter 1\n", APP70_DONE);
    assert(contains("Adapter 0") && contains("Adapter 1"));
    command("arp -a");
    assert(w.mode == 3 && w.selected == 13 && !strcmp(w.status, "-a"));
    output("MAC address\n", APP70_DONE);
    command("tracert.exe -d 192.168.10.10");
    assert(w.mode == 3 && w.selected == 14 && !strcmp(w.status, "-d 192.168.10.10"));
    output("trace\n", APP70_DONE);
    command("nslookup /debug test.lan");
    assert(w.mode == 3 && w.selected == 15 && !strcmp(w.status, "/debug test.lan"));
    output("DNS\n", APP70_DONE);
    const char *extra[] = {"NETSTAT","TELNET","FTPSRV","NETDUMP"};
    for (unsigned i = 0; i < 4; i++)
    {
        char path[48] = "D:/WIN32/NET/";
        strcat(path, extra[i]);
        strcat(path, ".EXE");
        command(path);
        assert(w.mode == 3 && w.selected == 16 + i);
        output("ready\n", APP70_DONE);
    }
    assert(!net_command169("D:/AMIGA/NET/TELNET.EXE"));
    assert(!net_command169("D:/DBASE/NET/PING.EXE"));
    command("EDIT");
    assert(w.mode == 2 && !strcmp(w.status, "EDIT"));
    return 0;
}
