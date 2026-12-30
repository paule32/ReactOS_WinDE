/* Compile non-PIE to exercise the 32-bit FS ABI with the editor's static
 * scratch buffer. Use the actual GSET entry point and production codec. */
#include <assert.h>
#include <string.h>
#define REDE_FTP233 1
#define REDE_REGISTRY214 1
#include "../userland/win32/settings159.c"

#include "../userland/amiga/amiga174.h"
int amiga_entry(amiga174 *);
static char registry[SHARE122_CAP];
static unsigned size, writes, fail_read, readonly;
static panel159_wire panel;
uint32_t RedeNetCall(rede_net70 *q) { (void)q; return 1; }
uint32_t RedeGetDate(void) { return 1; }
uint32_t RedeFsCall(rede_request54 *r)
{
    r->result = 0;
    r->writable = !readonly;
    switch (r->op)
    {
    case R54_MOUNT: case R54_DIR: case R54_LIST: return 0;
    case R54_FTP_GET214:
        if (fail_read) return 1;
        assert(size < r->length);
        memcpy((void *)(uintptr_t)r->buffer, registry, size);
        r->result = size;
        return 0;
    case R54_FTP_SET214:
        assert(!readonly && r->length < sizeof registry);
        memcpy(registry, (void *)(uintptr_t)r->buffer, r->length);
        size = r->result = r->length;
        registry[size] = 0;
        writes++;
        return 0;
    default: assert(0); return 1;
    }
}
static void send233(unsigned op, unsigned a, unsigned b)
{
    panel.kind = 3;
    panel.version = PANEL159_ABI;
    panel.op = op;
    panel.a = a;
    panel.b = b;
    assert(!panel_entry159(&panel));
}
static void type233(const char *s)
{
    while (*s) send233(3, (unsigned char)*s++, 0);
}
static void click233(unsigned x, unsigned y) { send233(2, x, y); }
static void wb_mouse(amiga174 *wb, int x, int y, unsigned buttons, unsigned ticks)
{
    wb->op = A174_MOUSE;
    wb->dx = x - wb->wm.mx;
    wb->dy = y - wb->wm.my;
    wb->flags = buttons;
    wb->scan = ticks;
    assert(!amiga_entry(wb));
}
static void key233(unsigned scan) { send233(3, 0, scan); }
static void start233(void) { click233(12, 0); assert(panel.mode == 3); }
int main(void)
{
    send233(0,0,0);
    fail_read = 1;
    click233(12,0);
    assert(!panel.mode && !writes && strstr(panel.status,"Cannot"));
    fail_read = 0;
    strcpy(registry, "invalid");
    size = 7;
    click233(12,0);
    assert(!panel.mode && !writes);
    size = 0;
    start233();
    assert(!strcmp(panel.lines[0],"2121|"));
    type233("\b5");
    assert(!strcmp(panel.lines[2],"2126 - 2157"));
    type233("\t..\x5c");
    key233(0x3f);
    assert(panel.mode == 3 && !writes && strstr(panel.status,"folder"));
    type233("\b\b\b");
    key233(0x3c);
    type233("\t\b\b\b\b2125");
    click233(250,55);
    assert(!writes && strstr(panel.status,"ports"));
    type233("\b6\t\t\b\b75\t ");
    key233(0x3d);
    click233(180,225);
    type233("tester\tMax\tMuster");
    key233(0x3f);
    assert(!writes && ftp233.row == 3);
    type233("NewPW233");
    assert(!strcmp(panel.lines[3],"********|"));
    key233(0x52);
    type233("TESTER\t\t\tnew");
    key233(0x3f);
    assert(!writes && strstr(panel.status,"unique"));
    click233(250,225);
    assert(ftp233.cfg.count == 2);
    click233(250,225);
    assert(ftp233.cfg.count == 1);
    readonly = 1;
    key233(0x3f);
    assert(!writes && panel.mode == 3 && strstr(panel.status,"failed"));
    readonly = 0;
    key233(0x3f);
    assert(writes == 1 && !panel.mode && !strstr(registry,"NewPW233"));
    assert(strstr(registry,"DataTimeout=75") && strstr(registry,"NATMode=1"));
    start233();
    assert(ftp233.cfg.port == 2125 && ftp233.cfg.count == 1);
    assert(checkpass122(ftp233.cfg.users,"NewPW233"));
    key233(0x3d);
    click233(180,195);
    assert(ftp233.cfg.users[0].blocked);
    type233("\x1b");
    assert(!panel.mode && writes == 1);
    start233();
    assert(!ftp233.cfg.users[0].blocked);
    key233(0x3d);
    type233("\tX");
    key233(0x3f);
    assert(!panel.mode && writes == 2);
    start233();
    assert(checkpass122(ftp233.cfg.users,"NewPW233"));
    assert(!strcmp(ftp233.cfg.users[0].first, "MaxX"));
    /* Simulate a second writer without replacing any unrelated hive state. */
    strstr(registry,"MaxX")[3] = 'Y';
    key233(0x3f);
    assert(writes == 2 && panel.mode == 3 && strstr(panel.status,"changed"));
    type233("\x1b");
    assert(!panel.mode && !ftp233.cfg.count);
    /* Use separate translation units (independent drafts) and the real WDM. */
    static amiga174 wb;
    wb.op = A174_WM_INIT;
    assert(!amiga_entry(&wb));
    for (unsigned i = 0; i < 4; i++)
    {
        wb.op = A174_MOUSE;
        wb.dx = 284 - wb.wm.mx;
        wb.dy = 364 - wb.wm.my;
        wb.flags = !(i & 1);
        wb.scan = 100 + i;
        assert(!amiga_entry(&wb));
    }
    assert(wb.ftp_open233 && !strcmp(wb.ftp_lines233[0], "2125|"));
    int ftp_slot=wb.ftp_slot233;
    assert(ftp_slot>=0 && wb.wm.win[ftp_slot].kind==A233_FTP_WINDOW);
    wb.op=A174_KEY;wb.scan=0x4b;wb.flags=10;
    assert(!amiga_entry(&wb) && wb.ftp_lines233[11][3]>wb.ftp_lines233[11][2]);
    wb.flags=0;wb.scan=0x4f;
    assert(!amiga_entry(&wb) && !strcmp(wb.ftp_lines233[0],"2125|"));
    int field_x = wb.wm.win[ftp_slot].x + 139;
    int field_y = wb.wm.win[ftp_slot].y + 99;
    wb_mouse(&wb, field_x, field_y, 1, 120);
    wb_mouse(&wb, field_x + 35, field_y, 1, 121);
    wb_mouse(&wb, field_x + 35, field_y, 0, 122);
    wb_mouse(&wb, field_x + 14, field_y, 2, 130);
    wb_mouse(&wb, field_x + 14, field_y, 0, 131);
    assert(wb.edit_menu_open && (wb.edit_menu_enabled & 3) == 3);
    int menu_x = wb.edit_menu_x + 6, menu_y = wb.edit_menu_y + 6;
    wb_mouse(&wb, menu_x, menu_y, 1, 132);
    wb_mouse(&wb, menu_x, menu_y, 0, 133);
    assert(!wb.edit_menu_open && !strcmp(wb.ftp_lines233[0], "|"));
    wb.op = A174_KEY; wb.scan = 0x52; wb.flags = 10;
    assert(!amiga_entry(&wb) && !strcmp(wb.ftp_lines233[0], "2125|"));
    /* A click outside the FTP window focuses the other window without closing FTP. */
    wb.op=A174_MOUSE;wb.dx=116-wb.wm.mx;wb.dy=116-wb.wm.my;wb.flags=1;wb.scan=150;
    assert(!amiga_entry(&wb) && wb.ftp_open233 && wb.wm.front!=ftp_slot);
    wb.dx=wb.dy=0;wb.flags=0;
    assert(!amiga_entry(&wb));
    wb.dx=580-wb.wm.mx;wb.dy=240-wb.wm.my;wb.flags=1;
    assert(!amiga_entry(&wb) && wb.ftp_open233 && wb.wm.front==ftp_slot);
    wb.dx=wb.dy=0;wb.flags=0;
    assert(!amiga_entry(&wb));
    wb.op = A174_KEY;
    wb.scan = 0x3d;
    assert(!amiga_entry(&wb));
    assert(!strcmp(wb.ftp_lines233[1], "MaxY"));
    wb.scan = 0;
    wb.ascii = '2';
    assert(!amiga_entry(&wb));
    wb.ascii = 0;
    wb.scan = 0x3f;
    assert(!amiga_entry(&wb));
    assert(!wb.ftp_open233 && writes == 3);
    start233();
    assert(!strcmp(ftp233.cfg.users[0].user, "tester2"));
    assert(checkpass122(ftp233.cfg.users,"NewPW233"));
    type233("\x1b");

    /* GUI close requests must not release an unsaved draft prematurely. */
    start233();
    click233(NET_BUTTON234+3, 0);
    click233(NET_BUTTON234+8, 0);
    type233("second");
    click233(NET_CLOSE234, 0);
    assert(panel.mode == 3 && panel.lines[11][0] == 3 && writes == 3);
    click233(NET_BUTTON234+1, 0);
    assert(panel.mode == 3 && panel.lines[11][0] == 3 && ftp233.row == 3 && writes == 3);
    assert(strstr(panel.status, "password"));
    click233(NET_BUTTON234+3, 0); /* Back to correct validation failure. */
    type233("test234");
    click233(NET_CLOSE234, 0);
    click233(NET_BUTTON234+3, 0);
    assert(panel.mode == 3 && !strcmp(panel.lines[0],"second") && writes == 3);
    click233(NET_CLOSE234, 0);
    readonly = 1;
    type233("\r");
    assert(panel.mode == 3 && panel.lines[11][0] == 3 && strstr(panel.status,"failed") && writes == 3);
    readonly = 0;
    /* Retry directly in the prompt, no second close request needed. */
    click233(NET_BUTTON234+1, 0);
    assert(panel.mode == NET_CLOSED234 && !ftp233.cfg.count && writes == 4 && !closing234);
    click233(NET_BUTTON234+1, 0);
    assert(panel.mode == NET_CLOSED234 && writes == 4);
    send233(0,0,0);
    start233();
    click233(NET_BUTTON234+3, 0);
    assert(ftp233.cfg.count == 2 && !strcmp(panel.lines[0], "second|"));
    assert(checkpass122(&ftp233.cfg.users[1],"test234"));
    click233(NET_BUTTON234+6, 0);
    assert(!strcmp(panel.lines[0], "tester2|"));
    click233(NET_BUTTON234+7, 0);
    click233(NET_BUTTON234+24, 0);
    assert(ftp233.cfg.users[1].blocked);
    click233(NET_CLOSE234, 0);
    type233("\x1b");
    assert(panel.mode == 3 && ftp233.cfg.users[1].blocked);
    click233(NET_CLOSE234, 0);
    click233(NET_BUTTON234+2, 0);
    assert(panel.mode == NET_CLOSED234 && writes == 4);
    send233(0,0,0);
    start233();
    assert(!ftp233.cfg.users[1].blocked);
    click233(NET_CLOSE234, 0);
    assert(panel.mode == NET_CLOSED234 && writes == 4);
    send233(0,0,0);
    click233(NET_CLOSE234, 0);
    assert(panel.mode == NET_CLOSED234 && writes == 4);
    send233(0,0,0);
    start233();
    type233("\b");
    click233(NET_CLOSE234, 0);
    readonly = 1;
    key233(0x3f);
    assert(panel.mode == 3 && panel.lines[11][0] == 3 && writes == 4);
    click233(NET_BUTTON234+2, 0);
    assert(panel.mode == NET_CLOSED234 && writes == 4 && !closing234);
    readonly = 0;
    return 0;
}
