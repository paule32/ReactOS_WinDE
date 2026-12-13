/* Stage 122 FTP settings: edits are private until Apply. The server reads
 * only the saved configuration, so Cancel never changes authentication. */
#include "../../userland/netapps/share.h"
#define FTP122_ROWS 8
#define FTP122_COLS 24
#define FTP123_W 72
#define FTP123_H 19
#define FTP123_FIRST 3
#define FTP123_LAST 14
#define FTP129_SEP 26
#define FTP129_PASV 28
#define FTP129_START 31
#define FTP129_END 34
#define FTP129_TIMEOUT 37
#define FTP129_NAT 40
#define FTP123_END FTP129_NAT
#define FTP129_FIELD_X 31
#define FTP123_MAX (FTP123_END-FTP123_LAST)
#define FTP123_LIST 10
#define FTP123_FOOT 17
static struct
{
    int open, ready, sel, top, left, focus, cursor, capture, scroll, dirty, running;
    int x, y, view, drag, grabx, graby, range_edited;
    char port[6], name[33], report[74], pasv[16], pstart[6], pend[6], timeout[6];
    share122_config cfg;
    const char *msg;
} ftpui122;
static char ftpbuf122[SHARE122_CAP];
static const char *const ftpbuttons122[] = {"[ Add User ]", "[ Del User ]", "[ Stop ]",
                                            "[ Start ]",    "[ Apply ]",    "[ Cancel ]",
                                            "[ Help ]",     "[ Close ]"};
static const int fbx122[] = {3, 18, 3, 14, 25, 37, 49, 59},
                 fby122[] = {23,          23,          FTP123_FOOT, FTP123_FOOT,
                             FTP123_FOOT, FTP123_FOOT, FTP123_FOOT, FTP123_FOOT};
static void ftp_help122(void);
/* All process lifecycle requests use the same Supervisor ABI as the DOS console. */
static int ftp_request122(const char *arg, rede_app70 *r)
{
    *r = (rede_app70){0};
    r->version = REDE_APP70_ABI;
    r->op = APP70_START;
    shcopy122(r->program, "FTPSRV.EXE");
    shcopy122(r->input, arg);
    return RedeAppCall(r) || r->length > sizeof r->output;
}
static int ftp_status122(void)
{
    rede_app70 r;
    ftpui122.running = -1;
    if (ftp_request122("STATUS", &r))
        return -1;
    if (r.status == APP70_BACKGROUND || r.status == APP70_RUNNING)
    {
        ftpui122.running = 1;
        return 1;
    }
    const char *absent = "FTP server not running.\n";
    if (r.status != APP70_FAILED || r.length != len70(absent))
        return -1;
    for (unsigned i = 0; i < r.length; i++)
        if (r.output[i] != (u8)absent[i])
            return -1;
    ftpui122.running = 0;
    return 0;
}
static void ftp_report122(const rede_app70 *r)
{
    unsigned n = 0;
    while (n < r->length && n < sizeof ftpui122.report - 1 && r->output[n] != '\n' &&
           r->output[n] != '\r')
    {
        ftpui122.report[n] = (char)r->output[n];
        n++;
    }
    ftpui122.report[n] = 0;
    ftpui122.msg = n ? ftpui122.report : "FTP operation failed.";
}
static void ftp_nat_fields129(void)
{
    share122_config *c = &ftpui122.cfg;
    ip_text129(ftpui122.pasv, c->pasv_ip);
    *dec122(ftpui122.pstart, passive_start129(c)) = 0;
    *dec122(ftpui122.pend, passive_end129(c)) = 0;
    *dec122(ftpui122.timeout, c->data_timeout) = 0;
}
static void ftp_show122(void)
{
    if (ftpui122.open)
    {
        s.float_focus123 = 1;
        (void)ftp_status122();
        return;
    }
    wipe70(&ftpui122, sizeof ftpui122);
    ftpui122.open = 1;
    s.float_focus123 = 1;
    ftpui122.x = 1;
    ftpui122.y = 1;
    ftpui122.capture = ftpui122.sel = NONE;
    rede_request54 r;
    int rc = -1;
    defaults122(&ftpui122.cfg);
    if (!fs72(R54_MOUNT, "", 0, 0, 0, &r))
        rc = load122(&ftpui122.cfg, ftpbuf122);
    wipe70(ftpbuf122, sizeof ftpbuf122);
    (void)ftp_status122();
    if (rc < 0)
    {
        defaults122(&ftpui122.cfg);
        ftpui122.msg = "C: unavailable or invalid FTP Registry. Cancel to leave unchanged.";
        return;
    }
    ftpui122.ready = 1;
    ftp_nat_fields129();
    *dec122(ftpui122.port, ftpui122.cfg.port) = 0;
    ftpui122.cursor = length(ftpui122.port);
    ftpui122.sel = ftpui122.cfg.count ? 0 : NONE;
    ftpui122.msg = "Apply saves and restarts FTP. Passwords travel unencrypted.";
}
static int ftp_limit122(int v)
{
    if (v)
        return max(0, (int)ftpui122.cfg.count - FTP122_ROWS);
    int n = 0;
    for (unsigned i = 0; i < ftpui122.cfg.count; i++)
        n = max(n, length(ftpui122.cfg.users[i].user));
    return max(0, n - FTP122_COLS);
}
static void ftp_scroll122(int v, int n)
{
    int *p = v ? &ftpui122.top : &ftpui122.left;
    *p = clamp(n, 0, ftp_limit122(v));
}
static void ftp_select122(int i)
{
    if (!ftpui122.cfg.count)
    {
        ftpui122.sel = NONE;
        return;
    }
    ftpui122.sel = clamp(i, 0, (int)ftpui122.cfg.count - 1);
    if (ftpui122.sel < ftpui122.top)
        ftpui122.top = ftpui122.sel;
    if (ftpui122.sel >= ftpui122.top + FTP122_ROWS)
        ftpui122.top = ftpui122.sel - FTP122_ROWS + 1;
}
static char *ftp_field122(int *cap)
{
    share122_user *u = ftpui122.sel < 0 ? 0 : &ftpui122.cfg.users[ftpui122.sel];
    switch (ftpui122.focus)
    {
    case 0:
        *cap = 5;
        return ftpui122.port;
    case 1:
        *cap = 120;
        return ftpui122.cfg.root;
    case 3:
        *cap = 32;
        return ftpui122.name;
    case 4:
        if (u)
        {
            *cap = 32;
            return u->first;
        }
        break;
    case 5:
        if (u)
        {
            *cap = 32;
            return u->last;
        }
        break;
    case 6:
        if (u)
        {
            *cap = 24;
            return u->pass;
        }
        break;
    case 16:
        *cap = 15;
        return ftpui122.pasv;
    case 17:
        *cap = 5;
        return ftpui122.pstart;
    case 18:
        *cap = 5;
        return ftpui122.pend;
    case 19:
        *cap = 5;
        return ftpui122.timeout;
    }
    return 0;
}
static void ftp_view123(int n)
{
    ftpui122.view = clamp(n, 0, FTP123_MAX);
}
static void ftp_reveal123(int f)
{
    static const int rows[] = {
        4,         7, 10, 21, 11, 14, 17,          19,           23,         23,
        0,         0, 0,  0,  0,  0,  FTP129_PASV, FTP129_START, FTP129_END, FTP129_TIMEOUT,
        FTP129_NAT};
    if (f < 0 || f >= 21 || (f >= 10 && f < 16))
        return;
    int row = rows[f];
    if (f == 2 && ftpui122.sel >= 0)
        row += clamp(ftpui122.sel - ftpui122.top, 0, FTP122_ROWS - 1);
    if (row < FTP123_FIRST + ftpui122.view)
        ftp_view123(row - FTP123_FIRST);
    int shadow = f == 8 || f == 9;
    if (row + shadow > FTP123_LAST + ftpui122.view)
        ftp_view123(row - FTP123_LAST + shadow);
}
static void ftp_focus122(int f)
{
    ftp_reveal123(f);
    int cap = 0;
    ftpui122.focus = f;
    char *p = ftp_field122(&cap);
    ftpui122.cursor = p ? length(p) : 0;
}
static int ftp_service122(const char *arg, int start)
{
    rede_app70 r;
    if (ftp_request122(arg, &r))
    {
        ftpui122.running = -1;
        ftpui122.msg = "FTP application service unavailable.";
        return 0;
    }
    int state = ftp_status122();
    if (state < 0)
    {
        ftpui122.msg = "FTP server status could not be verified.";
        return 0;
    }
    if (start && r.status == APP70_BACKGROUND && state == 1)
    {
        ftpui122.msg = "FTP server started in background.";
        return 1;
    }
    if (!start && r.status == APP70_DONE && state == 0)
    {
        ftpui122.msg = "FTP server stopped.";
        return 1;
    }
    if (r.status == APP70_BACKGROUND || r.status == APP70_DONE)
    {
        ftpui122.msg = start ? "Server did not enter running state." : "Server is still running.";
        return 0;
    }
    ftp_report122(&r);
    return 0;
}
/* Validate into locals first: no saved state or running server is changed
 * by an invalid NAT entry. A previously automatic range follows a new listen
 * port unless the user has edited either range field. */
static int ftp_nat_apply129(unsigned new_port)
{
    share122_config *c = &ftpui122.cfg;
    unsigned lo, hi, seconds;
    uint32_t ip = 0;
    if ((*ftpui122.pasv && !parse_ip70(ftpui122.pasv, &ip)) || (ip && !valid_pasv_ip129(ip)) ||
        (c->nat_mode && !ip))
    {
        ftpui122.msg = "Invalid PASV address; NAT needs a valid IPv4 address.";
        return 0;
    }
    if (!number70(ftpui122.pstart, &lo, 65535) || !number70(ftpui122.pend, &hi, 65535))
    {
        ftpui122.msg = "Invalid passive port range.";
        return 0;
    }
    if (!ftpui122.range_edited && lo == passive_default129(c->port) && hi == lo + FTP129_SLOTS - 1)
    {
        lo = passive_default129(new_port);
        hi = lo + FTP129_SLOTS - 1;
    }
    if (lo < 1024 || hi < lo || hi - lo + 1 < FTP129_SLOTS || (new_port >= lo && new_port <= hi))
    {
        ftpui122.msg = "Passive range: >=32 ports, 1024-65535, no listen port.";
        return 0;
    }
    if (!number70(ftpui122.timeout, &seconds, FTP129_TIMEOUT_MAX) || !seconds)
    {
        ftpui122.msg = "Data timeout must be 1-3600 seconds.";
        return 0;
    }
    c->port = new_port;
    c->pasv_ip = ip;
    c->passive_start = lo;
    c->passive_end = hi;
    c->data_timeout = seconds;
    ftp_nat_fields129();
    return 1;
}
static void ftp_action122(int id)
{
    share122_config *c = &ftpui122.cfg;
    ftpui122.capture = NONE;
    if (id == 5 || id == 7)
    {
        wipe70(&ftpui122, sizeof ftpui122);
        s.float_focus123 = s.help_open && s.help_modeless123 ? 2 : 0;
        return;
    }
    if (id == 6)
    {
        ftp_help122();
        return;
    }
    if (id == 2)
    {
        ftp_service122("STOP", 0);
        return;
    }
    if (!ftpui122.ready)
        return;
    if (id == 0)
    {
        if (!username122(ftpui122.name) || find122(c, ftpui122.name) >= 0 ||
            c->count >= SHARE122_MAX || c->next > 999999)
        {
            ftpui122.msg = "Invalid/duplicate username or account limit reached.";
            return;
        }
        share122_user *u = &c->users[c->count++];
        wipe70(u, sizeof *u);
        u->id = c->next++;
        shcopy122(u->user, ftpui122.name);
        ftpui122.name[0] = 0;
        ftp_select122(c->count - 1);
        ftp_focus122(6);
        ftpui122.dirty = 1;
        ftpui122.msg = "Enter a nonempty password before Apply.";
        return;
    }
    if (id == 1)
    {
        if (ftpui122.sel < 0)
            return;
        unsigned i = (unsigned)ftpui122.sel;
        for (; i + 1 < c->count; i++)
            c->users[i] = c->users[i + 1];
        wipe70(&c->users[--c->count], sizeof c->users[0]);
        ftp_select122(ftpui122.sel);
        ftp_scroll122(1, ftpui122.top);
        ftp_scroll122(0, ftpui122.left);
        ftpui122.dirty = 1;
        ftpui122.msg = "Account removed; its files are retained.";
        return;
    }
    if (id == 3)
    {
        if (ftpui122.dirty)
        {
            ftpui122.msg = "Apply settings before Start.";
            return;
        }
        ftp_service122("/config", 1);
        return;
    }
    if (id == 4)
    {
        unsigned port;
        if (!number70(ftpui122.port, &port, 65535) || !port)
        {
            ftpui122.msg = "Invalid FTP port.";
            return;
        }
        if (!ftp_nat_apply129(port))
            return;
        if (!valid122(c))
        {
            ftpui122.msg = "Invalid port, path, username or empty password.";
            return;
        }
        int state = ftp_status122();
        if (state < 0)
        {
            ftpui122.msg = "Cannot determine FTP server status; settings not saved.";
            return;
        }
        if (state && !ftp_service122("STOP", 0))
        {
            ftpui122.msg = "Cannot stop FTP server; settings not saved.";
            return;
        }
        int ok = save122(c, ftpbuf122);
        wipe70(ftpbuf122, sizeof ftpbuf122);
        if (!ok)
        {
            ftpui122.msg = "Save failed; check C: and SHARE.TMP. Server not restarted.";
            return;
        }
        ftpui122.dirty = 0;
        ftpui122.range_edited = 0;
        ftp_focus122(12);
        if (ftp_service122("/config", 1))
            ftpui122.msg = "Settings saved. FTP server running.";
        else
        {
            const char *why = ftpui122.msg;
            char reason[74];
            unsigned i = 0;
            while (why && why[i] && i < sizeof reason - 1)
            {
                reason[i] = why[i];
                i++;
            }
            reason[i] = 0;
            const char *prefix = "Saved; FTP start failed: ";
            i = 0;
            while (prefix[i])
            {
                ftpui122.report[i] = prefix[i];
                i++;
            }
            unsigned j = 0;
            while (reason[j] && i < sizeof ftpui122.report - 1)
                ftpui122.report[i++] = reason[j++];
            ftpui122.report[i] = 0;
            ftpui122.msg = ftpui122.report;
            (void)RedeBeep();
        }
    }
}
static void ftp_key122(u32 scan, u32 ch)
{
    ftpui122.capture = NONE;
    ftpui122.scroll = 0;
    if (ch == 27)
    {
        ftp_action122(5);
        return;
    }
    if (scan == 0x3b)
    {
        ftp_action122(6);
        return;
    }
    if ((scan == 0x49 || scan == 0x51) && ftpui122.focus != 2)
    {
        ftp_view123(ftpui122.view + (scan == 0x49 ? -6 : 6));
        return;
    }
    if (ch == 9)
    {
        static const int order[] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 16,
                                    17, 18, 19, 20, 10, 11, 12, 13, 14, 15};
        unsigned i = 0;
        while (i < 21 && order[i] != ftpui122.focus)
            i++;
        ftp_focus122(order[(i + 1) % 21]);
        return;
    }
    if (ftpui122.focus == 2)
    {
        if (scan == 0x48 || scan == 0x50 || scan == 0x49 || scan == 0x51 || scan == 0x47 ||
            scan == 0x4f)
        {
            int delta = scan == 0x48   ? -1
                        : scan == 0x50 ? 1
                        : scan == 0x49 ? -FTP122_ROWS
                        : scan == 0x51 ? FTP122_ROWS
                        : scan == 0x47 ? -(int)SHARE122_MAX
                                       : (int)SHARE122_MAX;
            ftp_select122(ftpui122.sel + delta);
            ftp_reveal123(2);
            return;
        }
        if (scan == 0x4b || scan == 0x4d)
        {
            ftp_scroll122(0, ftpui122.left + (scan == 0x4b ? -1 : 1));
            return;
        }
    }
    if (ftpui122.focus >= 8 && ftpui122.focus < 16)
    {
        if (ch == 13 || ch == ' ')
            ftp_action122(ftpui122.focus - 8);
        return;
    }
    if (!ftpui122.ready)
        return;
    if (ftpui122.focus == 20 && (ch == ' ' || ch == 13))
    {
        ftpui122.cfg.nat_mode ^= 1;
        ftpui122.dirty = 1;
        return;
    }
    if (ftpui122.focus == 7 && ftpui122.sel >= 0 && (ch == ' ' || ch == 13))
    {
        ftpui122.cfg.users[ftpui122.sel].blocked ^= 1;
        ftpui122.dirty = 1;
        return;
    }
    if (ch == 13 && ftpui122.focus == 3)
    {
        ftp_action122(0);
        return;
    }
    int cap = 0;
    char *p = ftp_field122(&cap);
    if (!p)
        return;
    ftp_reveal123(ftpui122.focus);
    int n = length(p), at = clamp(ftpui122.cursor, 0, n);
    if (scan == 0x4b)
    {
        ftpui122.cursor = max(0, at - 1);
        return;
    }
    if (scan == 0x4d)
    {
        ftpui122.cursor = min(n, at + 1);
        return;
    }
    if (scan == 0x47)
    {
        ftpui122.cursor = 0;
        return;
    }
    if (scan == 0x4f)
    {
        ftpui122.cursor = n;
        return;
    }
    if (scan == 0x53 || ch == 1)
    {
        wipe70(p, (unsigned)cap + 1);
        ftpui122.cursor = 0;
    }
    else if (ch == 8 && at)
    {
        for (int i = at; i <= n; i++)
            p[i - 1] = p[i];
        p[n] = 0;
        ftpui122.cursor = at - 1;
    }
    else if (printable(ch) && n < cap)
    {
        if ((ftpui122.focus == 0 || (ftpui122.focus >= 17 && ftpui122.focus <= 19)) &&
            (ch < '0' || ch > '9'))
            return;
        if (ftpui122.focus == 16 && (ch < '0' || ch > '9') && ch != '.')
            return;
        if (ftpui122.focus == 3)
        {
            char b[2] = {(char)ch, 0};
            if (!username122(b))
            {
                (void)RedeBeep();
                return;
            }
        }
        for (int i = n + 1; i > at; i--)
            p[i] = p[i - 1];
        p[at] = (char)ch;
        ftpui122.cursor = at + 1;
    }
    else
        return;
    if (ftpui122.focus == 17 || ftpui122.focus == 18)
        ftpui122.range_edited = 1;
    if (ftpui122.focus != 3)
        ftpui122.dirty = 1;
}
static void ftp_bar122(int v, int at, int dragging)
{
    int n = v ? FTP122_ROWS : FTP122_COLS, old = v ? ftpui122.top : ftpui122.left,
        lim = ftp_limit122(v);
    if (!dragging && at == 0)
        ftp_scroll122(v, old - 1);
    else if (!dragging && at == n - 1)
        ftp_scroll122(v, old + 1);
    else if (lim && (dragging || at != 1 + old * (n - 3) / lim))
        ftp_scroll122(v, ((clamp(at, 1, n - 2) - 1) * lim + (n - 3) / 2) / (n - 3));
}
static int ftp_inside123(int x, int y)
{
    return ftpui122.open && y >= 1 && y < H - 1 && x >= ftpui122.x && x < ftpui122.x + FTP123_W &&
           y >= ftpui122.y && y < ftpui122.y + FTP123_H;
}
static int ftp_button_y123(int i)
{
    return fby122[i] - (i < 2 ? ftpui122.view : 0);
}
static int ftp_body123(int y)
{
    return y >= FTP123_FIRST && y <= FTP123_LAST;
}
static void ftp_outer_bar123(int y, int drag)
{
    int n = FTP123_LAST - FTP123_FIRST + 1, at = y - FTP123_FIRST;
    if (!drag && at == 0)
        ftp_view123(ftpui122.view - 1);
    else if (!drag && at == n - 1)
        ftp_view123(ftpui122.view + 1);
    else
        ftp_view123(((clamp(at, 1, n - 2) - 1) * FTP123_MAX + (n - 3) / 2) / (n - 3));
}
static void ftp_mouse122(int gx, int gy, int pressed, int held, int wheel)
{
    int x = gx - ftpui122.x + 1, y = gy - ftpui122.y + 1;
    if (ftpui122.drag)
    {
        if (!held)
        {
            ftpui122.drag = 0;
            return;
        }
        ftpui122.x = clamp(gx - ftpui122.grabx, 2 - FTP123_W, W - 2);
        ftpui122.y = clamp(gy - ftpui122.graby, 1, H - 2);
        return;
    }
    if (ftpui122.capture != NONE)
    {
        int i = ftpui122.capture;
        if (y != ftp_button_y123(i) || x < fbx122[i] || x >= fbx122[i] + length(ftpbuttons122[i]))
            ftpui122.capture = NONE;
        else if (!held)
            ftp_action122(i);
        return;
    }
    int ly = y + ftpui122.view;
    if (ftpui122.scroll)
    {
        if (!held)
        {
            ftpui122.scroll = 0;
            return;
        }
        if (ftpui122.scroll == 3)
            ftp_outer_bar123(y, 1);
        else
        {
            int v = ftpui122.scroll == 1;
            ftp_bar122(v, v ? ly - FTP123_LIST : x - 3, 1);
        }
        return;
    }
    if (wheel && ftp_body123(y) && x > 1 && x < FTP123_W + 1)
    {
        if (x >= 3 && x <= 27 && ly >= FTP123_LIST && ly < FTP123_LIST + FTP122_ROWS &&
            ((wheel > 0 && ftpui122.top > 0) || (wheel < 0 && ftpui122.top < ftp_limit122(1))))
            ftp_scroll122(1, ftpui122.top - clamp(wheel, -127, 127) * 3);
        else
            ftp_view123(ftpui122.view - clamp(wheel, -127, 127) * 3);
        return;
    }
    if (!pressed)
        return;
    if (y == 1 && x >= 3 && x <= 5)
    {
        ftp_action122(5);
        return;
    }
    if (y == 1)
    {
        ftpui122.drag = 1;
        ftpui122.grabx = gx - ftpui122.x;
        ftpui122.graby = gy - ftpui122.y;
        return;
    }
    if (x == FTP123_W - 1 && ftp_body123(y))
    {
        ftp_outer_bar123(y, 0);
        if (y > FTP123_FIRST && y < FTP123_LAST)
            ftpui122.scroll = 3;
        return;
    }
    for (int i = 0; i < 8; i++)
        if (y == ftp_button_y123(i) && (i >= 2 || ftp_body123(y)) && x >= fbx122[i] &&
            x < fbx122[i] + length(ftpbuttons122[i]))
        {
            ftpui122.focus = i + 8;
            ftpui122.capture = i;
            return;
        }
    if (!ftpui122.ready || !ftp_body123(y))
        return;
    if (ly == 4 && x >= 18 && x < 24)
        ftp_focus122(0);
    else if (ly == 7 && x >= 18 && x < 70)
        ftp_focus122(1);
    else if (x >= 3 && x < 27 && ly >= FTP123_LIST && ly < FTP123_LIST + FTP122_ROWS)
    {
        ftpui122.focus = 2;
        int i = ftpui122.top + ly - FTP123_LIST;
        if (i < (int)ftpui122.cfg.count)
            ftp_select122(i);
    }
    else if (x == 27 && ly >= FTP123_LIST && ly < FTP123_LIST + FTP122_ROWS)
    {
        ftp_bar122(1, ly - FTP123_LIST, 0);
        if (ly > FTP123_LIST && ly < FTP123_LIST + FTP122_ROWS - 1)
            ftpui122.scroll = 1;
    }
    else if (ly == FTP123_LIST + FTP122_ROWS && x >= 3 && x <= 26)
    {
        ftp_bar122(0, x - 3, 0);
        if (x > 3 && x < 26)
            ftpui122.scroll = 2;
    }
    else if (ly == 21 && x >= 3 && x < 35)
        ftp_focus122(3);
    else if (x >= 49 && x < 70 && ly == 11)
        ftp_focus122(4);
    else if (x >= 49 && x < 70 && ly == 14)
        ftp_focus122(5);
    else if (x >= 49 && x < 70 && ly == 17)
        ftp_focus122(6);
    else if (x >= 36 && x < 50 && ly == 19)
    {
        ftp_focus122(7);
        ftp_key122(0, ' ');
    }
    else if (x >= FTP129_FIELD_X && x < FTP129_FIELD_X + 16 && ly == FTP129_PASV)
        ftp_focus122(16);
    else if (x >= FTP129_FIELD_X && x < FTP129_FIELD_X + 6 && ly == FTP129_START)
        ftp_focus122(17);
    else if (x >= FTP129_FIELD_X && x < FTP129_FIELD_X + 6 && ly == FTP129_END)
        ftp_focus122(18);
    else if (x >= FTP129_FIELD_X && x < FTP129_FIELD_X + 6 && ly == FTP129_TIMEOUT)
        ftp_focus122(19);
    else if (x >= 3 && x < 15 && ly == FTP129_NAT)
    {
        ftp_focus122(20);
        ftp_key122(0, ' ');
    }
}
/* Logical body coordinates are translated and clipped before any VGA write. */
static void ftp_cell123(int x, int y, int c, int a)
{
    cell(x + ftpui122.x - 1, y + ftpui122.y - 1, c, a);
}
static void ftp_text123(int x, int y, const char *p, int a, int end)
{
    text(x + ftpui122.x - 1, y + ftpui122.y - 1, p, a, end + ftpui122.x - 1);
}
static void ftp_body_text123(int x, int y, const char *p, int a, int end)
{
    y -= ftpui122.view;
    if (ftp_body123(y))
        ftp_text123(x, y, p, a, end);
}
static void ftp_body_cell123(int x, int y, int c, int a)
{
    y -= ftpui122.view;
    if (ftp_body123(y))
        ftp_cell123(x, y, c, a);
}
static void ftp_body_fill123(int x, int y, int w, int a)
{
    y -= ftpui122.view;
    if (ftp_body123(y))
        fill(x + ftpui122.x - 1, y + ftpui122.y - 1, w, 1, ' ', a);
}
static void ftp_field_draw122(int x, int y, int w, const char *p, int focus, int secret)
{
    if (!ftp_body123(y - ftpui122.view))
        return;
    int active = ftpui122.ready && s.float_focus123 == 1 && ftpui122.focus == focus,
        a = !ftpui122.ready ? 0x78
            : active        ? 0x1f
                            : 0x17,
        n = length(p), at = active ? clamp(ftpui122.cursor, 0, n) : 0, off = max(0, at - w + 1);
    ftp_body_fill123(x, y, w, a);
    for (int i = off; i < n && i - off < w; i++)
        ftp_body_cell123(x + i - off, y, secret ? '*' : vga_char((u8)p[i]), a);
    if (active)
    {
        int cx = x + ftpui122.x - 1 + at - off, cy = y - ftpui122.view + ftpui122.y - 1;
        if (cx >= 0 && cx < W && cy >= 1 && cy < H - 1)
            s.caret = cy * W + cx;
    }
}
static void ftp_draw122(void)
{
    share122_config *c = &ftpui122.cfg;
    share122_user *u = ftpui122.sel < 0 ? 0 : &c->users[ftpui122.sel];
    int old = s.caret;
    rectangle_shadow(ftpui122.x, ftpui122.y, FTP123_W, FTP123_H);
    box_frame(ftpui122.x, ftpui122.y, FTP123_W, FTP123_H, 0x70);
    ftp_text123(3, 1, "[x]", 0x70, 6);
    ftp_text123(33, 1, " FTP Settings ", 0x70, 49);
    if (s.float_focus123 == 1)
        s.caret = NONE;
    ftp_text123(3, 2,
                ftpui122.running < 0 ? "Server: status unavailable"
                : ftpui122.running   ? "Server: running"
                                     : "Server: stopped",
                0x70, 70);
    ftp_body_text123(3, 4, "Listen port:", 0x70, 18);
    ftp_field_draw122(18, 4, 6, ftpui122.port, 0, 0);
    ftp_body_text123(3, 7, "Share folder:", 0x70, 18);
    ftp_field_draw122(18, 7, 52, c->root, 1, 0);
    ftp_body_text123(3, 9, "Users", 0x70, 27);
    ftp_body_text123(36, 9, "Selected user", 0x70, 70);
    for (int i = 0; i < FTP122_ROWS; i++)
    {
        int idx = ftpui122.top + i, a = idx < (int)c->count && idx == ftpui122.sel ? 0x2f : 0x17,
            y = FTP123_LIST + i;
        ftp_body_fill123(3, y, FTP122_COLS, a);
        if (idx < (int)c->count)
        {
            const char *p = c->users[idx].user;
            ftp_body_text123(3, y, p + min(length(p), ftpui122.left), a, 27);
        }
        int lim = ftp_limit122(1), thumb = 1 + ftpui122.top * (FTP122_ROWS - 3) / max(1, lim);
        ftp_body_cell123(27, y,
                         i == 0                 ? 30
                         : i == FTP122_ROWS - 1 ? 31
                         : lim && i == thumb    ? 219
                                                : 176,
                         0x70);
    }
    int lim = ftp_limit122(0), thumb = 1 + ftpui122.left * (FTP122_COLS - 3) / max(1, lim);
    for (int i = 0; i < FTP122_COLS; i++)
        ftp_body_cell123(3 + i, 18,
                         i == 0                 ? 17
                         : i == FTP122_COLS - 1 ? 16
                         : lim && i == thumb    ? 219
                                                : 176,
                         0x70);
    ftp_body_cell123(27, 18, 217, 0x70);
    ftp_body_text123(3, 20, "Username:", 0x70, 30);
    ftp_field_draw122(3, 21, 32, ftpui122.name, 3, 0);
    ftp_body_text123(36, 11, "First name:", 0x70, 49);
    ftp_body_text123(36, 14, "Last name:", 0x70, 49);
    ftp_body_text123(36, 17, "Password:", 0x70, 49);
    if (u)
    {
        ftp_field_draw122(49, 11, 21, u->first, 4, 0);
        ftp_field_draw122(49, 14, 21, u->last, 5, 0);
        ftp_field_draw122(49, 17, 21, u->pass, 6, 1);
        ftp_body_text123(
            36, 18, u->sealed ? "Blank = unchanged password" : "Password required for new account",
            0x70, 70);
        ftp_body_text123(36, 19, u->blocked ? "[x] Blocked" : "[ ] Blocked",
                         ftpui122.focus == 7 ? 0x2f : 0x70, 70);
        char id[7];
        id122(u->id, id);
        ftp_body_text123(36, 21, "User ID:", 0x70, 49);
        ftp_body_text123(49, 21, id, 0x70, 70);
        char home[140], packed[256];
        if (root72(c->root, packed) && *packed)
        {
            path_text122(home, c, u->id);
            ftp_body_text123(36, 22, home, 0x70, 70);
        }
    }
    /* Keep two columns at both frame edges (right scrollbar is independent). */
    for (int x = 3; x <= FTP123_W - 2; x++)
        ftp_body_cell123(x, FTP129_SEP, 196, 0x70);
    ftp_body_text123(3, FTP129_PASV, "PASV Address:", 0x70, FTP129_FIELD_X);
    ftp_field_draw122(FTP129_FIELD_X, FTP129_PASV, 16, ftpui122.pasv, 16, 0);
    ftp_body_text123(3, FTP129_START, "Passive Port Start:", 0x70, FTP129_FIELD_X);
    ftp_field_draw122(FTP129_FIELD_X, FTP129_START, 6, ftpui122.pstart, 17, 0);
    ftp_body_text123(3, FTP129_END, "Passive Port End:", 0x70, FTP129_FIELD_X);
    ftp_field_draw122(FTP129_FIELD_X, FTP129_END, 6, ftpui122.pend, 18, 0);
    ftp_body_text123(3, FTP129_TIMEOUT, "Data Timeout (seconds):", 0x70, FTP129_FIELD_X);
    ftp_field_draw122(FTP129_FIELD_X, FTP129_TIMEOUT, 6, ftpui122.timeout, 19, 0);
    ftp_body_text123(3, FTP129_NAT, c->nat_mode ? "[x] NAT Mode" : "[ ] NAT Mode",
                     ftpui122.focus == 20 && s.float_focus123 == 1 ? 0x2f : 0x70, 30);
    for (int i = 0; i < 8; i++)
    {
        int x = fbx122[i], y = ftp_button_y123(i), w = length(ftpbuttons122[i]);
        if (i < 2 && !ftp_body123(y))
            continue;
        if (ftpui122.capture == i)
            x++;
        else
        {
            ftp_cell123(x + w, y, 0xdc, 0x70);
            if (i >= 2 || ftp_body123(y + 1))
                for (int j = 1; j <= w; j++)
                    ftp_cell123(x + j, y + 1, 0xdf, 0x70);
        }
        int a = (!ftpui122.ready && (i == 0 || i == 1 || i == 3 || i == 4)) ? 0x78
                : ftpui122.focus == i + 8 && s.float_focus123 == 1          ? 0x2f
                                                                            : 0x20;
        ftp_text123(x, y, ftpbuttons122[i], a, x + w);
    }
    int t = FTP123_FIRST + 1 + ftpui122.view * (FTP123_LAST - FTP123_FIRST - 2) / FTP123_MAX;
    for (int y = FTP123_FIRST; y <= FTP123_LAST; y++)
        ftp_cell123(FTP123_W - 1, y,
                    y == FTP123_FIRST  ? 30
                    : y == FTP123_LAST ? 31
                    : y == t           ? 219
                                       : 176,
                    0x70);
    for (int x = 2; x < FTP123_W; x++)
        ftp_cell123(x, 15, 196, 0x70);
    ftp_text123(3, 16, ftpui122.msg ? ftpui122.msg : "", 0x70, FTP123_W - 1);
    if (s.float_focus123 != 1)
        s.caret = old;
}
