#ifndef REDE_FTP_EDITOR233_H
#define REDE_FTP_EDITOR233_H
#include "share.h"
#include "../amiga/edit.h"

/* Process-private draft shared by the two PE front ends. Only the masked
 * display projection crosses the window boundary. No passwords in history. */
static struct {
    share122_config cfg;
    char port[6], address[16], low[6], high[6], timeout[5];
    unsigned page, row, index, confirm, auto_range, dirty;
    int pos, anchor;
    uint8_t original[32];
    const char *status;
} ftp233;
static char scratch233[SHARE122_CAP];

static unsigned rows233(void)
{
    return ftp233.page == 0 ? 2 : ftp233.page == 2 && !ftp233.cfg.count ? 0 : 5;
}
static char *field233(unsigned i)
{
    if (!ftp233.page)
        return i ? ftp233.cfg.root : ftp233.port;
    if (i == 4)
        return 0;
    share122_user *u = &ftp233.cfg.users[ftp233.index];
    char *fields[][4] = {{ftp233.address, ftp233.low, ftp233.high, ftp233.timeout},
                          {u->user, u->first, u->last, u->pass}};
    return fields[ftp233.page - 1][i];
}
static void focus233(unsigned page, unsigned row, const char *status)
{
    ftp233.page = page;
    ftp233.row = row;
    char *s = rows233() ? field233(row) : 0;
    ftp233.pos = s ? len70(s) : 0;
    ftp233.anchor = ftp233.pos;
    ftp233.status = status;
    ftp233.confirm = 0;
}
static void range233(unsigned lo, unsigned hi)
{
    *dec122(ftp233.low, lo) = 0;
    *dec122(ftp233.high, hi) = 0;
}
/* Multiple Settings windows can exist. The cooperative guest executes this
 * check and save within one event. Ignore unrelated changes to the CM hive. */
static int current233(uint8_t digest[32])
{
    rede_request54 r;
    int ok = !fs72(R54_FTP_GET214, "", 0, scratch233, SHARE122_CAP, &r) &&
             r.result < SHARE122_CAP;
    if (ok) sha256_sum75(scratch233, r.result, digest);
    wipe70(scratch233, sizeof scratch233);
    return ok;
}
static int open233(void)
{
    rede_request54 r;
    wipe70(&ftp233, sizeof ftp233);
    share122_config *c = &ftp233.cfg;
    int loaded = fs72(R54_MOUNT, "", 0, 0, 0, &r) ? -1 : load122(c, scratch233);
    wipe70(scratch233, sizeof scratch233);
    if (loaded < 0 || !current233(ftp233.original))
    {
        wipe70(&ftp233, sizeof ftp233);
        return 0;
    }
    *dec122(ftp233.port, c->port) = 0;
    *dec122(ftp233.timeout, c->data_timeout) = 0;
    ip_text129(ftp233.address, c->pasv_ip);
    range233(passive_start129(c), passive_end129(c));
    ftp233.auto_range = passive_start129(c) == passive_default129(c->port) &&
                        passive_end129(c) == passive_start129(c) + FTP129_SLOTS - 1;
    focus233(0, 0, loaded ? "FTP profile loaded from registry" : "New FTP profile - defaults");
    return 1;
}
static int save233(void)
{
    share122_config *c = &ftp233.cfg;
    c->pasv_ip = 0;
    if (!number70(ftp233.port, &c->port, 65535) || !c->port)
        focus233(0, 0, "Enter a port from 1 to 65535");
    else if (!canonical122(c))
        focus233(0, 1, "Use a folder on C: with short names");
    else if ((*ftp233.address && !parse_ip70(ftp233.address, &c->pasv_ip)) ||
             (c->pasv_ip && !valid_pasv_ip129(c->pasv_ip)) || (c->nat_mode && !c->pasv_ip))
        focus233(1, 0, "Invalid PASV address for this mode");
    else if (!number70(ftp233.timeout, &c->data_timeout, FTP129_TIMEOUT_MAX) || !c->data_timeout)
        focus233(1, 3, "Timeout must be 1 to 3600 seconds");
    else if (!number70(ftp233.low, &c->passive_start, 65535) || c->passive_start < 1024 ||
             !number70(ftp233.high, &c->passive_end, 65535) || !valid_nat129(c))
        focus233(1, 1, "Need 32+ ports above 1023 excluding FTP port");
    else
    {
        for (unsigned i = 0; i < c->count; i++)
        {
            share122_user *u = &c->users[i];
            if (!username122(u->user) || find122(c, u->user) != (int)i)
            {
                ftp233.index = i;
                focus233(2, 0, "Use a unique name with letters or digits");
                return 0;
            }
            if (!u->sealed && !*u->pass)
            {
                ftp233.index = i;
                focus233(2, 3, "Enter a password for the new user");
                return 0;
            }
        }
        uint8_t digest[32];
        if (!current233(digest))
        {
            ftp233.status = "Registry unavailable - cannot save";
            return 0;
        }
        for (unsigned i = 0; i < sizeof digest; i++)
            if (ftp233.original[i] != digest[i])
            {
                ftp233.status = "Profile changed - cancel and reopen";
                return 0;
            }
        int ok = save122(c, scratch233);
        wipe70(scratch233, sizeof scratch233);
        if (ok)
            return 1;
        ftp233.status = "Save failed - check drive C: and share";
    }
    return 0;
}
static void toggle233(void)
{
    ftp233.dirty = 1;
    if (ftp233.page == 1)
        ftp233.cfg.nat_mode ^= 1;
    else if (ftp233.page == 2 && ftp233.cfg.count)
        ftp233.cfg.users[ftp233.index].blocked ^= 1;
}
static int edit_origin233(void)
{
    return ftp233.pos > 20 ? ftp233.pos - 20 : 0;
}
static int edit_capacity233(void)
{
    static const int limits[3][4] = {{5,120,0,0},{15,5,5,4},{32,32,32,24}};
    return limits[ftp233.page][ftp233.row]; /* Caller has a text field. */
}
static void edited233(const char *text)
{
    unsigned page = ftp233.page, row = ftp233.row, port;
    ftp233.dirty = 1;
    ftp233.status = "";
    if (page == 1 && (row == 1 || row == 2))
        ftp233.auto_range = 0;
    if (!page && !row && ftp233.auto_range && number70(text, &port, 65535) && port)
    {
        unsigned lo = passive_default129(port);
        range233(lo, lo + FTP129_SLOTS - 1);
    }
}
static void edit233(unsigned ch, unsigned scan, int shift)
{
    unsigned page = ftp233.page, row = ftp233.row;
    if (!rows233())
        return;
    if (ch == 9 || ch == 13)
    {
        focus233(page, (row + 1) % rows233(), "");
        return;
    }
    char *s = field233(row);
    if (!s)
    {
        if (ch == ' ') toggle233();
        return;
    }
    int n = (int)len70(s);
    if (ftp233.pos > n) ftp233.pos = n;
    if (ftp233.anchor > n) ftp233.anchor = n;
    if (amiga_edit_move(scan, shift, n, &ftp233.pos, &ftp233.anchor)) return;
    int p = ftp233.pos, selected = p != ftp233.anchor;
    if (ch == 8 || scan == 0x53 || ch == 127)
    {
        if (!selected)
        {
            if (ch == 8 && p) ftp233.anchor = p - 1;
            else if (ch != 8 && p < n) ftp233.anchor = p + 1;
            else return;
        }
        amiga_edit_erase(s, n, &ftp233.pos, &ftp233.anchor);
    }
    else if ((ch >= 32 && ch <= 126) || umlaut122(ch))
    {
        if (n >= edit_capacity233() && !selected)
        {
            ftp233.status = "Field full";
            return;
        }
        n = amiga_edit_erase(s, n, &ftp233.pos, &ftp233.anchor);
        p = ftp233.pos;
        for (int j = n + 1; j > p; --j) s[j] = s[j-1];
        s[p++] = (char)ch;
        ftp233.pos = ftp233.anchor = p;
    }
    else return;
    edited233(s);
}
/* Coordinates relative to a 400px panel. Top row: pages, Save, Cancel.
 * Bottom row (users only): Prev, Next, Add, Delete. */
static unsigned hit233(unsigned x, unsigned y)
{
    if (x >= 132 && x < 392 && y >= 94 && y < 214 && (y-94)%24 < 20)
        return 20 + (y-94)/24;
    if (x < 12 || x >= 392 || (x-12)%76 >= 66) return 0;
    unsigned b = (x-12)/76;
    if (y >= 50 && y < 70) return 1 + b;
    if (y >= 220 && y < 240 && b < 4) return 6 + b;
    return 0;
}
#define FTP233_ERROR "Cannot read FTP profile - check C: and registry"
#define FTP233_SAVED "FTP saved - restart FTPSRV to apply"
#define FTP233_CANCEL "FTP changes discarded"
/* Returns a completion message, or NULL while editing. */
static const char *event233(unsigned button, unsigned ch, unsigned scan, int shift)
{
    share122_config *c = &ftp233.cfg;
    int confirm = ftp233.confirm;
    ftp233.confirm = 0;
    if (confirm) ftp233.status = "";
    if (scan >= 0x3b && scan <= 0x3d) button = scan - 0x3a;
    if (scan == 0x3f) button = 4;
    if (scan == 0x52 && ftp233.page == 2) button = 8;
    if (button == 5 || ch == 27 || (button == 4 && save233()))
    {
        wipe70(&ftp233, sizeof ftp233);
        return button == 4 ? FTP233_SAVED : FTP233_CANCEL;
    }
    if (!button)
        edit233(ch, scan, shift);
    else if (button <= 3)
        focus233(button-1, 0, button == 3 ? "Blank password keeps existing password" :
                 button == 2 ? "NAT uses the advertised PASV address" : "F5 saves all pages");
    else if (button >= 20 && button < 20 + rows233())
    {
        focus233(ftp233.page, button-20, "");
        if (button == 24) toggle233();
    }
    else if (ftp233.page == 2 && button >= 6 && button <= 9)
    {
        if (button == 8)
        {
            if (c->count == SHARE122_MAX || c->next >= 1000000)
            {
                ftp233.status = "User limit reached";
                return 0;
            }
            ftp233.dirty = 1;
            ftp233.index = c->count++;
            c->users[ftp233.index].id = c->next++;
        }
        else if (!c->count) return 0;
        else if (button == 9)
        {
            if (!confirm)
            {
                ftp233.confirm = 1;
                ftp233.status = "Delete again to remove user. Files stay.";
                return 0;
            }
            ftp233.dirty = 1;
            for (unsigned j = ftp233.index; j + 1 < c->count; j++)
                c->users[j] = c->users[j+1];
            wipe70(&c->users[--c->count], sizeof *c->users);
            if (ftp233.index && ftp233.index == c->count) ftp233.index--;
        }
        else ftp233.index = (ftp233.index + (button == 6 ? c->count-1 : 1)) % c->count;
        focus233(2, 0, button == 8 ? "New user - name and password required" :
                       "Blank password keeps existing password");
    }
    return 0;
}
static void project233(char lines[12][48], char *status)
{
    static const char *const labels[][5] = {
        {"Control port", "Share folder"},
        {"PASV address","First port","Last port","Timeout (s)","NAT mode"},
        {"Username","First name","Last name","New password","Blocked"}};
    unsigned page = ftp233.page;
    share122_config *c = &ftp233.cfg;
    wipe70(lines, 12 * 48);
    shcopy122(status, ftp233.status);
    lines[11][0] = (char)page;
    lines[11][1] = (char)ftp233.row;
    char *p = put122(lines[10], "FTP Server  /  ");
    if (page < 2) shcopy122(p, page ? "Passive mode" : "General");
    else if (!c->count) shcopy122(p, "No users - click Add");
    else
    {
        p = dec122(put122(p, "User "), ftp233.index+1);
        p = dec122(put122(p, " of "), c->count);
        id122(c->users[ftp233.index].id, put122(p, "   ID "));
    }
    if (!page)
    {
        /* Informational rows are outside the editable row count. */
        shcopy122(lines[7], "Passive ports");
        *put122(put122(put122(lines[2], ftp233.low), " - "), ftp233.high) = 0;
        shcopy122(lines[8], "User accounts");
        *dec122(lines[3], c->count) = 0;
        shcopy122(lines[9], "Shortcuts");
        shcopy122(lines[4], "F1-F3 pages   F5 save");
    }
    for (unsigned i = 0; i < rows233(); i++)
    {
        shcopy122(lines[5+i], labels[page][i]);
        char *s = field233(i), *out = lines[i];
        int active = i == ftp233.row;
        if (!s)
        {
            unsigned on = page == 1 ? c->nat_mode : c->users[ftp233.index].blocked;
            shcopy122(out, on ? "[x] On" : "[ ] Off");
            continue;
        }
        lines[11][4] |= (char)(1u << i); /* Editable rows for Workbench hit testing. */
        int j = active ? edit_origin233() : 0;
        int start = ftp233.anchor < ftp233.pos ? ftp233.anchor : ftp233.pos;
        int end = ftp233.anchor > ftp233.pos ? ftp233.anchor : ftp233.pos;
        while (out-lines[i] < 22)
        {
            if (active && j == ftp233.pos)
            {
                *out++ = '|';
                if (out-lines[i] == 22) break;
            }
            if (!s[j]) break;
            if (active && j >= start && j < end)
            {
                if (!lines[11][3]) lines[11][2] = (char)(out - lines[i]);
                lines[11][3] = (char)(out - lines[i] + 1);
            }
            *out++ = page == 2 && i == 3 ? '*' : s[j];
            ++j;
        }
    }
}
#endif
