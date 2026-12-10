/* Exercise the actual shell renderer/event dispatcher and FAT32 service. */
#define REDE_SHELL54 1
#define REDE_TEXTUI_MODULE 1
#define REDE_NETWORK70 1
#define REDE_EMBEDDED_HELP 1
#include "../native/textui/textui.c"
#include "../../tests/share122_fatmock.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int running, stop_fail, start_fail, status_fail, stops, starts, beeps;
static unsigned expected_port;
static share122_config checkcfg;
static char checkbuf[SHARE122_CAP];
u32 RedePresent(const uint16_t *p, int c)
{
    (void)p;
    (void)c;
    return 0;
}
u32 RedeGetDate(void)
{
    return 0x5d83;
}
u32 RedeBeep(void)
{
    beeps++;
    return 0;
}
u32 RedeCdStat(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
u32 RedeCdNext(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
u32 RedeCdRead(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
u32 RedeNetCall(rede_net70 *r)
{
    (void)r;
    return 1;
}
static void reply(rede_app70 *r, int status, const char *msg)
{
    r->status = status;
    r->length = (u32)strlen(msg);
    memcpy(r->output, msg, r->length);
}
u32 RedeAppCall(rede_app70 *r)
{
    assert(!strcmp(r->program, "FTPSRV.EXE"));
    if (!strcmp(r->input, "STATUS"))
    {
        if (status_fail)
            return 1;
        reply(r, running ? APP70_BACKGROUND : APP70_FAILED,
              running ? "FTP server running.\n" : "FTP server not running.\n");
        return 0;
    }
    if (!strcmp(r->input, "STOP"))
    {
        stops++;
        if (stop_fail)
        {
            reply(r, APP70_FAILED, "Stop failed.\n");
            return 0;
        }
        assert(running);
        running = 0;
        reply(r, APP70_DONE, "FTP server stopped.\n");
        return 0;
    }
    assert(!strcmp(r->input, "/config") && !running);
    starts++;
    assert(load122(&checkcfg, checkbuf) == 1 && checkcfg.port == expected_port);
    assert(mock_attr122(SHARE122_INI) & 2);
    if (start_fail)
    {
        reply(r, APP70_FAILED, "Listen failed.\n");
        return 0;
    }
    running = 1;
    reply(r, APP70_BACKGROUND, "FTP listening.\n");
    return 0;
}
static int gx(int x)
{
    return ftpui122.x + x - 1;
}
static int gy(int y)
{
    return ftpui122.y + y - 1;
}
static void move(int x, int y, int held, int wheel)
{
    mouse(x * 8 - s.mx, y * 16 - s.my, held, wheel);
}
static void click(int x, int y)
{
    move(x, y, 0, 0);
    mouse(0, 0, 1, 0);
    mouse(0, 0, 0, 0);
}
static void lc(int x, int y)
{
    click(gx(x), gy(y));
}
static void wheel(int x, int y, int d)
{
    move(gx(x), gy(y), 0, d);
}
static void field(int i, const char *p)
{
    ftp_focus122(i);
    ftp_key122(0x53, 0);
    while (*p)
        ftp_key122(0, (u8)*p++);
}
static void row(int x, int y, const char *p)
{
    while (*p)
    {
        if ((s.frame[y * W + x] & 255) != (u8)*p)
            fprintf(stderr, "row mismatch x=%d y=%d view=%d got=%02x expected=%s\n", x, y,
                    ftpui122.view, s.frame[y * W + x] & 255, p);
        assert((s.frame[y * W + x++] & 255) == (u8)*p++);
    }
}
static void lrow(int x, int y, const char *p)
{
    row(gx(x), gy(y), p);
}
static void footer(void)
{
    for (int i = 2; i < 8; i++)
        lrow(fbx122[i], FTP123_FOOT, ftpbuttons122[i]);
}
static void show(void)
{
    ftp_show122();
    assert(ftpui122.ready && ftpui122.open && s.float_focus123 == 1);
}
static void geometry_test(void)
{
    show();
    render();
    lrow(3, 2, "Server: stopped");
    lrow(3, 4, "Listen port:");
    lrow(18, 4, "2121");
    lrow(3, 7, "Share folder:");
    lrow(18, 7, "C:\\SHARE\\");
    footer();
    assert((s.frame[gy(FTP123_FIRST) * W + gx(FTP123_W - 1)] & 255) == 30);
    assert((s.frame[gy(FTP123_LAST) * W + gx(FTP123_W - 1)] & 255) == 31);
    wheel(60, 8, -1);
    assert(ftpui122.view == 3);
    wheel(60, 8, -127);
    assert(ftpui122.view == FTP123_MAX);
    render();
    lrow(3, FTP129_NAT - FTP123_MAX, "[ ] NAT Mode");
    footer();
    /* Add/Del still work mid-form rather than at the new scroll end. */
    ftp_view123(10);
    render();
    lrow(3, 20 - 10, "Username:");
    lrow(3, 23 - 10, "[ Add User ]");
    lrow(18, 23 - 10, "[ Del User ]");
    footer();
    lc(5, 21 - 10);
    assert(ftpui122.focus == 3);
    key(0, 'A', 0);
    key(0, 'l', 0);
    key(0, 'i', 0);
    key(0, 'c', 0);
    key(0, 'e', 0);
    lc(4, 23 - 10);
    assert(ftpui122.cfg.count == 1 && ftpui122.sel == 0 && ftpui122.focus == 6);
    field(6, "password");
    ftp_view123(0);
    ftp_focus122(0);
    render();
    footer();
    assert((s.frame[gy(FTP123_LIST) * W + gx(3)] >> 8) == 0x2f);
    /* Mouse list wheel scrolls independently; outer wheel works at list boundary. */
    for (unsigned i = 1; i < 12; i++)
    {
        share122_user *u = &ftpui122.cfg.users[i];
        u->id = i + 2;
        strcpy(u->user, "LongUsername01234567890123456789");
    }
    ftpui122.cfg.count = 12;
    wheel(5, 10, -1);
    assert(ftpui122.top == 3 && ftpui122.view == 0);
    wheel(5, 10, -1);
    assert(ftpui122.top == 4);
    wheel(5, 10, -1);
    assert(ftpui122.view == 3);
    ftpui122.cfg.count = 1;
    ftpui122.top = 0;
    /* Drag the outer scrollbar thumb, not the inner list. */
    ftp_view123(0);
    move(gx(FTP123_W - 1), gy(FTP123_FIRST + 1), 0, 0);
    mouse(0, 0, 1, 0);
    assert(ftpui122.scroll == 3);
    move(gx(FTP123_W - 1), gy(FTP123_LAST - 1), 1, 0);
    mouse(0, 0, 0, 0);
    assert(ftpui122.view == FTP123_MAX);
    /* A keyboard focus change automatically reveals an off-screen field. */
    ftp_focus122(0);
    assert(ftpui122.view <= 1);
    ftp_focus122(3);
    assert(ftpui122.view >= 7);
    render();
    footer();
    /* Drag title to a new valid location and test translated hit targets. */
    int x = ftpui122.x, y = ftpui122.y;
    move(gx(35), gy(1), 0, 0);
    mouse(0, 0, 1, 0);
    move(gx(35) + 5, gy(1) + 3, 1, 0);
    mouse(0, 0, 0, 0);
    assert(ftpui122.x == x + 5 && ftpui122.y == y + 3);
    render();
    footer();
    lc(4, FTP123_FIRST); /* not a fixed footer */
    /* Beyond either horizontal edge: keep two columns; bottom: one row. */
    ftpui122.drag = 1;
    ftpui122.grabx = 70;
    ftpui122.graby = 0;
    ftp_mouse122(0, 23, 0, 1, 0);
    assert(ftpui122.x == 2 - FTP123_W && ftpui122.y == H - 2);
    render();
    assert(s.caret == NONE || (s.caret >= 0 && s.caret < W * H));
    ftpui122.grabx = 0;
    ftp_mouse122(W - 1, 23, 0, 1, 0);
    assert(ftpui122.x == W - 2 && ftpui122.y == H - 2);
    assert(ftp_inside123(W - 1, H - 2) && !ftp_inside123(W - 1, H - 1));
    render();
    assert(s.caret == NONE || (s.caret >= 0 && s.caret < W * H));
    ftp_mouse122(W - 1, 23, 0, 0, 0);
    ftp_action122(5);
    assert(!ftpui122.open);
    puts(
        "Stage123 geometry: both scrollbars, field clipping, fixed footer, keyboard, title drag OK");
}
static void restart_test(void)
{
    show();
    field(0, "2125");
    expected_port = 2125;
    lc(fbx122[4], FTP123_FOOT);
    assert(running && starts == 1 && !stops && !ftpui122.dirty && ftpui122.running == 1);
    render();
    lrow(3, 2, "Server: running");
    assert(strstr(ftpui122.msg, "running"));
    field(0, "2126");
    expected_port = 2126;
    lc(fbx122[4], FTP123_FOOT);
    assert(stops == 1 && starts == 2 && running);
    assert(load122(&checkcfg, checkbuf) == 1 && checkcfg.port == 2126);
    field(0, "0");
    lc(fbx122[4], FTP123_FOOT);
    assert(stops == 1 && starts == 2 && running && strstr(ftpui122.msg, "Invalid"));
    field(0, "2127");
    stop_fail = 1;
    lc(fbx122[4], FTP123_FOOT);
    assert(stops == 2 && starts == 2 && running && strstr(ftpui122.msg, "Cannot stop"));
    assert(load122(&checkcfg, checkbuf) == 1 && checkcfg.port == 2126);
    stop_fail = 0;
    status_fail = 1;
    lc(fbx122[4], FTP123_FOOT);
    assert(stops == 2 && starts == 2 && strstr(ftpui122.msg, "status"));
    status_fail = 0;
    expected_port = 2127;
    start_fail = 1;
    lc(fbx122[4], FTP123_FOOT);
    assert(!running && stops == 3 && starts == 3 && ftpui122.running == 0 && !ftpui122.dirty &&
           beeps);
    assert(strstr(ftpui122.msg, "FTP start failed") && strstr(ftpui122.msg, "Listen failed"));
    assert(load122(&checkcfg, checkbuf) == 1 && checkcfg.port == 2127);
    render();
    lrow(3, 2, "Server: stopped");
    start_fail = 0;
    lc(fbx122[3], FTP123_FOOT);
    assert(running && starts == 4);
    field(0, "2128");
    mock_fail_next122(R54_EXTEND);
    lc(fbx122[4], FTP123_FOOT);
    assert(!running && stops == 4 && starts == 4 && ftpui122.dirty &&
           strstr(ftpui122.msg, "Save failed"));
    assert(load122(&checkcfg, checkbuf) == 1 && checkcfg.port == 2127);
    field(0, "2129");
    lc(fbx122[5], FTP123_FOOT);
    assert(!ftpui122.open);
    assert(load122(&checkcfg, checkbuf) == 1 && checkcfg.port == 2127);
    puts(
        "Stage123 restart: start, stop/save/start, validation, stop/status/save/start failures and Cancel OK");
}
static void modeless_test(void)
{
    show();
    field(0, "2130");
    lc(fbx122[6], FTP123_FOOT);
    assert(s.help_open && s.help_modeless123 && s.float_focus123 == 2 && ftpui122.open);
    assert(mo_equal(s.help_topic, literal("ftp")));
    click(gx(3), gy(4));
    assert(s.help_open && s.float_focus123 == 1);
    field(0, "2131");
    click(s.help_view.x + 8, s.help_view.y + s.help_view.h - 1);
    assert(s.help_open && s.float_focus123 == 2); /* click visible menu while help remains open */
    click(4, 0);
    assert(s.menu >= 0 && s.float_focus123 == 0 && s.help_open && ftpui122.open);
    key(0, 27, 0);
    assert(s.help_open && ftpui122.open); /* create an editor with nonmodal windows still present */
    action(A_NEW);
    assert(s.count == 1 && ftpui122.open && s.help_open);
    key(0, 'Q', 0);
    assert(ed->len == 1 && ed->doc[0] == 'Q');
    action(A_FTP122);
    assert(s.float_focus123 == 1 && !strcmp(ftpui122.port, "2131"));
    lc(fbx122[7], FTP123_FOOT);
    assert(!ftpui122.open && s.help_open && s.help_modeless123);
    key(0, 27, 0);
    assert(!s.help_open);
    assert(load122(&checkcfg, checkbuf) == 1 && checkcfg.port == 2127);
    puts(
        "Stage123 modeless: focus changes, independent Help, editor interaction, unsaved draft preserved OK");
}
static void help_fallback124(void)
{
    show();
    struct mo_catalog old = s.catalog;
    s.catalog = (struct mo_catalog){0};
    ftp_help122();
    assert(s.help_open && s.help_modeless123 && s.float_focus123 == 2 && !s.help_error);
    assert(mo_equal(s.help_topic, literal("ftp")));
    render();
    assert((s.frame[(s.help_view.y + 1) * W + s.help_view.x + 1] >> 8) == HELP_BOLD);
    help_close();
    s.catalog = old;
    ftp_action122(5);
    puts("Stage124 FTP help without MO catalog: cyan modeless help OK");
}
static void nat_ui129(void)
{
    show();
    assert(!ftpui122.cfg.nat_mode && !strcmp(ftpui122.pasv, "127.0.0.1"));
    assert(!strcmp(ftpui122.pstart, "2128") && !strcmp(ftpui122.pend, "2159") &&
           !strcmp(ftpui122.timeout, "60"));
    move(0, 0, 0, 0);
    ftp_view123(12);
    render();
    lrow(3, 23 - 12, "[ Add User ]");
    lrow(18, 23 - 12, "[ Del User ]");
    int y = gy(FTP129_SEP - 12);
    for (int x = 3; x <= FTP123_W - 2; x++)
        assert((s.frame[y * W + gx(x)] & 255) == 196);
    assert((s.frame[y * W + gx(2)] & 255) != 196 &&
           (s.frame[y * W + gx(FTP123_W - 1)] & 255) != 196);
    footer();
    ftp_view123(24);
    render();
    lrow(3, FTP129_PASV - 24, "PASV Address:");
    lrow(FTP129_FIELD_X, FTP129_PASV - 24, "127.0.0.1");
    lrow(3, FTP129_START - 24, "Passive Port Start:");
    lrow(3, FTP129_END - 24, "Passive Port End:");
    lrow(3, FTP129_TIMEOUT - 24, "Data Timeout (seconds):");
    footer();
    lc(FTP129_FIELD_X, FTP129_PASV - 24);
    assert(ftpui122.focus == 16);
    field(16, "127.0.0.1");
    key(0, 9, 0);
    assert(ftpui122.focus == 17);
    field(17, "30000");
    key(0, 9, 0);
    assert(ftpui122.focus == 18);
    field(18, "30063");
    key(0, 9, 0);
    assert(ftpui122.focus == 19);
    field(19, "25");
    key(0, 9, 0);
    assert(ftpui122.focus == 20 && ftpui122.view == FTP123_MAX);
    render();
    footer();
    lc(3, FTP129_NAT - FTP123_MAX);
    assert(ftpui122.cfg.nat_mode && ftpui122.dirty);
    move(0, 0, 0, 0);
    render();
    lrow(3, FTP129_NAT - FTP123_MAX, "[x] NAT Mode");
    key(0, 9, 0);
    assert(ftpui122.focus == 10);
    int before_starts = starts, before_stops = stops;
    field(16, "300.0.0.1");
    lc(fbx122[4], FTP123_FOOT);
    assert(starts == before_starts && stops == before_stops && strstr(ftpui122.msg, "PASV"));
    field(16, "127.0.0.1");
    field(18, "30005");
    lc(fbx122[4], FTP123_FOOT);
    assert(starts == before_starts && strstr(ftpui122.msg, "range"));
    field(18, "30063");
    field(19, "0");
    lc(fbx122[4], FTP123_FOOT);
    assert(starts == before_starts && strstr(ftpui122.msg, "timeout"));
    field(19, "25");
    expected_port = 2127;
    lc(fbx122[4], FTP123_FOOT);
    assert(running && starts == before_starts + 1 && !ftpui122.dirty);
    assert(load122(&checkcfg, checkbuf) == 1 && checkcfg.nat_mode &&
           checkcfg.pasv_ip == 0x7f000001u && checkcfg.passive_start == 30000 &&
           checkcfg.passive_end == 30063 && checkcfg.data_timeout == 25);
    lc(fbx122[7], FTP123_FOOT);
    show();
    assert(ftpui122.cfg.nat_mode && !strcmp(ftpui122.pstart, "30000") &&
           !strcmp(ftpui122.pend, "30063") && !strcmp(ftpui122.timeout, "25"));
    field(19, "999");
    lc(fbx122[5], FTP123_FOOT);
    assert(!ftpui122.open && running);
    assert(load122(&checkcfg, checkbuf) == 1 && checkcfg.data_timeout == 25);
    puts(
        "Stage129: separator, fixed footer, scroll, mouse, Tab, validation, INI save/restart, reopen and Cancel OK");
}
int main(void)
{
    mock_init122();
    textui_init();
    geometry_test();
    restart_test();
    modeless_test();
    help_fallback124();
    nat_ui129();
    return 0;
}
