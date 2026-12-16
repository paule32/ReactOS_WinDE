/* Exercise the actual PE32 CMD model with mock filesystem DLL boundaries. */
#include <assert.h>
#include <string.h>
#define APP160_ROLE 7
#include "../userland/win32/apps160.c"
static dos164_wire view;
static unsigned cd_reads, cd_nexts, fat_lists;
uint32_t RedeCdStat(rede_cd56 *r)
{
    if (!strcmp(r->path, "D:/") || !strcmp(r->path, "D:/WIN32") ||
        !strcmp(r->path, "D:/WIN32/FONTS"))
    {
        r->attr = 17;
        return 0;
    }
    if (!strcmp(r->path, "D:/WIN32/HELLO.TXT"))
    {
        r->attr = 1;
        r->size = 15;
        return 0;
    }
    return REDE54_ERR;
}
uint32_t RedeCdNext(rede_cd56 *r)
{
    cd_nexts++;
    if (strcmp(r->path, "D:/WIN32"))
        return REDE54_ERR;
    if (r->offset == 0)
    {
        r->offset = 42;
        r->result = 1;
        r->attr = 17;
        strcpy(r->name, "FONTS");
    }
    else if (r->offset == 42)
    {
        r->offset = 84;
        r->result = 1;
        r->attr = 1;
        r->size = 15;
        strcpy(r->name, "HELLO.TXT");
    }
    else
        r->result = 0;
    return 0;
}
uint32_t RedeCdRead(rede_cd56 *r)
{
    const char text[] = "Hello\r\nWorld\r\n";
    cd_reads++;
    if (strcmp(r->path, "D:/WIN32/HELLO.TXT") || r->offset > sizeof text - 1)
        return REDE54_ERR;
    unsigned n = (unsigned)sizeof text - 1 - r->offset;
    if (n > r->length)
        n = r->length;
    memcpy((void *)(uintptr_t)r->buffer, text + r->offset, n);
    r->result = n;
    return 0;
}
uint32_t RedeFsCall(rede_request54 *r)
{
    if (r->op == R54_LIST)
    {
        fat_lists++;
        if (r->offset)
        {
            r->result = 0;
            return 0;
        }
        rede_dirent54 *e = (void *)(uintptr_t)r->buffer;
        memset(e, 0, 2 * sizeof *e);
        memcpy(e[0].name, "ALPHA   TXT", 11);
        memcpy(e[1].name, "BETA    TXT", 11);
        e[0].size = 10;
        e[1].size = 20;
        r->result = 2;
        return 0;
    }
    return REDE54_ERR;
}
uint32_t RedeReadFile(rede_request54 *r)
{
    (void)r;
    return REDE54_ERR;
}
static unsigned mount_reason197;
u32 shell_mount_error115(void) { return mount_reason197; }
int shell_mount54(fat32 *f, u32 *c)
{
    (void)f;
    *c = 0;
    return mount_reason197 ? -1 : 0;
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
static void req(unsigned op, unsigned a, unsigned b)
{
    panel159_wire *w = &view.panel;
    w->version = PANEL159_ABI;
    w->kind = 7;
    w->op = op;
    w->a = a;
    w->b = b;
    assert(!panel_entry159(w));
}
static void command(const char *s)
{
    while (*s)
        req(3, (unsigned char)*s++, 0);
    req(3, 13, 0);
}
static int contains(const char *s)
{
    for (unsigned i = 0; i < view.rows; i++)
        if (strstr(view.cells[i], s))
            return 1;
    return 0;
}
int main(void)
{
    req(0, 0, 0);
    req(1, 90, 40);
    assert(view.cols == 90 && view.rows == 40);
    command("D:");
    assert(!view.panel.mode && contains("D:\\>"));
    command("CD WIN32");
    assert(contains("D:\\WIN32>"));
    command("DIR");
    assert(view.panel.available && view.caret_row == 0xffffffffu && !cd_nexts);
    req(5, 0, 0);
    assert(cd_nexts == 1 && contains("FONTS") && !contains("HELLO.TXT"));
    req(5, 0, 0);
    assert(cd_nexts == 2 && contains("HELLO.TXT"));
    req(5, 0, 0);
    assert(!view.panel.available && contains("2 entries") && view.caret_row != 0xffffffffu);
    command("CD FONTS");
    assert(contains("D:\\WIN32\\FONTS>"));
    command("CD ..");
    command("TYPE HELLO.TXT");
    req(5, 0, 0);
    assert(cd_reads == 1 && contains("Hello") && !contains("World"));
    req(5, 0, 0);
    assert(contains("World"));
    req(5, 0, 0);
    assert(!view.panel.available);
    command("C:");
    assert(contains("C:\\>"));
    command("DIR");
    assert(view.panel.available && !fat_lists);
    req(5, 0, 0);
    assert(fat_lists == 1 && contains("ALPHA.TXT") && !contains("BETA.TXT"));
    req(5, 0, 0);
    assert(fat_lists == 1 && contains("BETA.TXT"));
    req(5, 0, 0);
    assert(!view.panel.available);
    command("D:");
    assert(contains("D:\\WIN32>"));
    command("DIR");
    req(3, 3, 0);
    assert(!view.panel.available && contains("^C"));
    req(1, 20, 4);
    assert(view.cols == 20 && view.rows == 4);
    req(1, 110, 50);
    assert(view.cols == 110 && view.rows == 50);
    command("dBrUn foo.pro");
    assert(view.panel.mode == 2 && !strcmp(view.panel.status, "DBRUN D:/WIN32/foo.pro"));
    command("DBRUN.EXE \"C:\\BIN\\..\\form1.wfo\"");
    assert(view.panel.mode == 2 && !strcmp(view.panel.status, "DBRUN C:/FORM1.WFO"));
    command("C:");
    command("DBRUN sub\\foo.pro");
    assert(view.panel.mode == 2 && !strcmp(view.panel.status, "DBRUN C:/SUB/FOO.PRO"));
    command("DBRUN");
    assert(!view.panel.mode && contains("Usage: DBRUN"));
    const char *invalid[] = {"*.PRO", "a.pro b.wfo", "foo.prg", "foo.wfm", "C:\\.pro",
                             "\"form.wfo", "foo.pro\"", "e:/foo.pro", "wrong.pro/"};
    for (unsigned i = 0; i < sizeof invalid / sizeof invalid[0]; i++)
    {
        char cmd[64] = "DBRUN ";
        command(strcat(cmd, invalid[i]));
        assert(!view.panel.mode);
    }
    command("EDIT");
    assert(view.panel.mode == 2 && !strcmp(view.panel.status, "EDIT"));
    for (unsigned i = 0; i < 50; i++)
        con_output(&state, "history line");
    req(1, 20, 4);
    assert(view.max_scroll > 0);
    unsigned max = view.max_scroll;
    req(2, 3, max);
    assert(view.scroll == max);
    req(2, 3, max + 100);
    assert(view.scroll == max);
    req(2, 3, 0);
    assert(!view.scroll);
    assert(view.caret_row != 0xffffffffu);
    return 0;
}
