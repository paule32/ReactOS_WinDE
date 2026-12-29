#include "console.h"
#ifdef REDE_GUI_CONSOLE160
#include "../common/dos21_288.h"
#endif
#ifdef REDE_PING_PE
#include "ping_pe.h"
#endif
static u32 length(const char *p)
{
    u32 n = 0;
    while (p[n])
        n++;
    return n;
}
static void copystr(char *d, const char *s)
{
    while ((*d++ = *s++))
        ;
}
static void bytes(char *d, const char *s, u32 n)
{
    while (n--)
        *d++ = *s++;
}
/* German characters are stored as single-byte CP1252, keeping cell indices. */
static int printable(u32 c)
{
    return (c >= 32 && c <= 126) || c == 0xc4 || c == 0xd6 || c == 0xdc || c == 0xdf || c == 0xe4 ||
           c == 0xf6 || c == 0xfc;
}
static char upper(char c)
{
    return c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
}
static int eq(const char *a, const char *b)
{
    while (*a && upper(*a) == upper(*b))
    {
        a++;
        b++;
    }
    return upper(*a) == upper(*b);
}
static void push(con_state *s, const char *p, u32 n)
{
    s->sel_active = 0;
    u32 slot;
    if (s->count == CON_HISTORY)
    {
        slot = s->start;
        s->start = (s->start + 1) % CON_HISTORY;
    }
    else
    {
        slot = (s->start + s->count) % CON_HISTORY;
        s->count++;
    }
    bytes(s->history[slot], p, n);
    s->history[slot][n] = 0;
}
static void line(con_state *s, const char *p)
{
    u32 n = length(p);
    while (n >= CON_LINE)
    {
        push(s, p, CON_LINE - 1);
        p += CON_LINE - 1;
        n -= CON_LINE - 1;
    }
    push(s, p, n);
}
#ifdef REDE_GUI_CONSOLE160
static void dos21_gui_line288(void *ctx,const char *p){line((con_state*)ctx,p);}
#endif
void con_output(con_state *s, const char *p)
{
    line(s, p);
    s->scroll = 0;
}
static char *decimal(char *p, u32 v)
{
    char b[10];
    u32 n = 0;
    do
    {
        b[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        *p++ = b[--n];
    *p = 0;
    return p;
}
static char *shortname(char *p, const char *n)
{
    for (u32 k = 0; k < 8 && n[k] != ' '; k++)
        *p++ = n[k];
    if (n[8] != ' ')
    {
        *p++ = '.';
        for (u32 k = 8; k < 11 && n[k] != ' '; k++)
            *p++ = n[k];
    }
    *p = 0;
    return p;
}
static char *prompt(con_state *s, char *b)
{
#ifdef REDE_GUI_CONSOLE160
    if (gui_network_prompt169[0])
    {
        copystr(b, gui_network_prompt169);
        return b + length(b);
    }
    if (gui_drive164() == 'D')
        return gui_prompt164(s, b);
#endif
    char *p = b;
    *p++ = 'C';
    *p++ = ':';
    *p++ = '\\';
    for (const char *n = s->path; *n; n += 12)
    {
        p = shortname(p, n);
        if (!n[11])
            break;
        *p++ = '\\';
    }
    *p++ = '>';
    *p = 0;
    return p;
}
static int separator(char c)
{
    return c == '\\' || c == '/';
}
#ifdef REDE_GUI_CONSOLE160
#include "../userland/shell32/filetools261.h"
static int net_command169(const char *name)
{
    static const char *const names[] = {"PING", "IPCONFIG", "FTP", "AUDIOTST", "MODPLAY", "SIDPLAY", "FORMAT", "DISKINFO", "CHKDSK", "PRINT", "SPOOLSV", "PRINTMGR", "ROUTE", "ARP", "TRACERT", "NSLOOKUP", "NETSTAT", "TELNET", "FTPSRV", "NETDUMP", COMMANDS261(SHORT261)};
    if (upper(name[0]) == 'D' && name[1] == ':')
    {
        name += 2;
        if (!separator(*name))
            return 0;
    }
    if (separator(*name))
    {
        const char *path = "/WIN32/";
        while (*path && (upper(*name) == *path || (*path == '/' && separator(*name))))
            path++, name++;
        if (*path) return 0;
        int apps = 0;
        if (upper(name[0]) == 'A' && upper(name[1]) == 'P' && upper(name[2]) == 'P' &&
            upper(name[3]) == 'S' && separator(name[4]))
        {
            name += 5;
            apps = 1;
        }
        /* The old APPS/NET spelling remains an input alias only. */
        if (upper(name[0]) == 'N' && upper(name[1]) == 'E' && upper(name[2]) == 'T' &&
            separator(name[3]))
        {
            name += 4;
            apps = 0;
        }
        else if (!apps)
            return 0;
        for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
        {
            int network = i < 3 || (i >= 12 && i < FIRST_FILE261);
            if ((apps && (network || i == 4 || i == 5 || i == 11)) || (!apps && !network))
                continue;
            const char *n = name, *p = names[i];
            while (*p && upper(*n) == *p) { n++; p++; }
            if (!*p && (!*n || eq(n, ".EXE"))) return (int)i + 6;
        }
        return 0;
    }
    for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
    {
        const char *n = name, *p = names[i];
        while (*p && upper(*n) == *p)
        {
            n++;
            p++;
        }
        if (!*p && (!*n || eq(n, ".EXE")))
            return (int)i + 6;
    }
    return 0;
}
#endif
/* DOS short paths only; normalize ., .., C: and root. No wildcard expansion. */
static int resolve(con_state *s, const char *arg, char out[CON_PATH])
{
    u32 n = length(s->path);
    copystr(out, s->path);
    if (arg[0] && arg[1] == ':')
    {
        if (upper(*arg) != 'C')
            return -1;
        arg += 2;
    }
    if (separator(*arg))
    {
        n = 0;
        out[0] = 0;
        while (separator(*arg))
            arg++;
    }
    while (*arg)
    {
        const char *p = arg;
        while (*arg && !separator(*arg))
            arg++;
        u32 len = (u32)(arg - p);
        while (separator(*arg))
            arg++;
        if (len == 1 && p[0] == '.')
            continue;
        if (len == 2 && p[0] == '.' && p[1] == '.')
        {
            n = n >= 12 ? n - 12 : 0;
            out[n] = 0;
            continue;
        }
        if (n + 12 >= CON_PATH)
            return -1;
        char name[11];
        for (u32 i = 0; i < 11; i++)
            name[i] = ' ';
        u32 base = 0, ext = 0;
        int dot = 0;
        for (u32 i = 0; i < len; i++)
        {
            char c = upper(p[i]);
            if (c == '.' && !dot)
            {
                dot = 1;
                continue;
            }
            if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' ||
                  c == '$' || c == '~'))
                return -1;
            if (dot)
            {
                if (ext == 3)
                    return -1;
                name[8 + ext++] = c;
            }
            else
            {
                if (base == 8)
                    return -1;
                name[base++] = c;
            }
        }
        if (!base)
            return -1;
        if (n)
            out[n++] = '/';
        bytes(out + n, name, 11);
        n += 11;
        out[n] = 0;
    }
    return 0;
}
static int disk_path(con_state *s, fat32 *fs, const char *arg, char *p)
{
    if (!fs)
    {
        line(s, "C: drive not available");
        return -1;
    }
    if (resolve(s, arg, p))
    {
        line(s, "Invalid C: path (8.3 names)");
        return -1;
    }
    return 0;
}
static void dir(con_state *s, fat32 *fs, const char *arg)
{
    char p[CON_PATH], name[12], full[CON_PATH + 12], b[64];
    u32 cur = 0, count = 0;
    u8 a;
    int r;
    if (disk_path(s, fs, arg, p))
        return;
    while ((r = fat_enum(fs, p, &cur, name, &a)) > 0)
    {
        char *q = shortname(b, name);
        while (q < b + 16)
            *q++ = ' ';
        if (a & 16)
            copystr(q, "<DIR>");
        else
        {
            fatfile f;
            u32 n = length(p);
            bytes(full, p, n);
            if (n)
                full[n++] = '/';
            bytes(full + n, name, 12);
            if (fat_open(fs, full, &f))
            {
                line(s, "File read error");
                return;
            }
            decimal(q, f.size);
        }
        line(s, b);
        if (++count == 4096)
        {
            line(s, "Directory listing limited to 4096 entries");
            return;
        }
    }
    if (r < 0)
    {
        line(s, "Directory not found or read error");
        return;
    }
    decimal(b, count);
    copystr(b + length(b), " entries");
    line(s, b);
}
static void cd(con_state *s, fat32 *fs, const char *arg)
{
    char p[CON_PATH], name[12];
    u32 cur = 0;
    u8 a;
    if (!*arg)
    {
        char b[CON_PATH + 4];
        char *q = prompt(s, b);
        q[-1] = 0;
        line(s, b);
        return;
    }
    if (disk_path(s, fs, arg, p))
        return;
    if (fat_enum(fs, p, &cur, name, &a) < 0)
    {
        line(s, "Directory not found");
        return;
    }
    copystr(s->path, p);
}
static void type(con_state *s, fat32 *fs, const char *arg)
{
    char p[CON_PATH], b[CON_LINE];
    u8 block[512];
    fatfile f;
    u32 n = 0, got, total = 0;
    if (!*arg)
    {
        line(s, "Usage: TYPE filename");
        return;
    }
    if (disk_path(s, fs, arg, p))
        return;
    if (fat_open(fs, p, &f))
    {
        line(s, "File not found");
        return;
    }
    while (total < 16384 && f.pos < f.size)
    {
        u32 want = 16384 - total;
        if (want > 512)
            want = 512;
        if (fat_read(&f, block, want, &got) || !got)
        {
            line(s, "Read error");
            return;
        }
        total += got;
        for (u32 i = 0; i < got; i++)
        {
            u8 c = block[i];
            if (c == 13)
                continue;
            if (c == 10)
            {
                push(s, b, n);
                n = 0;
                continue;
            }
            b[n++] = (c == 9) ? ' ' : (printable(c) ? (char)c : '.');
            if (n == CON_LINE - 1)
            {
                push(s, b, n);
                n = 0;
            }
        }
    }
    if (n)
        push(s, b, n);
    if (f.pos < f.size)
        line(s, "TYPE output limited to 16 KiB");
}
static u32 rtcnum(u8 v, u8 status)
{
    return status & 4 ? v : (u32)(v >> 4) * 10 + (v & 15);
}
static void two(char *p, u32 n)
{
    p[0] = (char)('0' + n / 10 % 10);
    p[1] = (char)('0' + n % 10);
}
static void clockline(con_state *s, const u8 *r, int date)
{
    char b[16];
    if (!r)
    {
        line(s, "RTC not available");
        return;
    }
    if (date)
    {
        two(b, rtcnum(r[3], r[6]));
        b[2] = '.';
        two(b + 3, rtcnum(r[4], r[6]));
        b[5] = '.';
        two(b + 6, rtcnum(r[5], r[6]));
        b[8] = 0;
    }
    else
    {
        u32 h = rtcnum(r[2] & 127, r[6]);
        if (!(r[6] & 2))
            h = h % 12 + ((r[2] & 128) ? 12 : 0);
        two(b, h);
        b[2] = ':';
        two(b + 3, rtcnum(r[1], r[6]));
        b[5] = ':';
        two(b + 6, rtcnum(r[0], r[6]));
        b[8] = 0;
    }
    line(s, b);
}
static int same(const char *a, const char *b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}
static void remember(con_state *s)
{
    const char *p = s->input;
    while (*p == ' ')
        p++;
    if (!*p)
        return;
    if (s->cmd_count &&
        same(s->commands[(s->cmd_start + s->cmd_count - 1) % CON_COMMANDS], s->input))
        return;
    u32 i = (s->cmd_start + s->cmd_count) % CON_COMMANDS;
    if (s->cmd_count == CON_COMMANDS)
    {
        i = s->cmd_start;
        s->cmd_start = (s->cmd_start + 1) % CON_COMMANDS;
    }
    else
        s->cmd_count++;
    copystr(s->commands[i], s->input);
}
static void recall(con_state *s, int up)
{
    if (!s->cmd_count)
        return;
    if (up)
    {
        if (s->cmd_nav == s->cmd_count)
            copystr(s->draft, s->input);
        if (s->cmd_nav)
            s->cmd_nav--;
    }
    else
    {
        if (s->cmd_nav < s->cmd_count)
            s->cmd_nav++;
        else
            return;
    }
    copystr(s->input, s->cmd_nav == s->cmd_count
                          ? s->draft
                          : s->commands[(s->cmd_start + s->cmd_nav) % CON_COMMANDS]);
    s->edit = s->input_len = length(s->input);
}
static void insert(con_state *s, char ch)
{
    if (s->input_len >= CON_LINE - 1)
        return;
    for (u32 i = s->input_len + 1; i > s->edit; i--)
        s->input[i] = s->input[i - 1];
    s->input[s->edit++] = ch;
    s->input_len++;
}
static void erase(con_state *s)
{
    if (s->edit >= s->input_len)
        return;
    for (u32 i = s->edit; i < s->input_len; i++)
        s->input[i] = s->input[i + 1];
    s->input_len--;
}
void con_init(con_state *s)
{
    u8 *p = (u8 *)s;
    for (u32 i = 0; i < sizeof *s; i++)
        p[i] = 0;
    line(s, "ReactOS DE 2026 - Command Prompt");
    line(s, "Type HELP for commands.");
    line(s, "");
}
int con_key(con_state *s, u32 key, const u8 *r, fat32 *fs)
{
#ifdef REDE_NETWORK30
    if (s->job.phase)
    {
        if (key == 3)
        {
            con_net_cancel(s, native_net_state());
            con_output(s, "^C");
        }
        return 0;
    }
#endif
    s->sel_active = 0;
    if (key == 0x107u)
    {
        line(s, "Program not found in WIN32/APPS catalog");
        s->scroll = 0;
        return 0;
    }
    if (key == CON_KEY_UP || key == CON_KEY_DOWN)
        recall(s, key == CON_KEY_UP);
    else if (key == CON_KEY_LEFT)
    {
        if (s->edit)
            s->edit--;
    }
    else if (key == CON_KEY_RIGHT)
    {
        if (s->edit < s->input_len)
            s->edit++;
    }
    else if (key == CON_KEY_HOME)
        s->edit = 0;
    else if (key == CON_KEY_END)
        s->edit = s->input_len;
    else if (key == CON_KEY_DELETE)
        erase(s);
    else if (key == 8)
    {
        if (s->edit)
        {
            s->edit--;
            erase(s);
        }
    }
    else if (key == 27)
    {
        s->edit = s->input_len = 0;
        s->input[0] = 0;
        s->cmd_nav = s->cmd_count;
        s->draft[0] = 0;
    }
    else if (printable(key))
        insert(s, (char)key);
    else if (key == 13)
    {
        char b[CON_PATH + CON_LINE + 4], cmd[CON_LINE];
        char *p = prompt(s, b);
        copystr(p, s->input);
        line(s, b);
        copystr(cmd, s->input);
        remember(s);
        s->cmd_nav = s->cmd_count;
        s->draft[0] = 0;
        s->edit = s->input_len = 0;
        s->input[0] = 0;
        s->scroll = 0;
        char *c = cmd;
        while (*c == ' ')
            c++;
        char *arg = c;
        while (*arg && *arg != ' ')
            arg++;
        if (*arg)
            *arg++ = 0;
        while (*arg == ' ')
            arg++;
        if (!*c)
            return 0;
#ifdef REDE_GUI_CONSOLE160
        if(gui_nc296(s,c,arg))return 0;
        if(eq(c,"DOS21")){
            unsigned env=dos21_environment287();
            if(!env){line(s,"INT 21h service unavailable.");return 0;}
            line(s,env==DOS21_GUI287?"ReactOS DE / INT 21h resident / WIN32":"ReactOS DE / INT 21h resident");
            if(dos21_command288(arg,s,dos21_gui_line288,0))return 0;
            if(*arg){unsigned sub=dos21_probe287(arg);line(s,sub==DOS21_WIN32_PE287?"PE32: WIN32 graphical application":sub==DOS21_DOS32_PE287?"PE32: DOS32/console application":"PE32: not found or unsupported");}
            return 0;
        }
        if (eq(c, "DBRUN") || eq(c, "DBRUN.EXE"))
            return gui_dbrun268(s, arg);
        if (gui_command164(s, fs, c, arg))
            return 0;
#endif
        if (eq(c, "echo"))
            line(s, arg);
        else if (eq(c, "dir"))
            dir(s, fs, arg);
        else if (eq(c, "cd"))
            cd(s, fs, arg);
        else if (eq(c, "type"))
            type(s, fs, arg);
        else if (eq(c, "date"))
            clockline(s, r, 1);
        else if (eq(c, "time"))
            clockline(s, r, 0);
        else if (eq(c, "cls"))
            s->start = s->count = 0;
        else if (eq(c, "help"))
        {
            line(s, "DATE TIME DIR [path] CD [path] TYPE file");
#ifdef REDE_GUI_CONSOLE160
            line(s, "DIR [path]\\*.TXT or DIR FILE?.TXT (C: and D:)");
            line(s, "DBRUN file.pro | DBRUN file.wfo");
            line(s, "NC32 - dual pane file browser / hex viewer");
            line(s, "DOS21 [EXE] | RUN EXE | CALL [n] | UNLOAD pid");
            line(s, "MD/MKDIR folder | DEL/DELETE/RM file");
            line(s, "COPY source target | MOVE source target");
            line(s, "DISKINFO C: | CHKDSK C: (read-only)");
            line(s, "FORMAT C: (destructive; confirmation required)");
#endif
            line(s, "ECHO text CLS VER HELP EXIT EDIT SETTINGS");
            line(s, "PING [IPv4|host] IPCONFIG [/all]");
#ifdef REDE_GUI_CONSOLE160
            line(s, "WIN32/NET: NETSTAT | NETDUMP | TELNET | FTPSRV");
            line(s, "ROUTE PRINT | ARP -a | TRACERT [-d] host");
            line(s, "NSLOOKUP [/debug] [/tcp] host [server]");
            line(s, "FTP host [port] | FTP commands: user pwd cd ls get put quit");
#endif
            line(s, "Up/Down: command history; PgUp/PgDn: scrollback");
            line(s, "Drag to select; right click Copy/Paste; Ctrl+C/V");
        }
        else if (eq(c, "ver"))
            line(s, "ReactOS DE Stage 30 Fix 7");
        else if (eq(c, "exit"))
            return 1;
#if !defined(REDE_GRAPH160) && !defined(REDE_GUI_CONSOLE160)
        else if (eq(c, "edit") || eq(c, "edit.exe"))
        {
            if (*arg)
                line(s, "Usage: EDIT");
            else
                return 2;
        }
        else if (eq(c, "settings") || eq(c, "settings.exe"))
        {
            if (*arg)
                line(s, "Usage: SETTINGS");
            else
                return 3;
        }
        else if (eq(c, "help.exe"))
        {
            if (*arg)
                line(s, "Usage: HELP.EXE");
            else
                return 4;
        }
#endif
#ifdef REDE_NETWORK30
#ifdef REDE_PING_PE
        else if (eq(c, "ping") || eq(c, "ping.exe") || eq(c, "C:\\PING.EXE"))
            con_ping_exe(s, fs, arg);
#endif
        else if (con_net_command(s, native_net_state(), c, arg))
        {
        }
#endif
        else
        {
#ifdef REDE_GUI_CONSOLE160
            {
                int net = net_command169(c);
                if (net)
                {
                    copystr(s->draft, arg);
                    return net;
                }
            }
            if(!*arg&&dos21_environment287()==DOS21_GUI287){
                char full[CON_PATH+16],local[256];
                prompt(s,full);
                if(dos21_local_path289(local,sizeof local,full,c)&&dos21_catalog288(local)){
                    dos21_run_report288(local,s,dos21_gui_line288);return 0;
                }
                if(dos21_catalog288(c)){dos21_run_report288(c,s,dos21_gui_line288);return 0;}
            }
            if (length(c) < 64)
            {
                unsigned sub=dos21_environment287()==DOS21_GUI287?dos21_probe287(c):0;
                if(!*arg || sub==DOS21_DOS32_PE287){
                    copystr(s->draft, c);
                    return 5; /* WDM launches WIN32 or displays DOS32 MessageBox */
                }
            }
#elif defined(REDE_GRAPH160)
            /* draft is owned by the kernel console and is valid until the next key.
  * Only native i386 builds return a pointer to the command string. */
            if (!*arg)
            {
                copystr(s->draft, c);
                return (int)(uintptr_t)s->draft;
            }
#endif
            line(s, "Bad command or file name");
        }
    }
    else
        return 0;
    s->scroll = 0;
    return 0;
}
void con_scroll(con_state *s, int delta)
{
    if (delta)
        s->sel_active = 0;
    if (delta < 0)
    {
        u32 d = (u32)(-(delta + 1)) + 1;
        s->scroll = s->scroll > d ? s->scroll - d : 0;
    }
    else
    {
        u32 d = (u32)delta;
        s->scroll = d > 0xffffu - s->scroll ? 0xffffu : s->scroll + d;
    }
}
/* Reflow each stored line at current columns, plus current prompt/edit line.
   meta: distance from bottom, maximum distance, caret column, caret row. */
static u32 wraps(u32 n, u32 cols)
{
    return n ? (n + cols - 1) / cols : 1;
}
void con_view(con_state *s, u32 cols, u32 rows, char *out, u32 meta[4])
{
    if (cols < 1)
        cols = 1;
    if (cols >= CON_LINE)
        cols = CON_LINE - 1;
    if (rows < 1)
        rows = 1;
    if (rows > CON_ROWS)
        rows = CON_ROWS;
    char b[CON_PATH + CON_LINE + 4];
    char *p = b;
    if (!s->job.phase)
    {
        p = prompt(s, b);
        copystr(p, s->input);
    }
    else
        b[0] = 0;
    u32 plen = length(b), caretpos = (u32)(p - b) + s->edit, total = 0;
    for (u32 i = 0; i < s->count; i++)
        total += wraps(length(s->history[(s->start + i) % CON_HISTORY]), cols);
    u32 caret = total + caretpos / cols;
    total += plen / cols + 1;
    u32 max = total > rows ? total - rows : 0;
    if (s->scroll > max)
        s->scroll = max;
    u32 first = max - s->scroll;
    if (s->view_cols != cols || s->view_rows != rows || s->view_scroll != s->scroll)
        s->sel_active = 0;
    s->view_cols = cols;
    s->view_rows = rows;
    s->view_scroll = s->scroll;
    meta[0] = s->scroll;
    meta[1] = max;
    meta[2] = caretpos % cols;
    meta[3] =
        (!s->job.phase && caret >= first && caret - first < rows) ? caret - first : 0xffffffffu;
    for (u32 i = 0; i < rows; i++)
        out[i * CON_LINE] = 0;
    u32 pos = 0;
    for (u32 i = 0; i <= s->count; i++)
    {
        const char *t = i == s->count ? b : s->history[(s->start + i) % CON_HISTORY];
        u32 n = length(t), w = i == s->count ? plen / cols + 1 : wraps(n, cols);
        for (u32 j = 0; j < w; j++, pos++)
        {
            if (pos < first)
                continue;
            if (pos - first >= rows)
                return;
            u32 off = j * cols, k = n > off ? n - off : 0;
            if (k > cols)
                k = cols;
            char *q = out + (pos - first) * CON_LINE;
            bytes(q, t + off, k);
            q[k] = 0;
        }
    }
}

void con_select(con_state *s, u32 action, u32 col, u32 row)
{
    if (!action)
    {
        s->sel_active = 0;
        return;
    }
    if (!s->view_cols || !s->view_rows)
        return;
    if (row >= s->view_rows)
        row = s->view_rows - 1;
    if (col > s->view_cols)
        col = s->view_cols;
    u32 pos = row * s->view_cols + col;
    if (action == 1)
    {
        s->sel_a = s->sel_b = pos;
        s->sel_active = 1;
    }
    else if (action == 2 && s->sel_active)
        s->sel_b = pos;
}
int con_selection(const con_state *s, u32 row, u32 range[2])
{
    if (!s->sel_active || s->sel_a == s->sel_b || row >= s->view_rows || !s->view_cols)
        return 0;
    u32 a = s->sel_a, b = s->sel_b;
    if (a > b)
    {
        u32 t = a;
        a = b;
        b = t;
    }
    u32 start = row * s->view_cols, end = start + s->view_cols;
    if (a >= end || b <= start)
        return 0;
    if (a < start)
        a = start;
    if (b > end)
        b = end;
    range[0] = a - start;
    range[1] = b - a;
    return 1;
}
int con_copy(const con_state *s, const char *view, con_clipboard *clip)
{
    if (!s->sel_active || s->sel_a == s->sel_b || !view || !clip)
        return 0;
    u32 n = 0, r[2];
    int prior = 0;
    for (u32 y = 0; y < s->view_rows; y++)
        if (con_selection(s, y, r))
        {
            if (prior)
            {
                clip->text[n++] = '\r';
                clip->text[n++] = '\n';
            }
            prior = 1;
            const char *t = view + y * CON_LINE;
            u32 len = length(t), end = r[0] + r[1];
            if (end > len)
                end = len;
            for (u32 x = r[0]; x < end; x++)
                clip->text[n++] = t[x];
        }
    clip->text[n] = 0;
    clip->len = n;
    return 1;
}
int con_paste(con_state *s, const con_clipboard *clip)
{
    if (!clip || clip->len >= CON_CLIP_CAP || s->job.phase)
        return 0;
    u32 old = s->input_len;
    for (u32 i = 0; i < clip->len && s->input_len < CON_LINE - 1; i++)
    {
        char c = clip->text[i];
        if (c == '\r' || c == '\n')
        {
            if (c == '\n' && i && clip->text[i - 1] == '\r')
                continue;
            c = ' ';
        }
        if (printable((u8)c))
            insert(s, c);
    }
    s->sel_active = 0;
    s->scroll = 0;
    return (int)(s->input_len - old);
}
