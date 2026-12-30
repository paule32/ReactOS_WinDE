#include "amiga174.h"
#include "edit.h"
#include "../shell32/app.h"
#ifdef _WIN32
#include "../shell32/heap.h"
#include "../shell32/pcm.h"
#include "../shell32/transfer_client300.h"
#endif
static char image[13] = "DF0.ADF", pending[128];
static int pending_kind, mounted, active, target, gui_pending = -1;
static char drives[A177_DRIVES][13], directories[A177_DRIVES][128];
#define cwd (directories[active])
#define HISTORY179 32
static char history179[HISTORY179][A174_INPUT + 1], draft179[A174_INPUT + 1];
static int history_count179, history_pos179;
static void prompt179(amiga174 *r)
{
    r->active_drive = mounted ? active : -1;
}

static unsigned len(const char *s)
{
    unsigned n = 0;
    while (s[n])
        n++;
    return n;
}
static void cp(char *d, unsigned n, const char *s)
{
    unsigned i = 0;
    while (i + 1 < n && s[i])
    {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
static int upper(int c)
{
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}
static int eq(const char *a, const char *b)
{
    while (*a && upper(*a) == upper(*b))
    {
        a++;
        b++;
    }
    return !*a && !*b;
}
static void append(amiga174 *r, const char *s)
{
    do
    {
        if (r->count == A174_ROWS)
        {
            for (int i = 1; i < A174_ROWS; i++)
                cp(r->lines[i - 1], A174_COLS + 1, r->lines[i]);
            r->count--;
        }
        char *d = r->lines[r->count++];
        unsigned i = 0;
        while (*s && *s != '\n' && i < A174_COLS)
            d[i++] = *s++;
        d[i] = 0;
        if (*s == '\n')
            s++;
    } while (*s);
}
static int cat(char *d, unsigned n, const char *s)
{
    unsigned a = len(d), b = len(s);
    if (a + b >= n)
        return 0;
    cp(d + a, n - a, s);
    return 1;
}
static int drive_arg(const char *s);
static int path(char *d, const char *s, int drive)
{
    d[0] = 0;
    if (drive_arg(s)>=0)
        s += 4;
    else if (*s != '/')
        cp(d, 128, directories[drive]);
    while (*s == '/')
        s++;
    while (*s)
    {
        char part[31];
        unsigned n = 0;
        while (*s && *s != '/')
        {
            if (n == 30 || *s == ':')
                return 0;
            part[n++] = *s++;
        }
        part[n] = 0;
        while (*s == '/')
            s++;
        if (eq(part, "."))
            continue;
        if (eq(part, ".."))
        {
            unsigned k = len(d);
            while (k && d[k - 1] != '/')
                k--;
            if (k)
                k--;
            d[k] = 0;
            continue;
        }
        if (*d && !cat(d, 128, "/"))
            return 0;
        if (!cat(d, 128, part))
            return 0;
    }
    return 1;
}
static void sync_mounts(amiga174 *r)
{
    for (int i = 0; i < A177_DRIVES; i++)
        cp(r->mounts[i], 13, drives[i]);
}
static int drive_arg(const char *s)
{
    if(len(s)<4||s[2]<'0'||s[2]>'9'||s[3]!=':')return -1;
    if(upper(s[0])=='D'&&upper(s[1])=='F')return s[2]-'0';
    if(upper(s[0])=='H'&&upper(s[1])=='D')return 10+s[2]-'0';
    return -1;
}
static int prefix297(const char *s,const char *prefix){
    while(*prefix){if(!*s)return 0;int a=upper(*s++),b=upper(*prefix++);if(a=='\\')a='/';if(a!=b)return 0;}return 1;
}
static void history_save179(amiga174 *r)
{
    if (r->len)
    {
        if (history_count179 == HISTORY179)
        {
            for (int i = 1; i < HISTORY179; i++)
                cp(history179[i - 1], A174_INPUT + 1, history179[i]);
            history_count179--;
        }
        cp(history179[history_count179++], A174_INPUT + 1, r->input);
    }
    history_pos179 = history_count179;
    draft179[0] = 0;
}
static void history_move179(amiga174 *r, int up)
{
    if (up)
    {
        if (!history_pos179)
            return;
        if (history_pos179 == history_count179)
            cp(draft179, sizeof draft179, r->input);
        history_pos179--;
    }
    else
    {
        if (history_pos179 == history_count179)
            return;
        history_pos179++;
    }
    cp(r->input, sizeof r->input,
       history_pos179 == history_count179 ? draft179 : history179[history_pos179]);
    r->len = r->caret = (int)len(r->input);
}
static unsigned refresh177;
static amiga_entry177 old_items177[A177_ENTRIES];
static int old_count177;
static int overlaps177(const amiga_entry177 *a, int x, int y, int w)
{
    return x < a->x + amiga_entry_width177(a) && x + w > a->x && y < a->y + 64 && y + 64 > a->y;
}
static void place177(amiga_drawer177 *d, amiga_entry177 *e, int j)
{
    for (int k = 0; k < old_count177; k++)
        if (eq(old_items177[k].name, e->name))
        {
            e->x = old_items177[k].x;
            e->y = old_items177[k].y;
            return;
        }
    int width = amiga_entry_width177(e);
    for (int cell = 0; cell < 3 * A177_ENTRIES; cell++)
    {
        int x = 24 + (cell % 3) * 112, y = 27 + (cell / 3) * 68, used = 0;
        for (int k = 0; k < old_count177; k++)
            if (overlaps177(&old_items177[k], x, y, width))
                used = 1;
        for (int k = 0; k < j; k++)
            if (overlaps177(&d->item[k], x, y, width))
                used = 1;
        if (!used)
        {
            e->x = (short)x;
            e->y = (short)y;
            return;
        }
    }
    e->x = 24;
    e->y = 27 + 3 * A177_ENTRIES * 68;
}
static void refresh_drives177(amiga174 *r, int a, int b)
{
    for (int i = 0; i < A174_WINDOWS; i++)
        if (r->wm.win[i].open && r->wm.win[i].kind == A177_DRAWER &&
            (r->drawers[i].drive == a || r->drawers[i].drive == b))
            refresh177 |= 1u << i;
}
static void gui_command(amiga174 *r);
static void next_refresh177(amiga174 *r)
{
    gui_pending = -1;
    r->gui_action = 0;
    r->gui_slot = -1;
    for (int i = 0; i < A174_WINDOWS; i++)
        if (refresh177 & (1u << i))
        {
            refresh177 &= ~(1u << i);
            if (!r->wm.win[i].open || !drives[r->drawers[i].drive][0])
                continue;
            r->gui_slot = i;
            r->gui_action = 1;
            gui_command(r);
            return;
        }
}
static void gui_command(amiga174 *r)
{
    int i = r->gui_slot;
    if (!r->gui_action || i < 0 || i >= A174_WINDOWS)
        return;
    amiga_drawer177 *d = &r->drawers[i];
    if (d->drive < 0 || d->drive >= A177_DRIVES || !drives[d->drive][0])
        return;
    gui_pending = i;
    int ok = 1;
    if (r->gui_action == 3)
    {
        int a = r->transfer_drive, b = r->transfer_dest_drive, j = r->transfer_index;
        if (a < 0 || a >= A177_DRIVES || b < 0 || b >= A177_DRIVES || !drives[a][0] ||
            !drives[b][0] || j < 0 || j >= r->transfer_count || j >= A177_ENTRIES)
        {
            ok = 0;
            goto bad;
        }
        char path[128];
        cp(path, sizeof path, r->transfer_parent);
        if (*path)
            ok = cat(path, sizeof path, "/");
        ok = ok && cat(path, sizeof path, r->transfer_names[j]);
        cp(r->program, sizeof r->program, "FILEOP.EXE");
        cp(r->argument, sizeof r->argument, drives[a]);
        ok = ok &&
             cat(r->argument, sizeof r->argument,
                 r->transfer_mode == 2   ? "|D"
                 : r->transfer_mode == 1 ? "|M"
                                         : "|C") &&
             cat(r->argument, sizeof r->argument, path);
        if (r->transfer_mode != 2)
            ok = ok && cat(r->argument, sizeof r->argument, "\x1f") &&
                 cat(r->argument, sizeof r->argument, drives[b]) &&
                 cat(r->argument, sizeof r->argument, "\x1f") &&
                 cat(r->argument, sizeof r->argument, r->transfer_dest);
    }
    else
    {
        cp(r->argument, sizeof r->argument, drives[d->drive]);
        cat(r->argument, sizeof r->argument, "|");
        if (r->gui_action == 2)
        {
            char path[128];
            cp(path, sizeof path, d->path);
            if (*path)
                ok = cat(path, sizeof path, "/");
            ok = ok && cat(path, sizeof path, r->folder);
            cp(r->program, sizeof r->program, "MKDIR.EXE");
            ok = ok && cat(r->argument, sizeof r->argument, path);
        }
        else
        {
            cp(r->program, sizeof r->program, "DIR.EXE");
            cat(r->argument, sizeof r->argument, ":GUI/");
            cat(r->argument, sizeof r->argument, d->path);
            old_count177 = d->count;
            for (int j = 0; j < d->count; j++)
                old_items177[j] = d->item[j];
            d->count = 0;
            d->overflow = 0;
            r->marks[i] = 0;
        }
    }
bad:
    if (!ok)
    {
        r->program[0] = 0;
        cp(r->notice, sizeof r->notice, "Invalid selection or path too long");
        next_refresh177(r);
    }
}
static void gui_result(amiga174 *r)
{
    int i = gui_pending;
    amiga_drawer177 *d = &r->drawers[i];
    r->program[0] = 0;
    r->wm.dirty = 1;
    if (r->gui_action == 3)
    {
        cp(r->notice, sizeof r->notice, r->output);
        refresh_drives177(r, r->transfer_drive, r->transfer_dest_drive);
        if (r->success == 1 && ++r->transfer_index < r->transfer_count)
        {
            gui_command(r);
            return;
        }
        next_refresh177(r);
        if (!r->program[0])
            AmigaWindowEvent174(r);
        return;
    }
    if (r->gui_action == 2)
    {
        cp(r->notice, sizeof r->notice, r->output);
        if (r->success == 1)
            refresh_drives177(r, d->drive, d->drive);
        next_refresh177(r);
        if (!r->program[0])
            AmigaWindowEvent174(r);
        return;
    }
    if (r->success)
    {
        const char *p = r->output;
        while (*p)
        {
            int kind = *p++;
            if (kind == 'S')
            {
                unsigned a = 0, b = 0;
                while (*p >= '0' && *p <= '9')
                    a = a * 10 + (unsigned)(*p++ - '0');
                if (*p == '/')
                    p++;
                while (*p >= '0' && *p <= '9')
                    b = b * 10 + (unsigned)(*p++ - '0');
                d->free_blocks = a;
                d->total_blocks = b;
                for (int z = 0; z < A174_WINDOWS; z++)
                    if (r->wm.win[z].open && r->wm.win[z].kind == A177_DRAWER &&
                        r->drawers[z].drive == d->drive)
                    {
                        r->drawers[z].free_blocks = a;
                        r->drawers[z].total_blocks = b;
                    }
                while (*p && *p != '\n')
                    p++;
                if (*p)
                    p++;
                continue;
            }
            int dir = kind == 'D';
            char name[31];
            unsigned n = 0;
            while (*p && *p != '\n')
            {
                if (n < 30)
                    name[n++] = *p;
                p++;
            }
            if (*p)
                p++;
            name[n] = 0;
            if (!n)
                continue;
            if (d->count == A177_ENTRIES)
            {
                d->overflow = 1;
                continue;
            }
            int j = d->count++;
            amiga_entry177 *e = &d->item[j];
            cp(e->name, sizeof e->name, name);
            e->dir = dir;
            place177(d, e, j);
        }
    }
    else
    {
        cp(r->notice, sizeof r->notice, r->output);
        d->count = 0;
    }
    if (r->success != 2)
    {
        next_refresh177(r);
        if (!r->program[0])
            AmigaWindowEvent174(r);
    }
}
/* Accept a bare command, SYS:NET/name or /AMIGA/NET/name. Only a
 * canonical program name crosses the boundary to the supervisor. */
static const char *network_name232(const char *s)
{
    static const char *const names[] = {"PING.EXE","IPCONFIG.EXE","NETSTAT.EXE",
        "TELNET.EXE","FTP.EXE","FTPSRV.EXE","TRACERT.EXE","ARP.EXE","ROUTE.EXE",
        "NSLOOKUP.EXE","NETDUMP.EXE"};
    const char *p = *s == '/' ? "/AMIGA/NET/" : "NET/";
    const char *t = s;
    while (*p && upper(*t) == *p)
        p++, t++;
    if (!*p)
        s = t;
    for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
    {
        unsigned j = 0;
        while (s[j] && upper(s[j]) == names[i][j])
            j++;
        if (!s[j] && names[i][j] == '.')
            return names[i];
    }
    return 0;
}
static char secret232[A174_INPUT + 1];
static void clear_secret232(void)
{
    volatile char *p = secret232;
    for (unsigned i = 0; i < sizeof secret232; i++)
        p[i] = 0;
}
static void network_key232(amiga174 *r)
{
    unsigned a = r->ascii, scan = r->scan & 255;
    int secret = r->net_status232 == APP70_SECRET;
    if (a == 3 || a == 27 || scan == 1)
        cp(r->program, sizeof r->program, "NETSTOP");
    else if (r->net_status232 == APP70_RUNNING)
        return;
    else if (a == 13 || scan == 0x1c)
    {
        cp(r->argument, sizeof r->argument, secret ? secret232 : r->input);
        cp(r->program, sizeof r->program, "NETINPUT");
    }
    else
    {
        if ((a == 8 || scan == 14) && r->len)
        {
            r->input[--r->len] = 0;
            secret232[r->len] = 0;
        }
        else if (a >= 32 && a <= 255 && r->len < A174_INPUT)
        {
            if (secret) secret232[r->len] = (char)a;
            r->input[r->len++] = secret ? '*' : (char)a;
            r->input[r->len] = 0;
        }
        r->caret = r->len;
        return;
    }
    clear_secret232();
    r->input[0] = 0;
    r->len = r->caret = 0;
}
#ifdef REDE_FTP233
#include "../netapps/ftp_editor233.h"
#endif

#ifndef _WIN32
/* The host fixtures run the same editor without the guest clipboard syscall. */
static char host_clipboard[A174_INPUT];
static unsigned host_clipboard_size;
static unsigned RedeClipboardSize(void) { return host_clipboard_size; }
static int RedeClipboardSet(const void *src, unsigned size)
{
    if (size > sizeof host_clipboard) return 0;
    for (unsigned i = 0; i < size; ++i) host_clipboard[i] = ((const char *)src)[i];
    host_clipboard_size = size;
    return 1;
}
static int RedeClipboardGet(void *dst, unsigned size)
{
    if (size != host_clipboard_size) return 0;
    for (unsigned i = 0; i < size; ++i) ((char *)dst)[i] = host_clipboard[i];
    return 1;
}
#endif

enum { EDIT_COMMAND_LINE, EDIT_FOLDER_NAME, EDIT_FTP_FIELD };
typedef struct
{
    char *text;
    int *caret, *anchor;
    int length, limit, kind, secret;
} amiga_edit_target;

static amiga_edit_target current_edit(amiga174 *r)
{
    if (r->dialog == 1)
        return (amiga_edit_target){r->folder, &r->dialog_caret, &r->dialog_anchor,
                                   r->dialog_len, 30, EDIT_FOLDER_NAME, 0};
    if (r->dialog) return (amiga_edit_target){0};
#ifdef REDE_FTP233
    if (r->ftp_open233 && r->ftp_slot233 == r->wm.front && rows233())
    {
        char *field = field233(ftp233.row);
        if (field) return (amiga_edit_target){field, &ftp233.pos, &ftp233.anchor,
                                            (int)len(field), edit_capacity233(), EDIT_FTP_FIELD,
                                            ftp233.page == 2 && ftp233.row == 3};
    }
#endif
    if (r->wm.shell_slot >= 0 && r->wm.front == r->wm.shell_slot && !r->net_status232)
        return (amiga_edit_target){r->input, &r->caret, &r->shell_anchor,
                                   r->len, A174_INPUT, EDIT_COMMAND_LINE, 0};
    return (amiga_edit_target){0};
}

static int paste_edit(amiga_edit_target *edit, int room)
{
    unsigned size = RedeClipboardSize();
    char local[A174_INPUT], *data = local;
    if (room <= 0 || !size || size > 65536) return 0;
    if (size > sizeof local)
    {
#ifdef _WIN32
        data = VirtualAlloc(0, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!data) return 0;
#else
        return 0;
#endif
    }
    int count = 0;
    if (RedeClipboardGet(data, size))
    {
        while (count < room && (unsigned)count < size)
        {
            unsigned char ch = data[count];
            if (ch < 32 || ch == 127) break;
            if (edit->kind == EDIT_FOLDER_NAME && (ch >= 127 || ch == '/' || ch == ':')) break;
#ifdef REDE_FTP233
            if (edit->kind == EDIT_FTP_FIELD && ch > 126 && !umlaut122(ch)) break;
#endif
            ++count;
        }
        if (count)
        {
            int n = amiga_edit_erase(edit->text, edit->length, edit->caret, edit->anchor);
            int at = *edit->caret;
            for (int i = n; i >= at; --i) edit->text[i + count] = edit->text[i];
            for (int i = 0; i < count; ++i) edit->text[at + i] = data[i];
            *edit->caret = *edit->anchor = at + count;
            edit->length = n + count;
        }
    }
#ifdef _WIN32
    if (data != local) VirtualFree(data, 0, MEM_RELEASE);
#endif
    return count != 0;
}

static void clipboard_edit(amiga174 *r, unsigned command)
{
    amiga_edit_target edit = current_edit(r);
    if (!edit.text) return;
    int a = amiga_edit_position(*edit.anchor, edit.length);
    int b = amiga_edit_position(*edit.caret, edit.length);
    int start = a < b ? a : b, end = a > b ? a : b;
    if (command == AMIGA_EDIT_PASTE)
    {
        *edit.anchor = a;
        *edit.caret = b;
        if (!paste_edit(&edit, edit.limit - edit.length + end - start)) return;
    }
    else
    {
        if (edit.secret || start == end || !RedeClipboardSet(edit.text + start, end - start) ||
            command == AMIGA_EDIT_COPY) return;
        *edit.anchor = a;
        *edit.caret = b;
        edit.length = amiga_edit_erase(edit.text, edit.length, edit.caret, edit.anchor);
    }
    if (edit.kind == EDIT_COMMAND_LINE)
    {
        r->len = edit.length;
        /* Reflow the shell and keep its new caret in view for both entry paths. */
        unsigned op = r->op;
        r->op = A174_RESULT;
        AmigaWindowEvent174(r);
        r->op = op;
    }
    else if (edit.kind == EDIT_FOLDER_NAME)
    {
        r->dialog_len = edit.length;
        if (!r->wm.dirty) r->wm.dirty = A174_DIRTY_FOLDER_EDIT;
    }
#ifdef REDE_FTP233
    else
    {
        edited233(edit.text);
        project233(r->ftp_lines233, r->ftp_status233);
        if (!r->wm.dirty)
        {
            r->wm.dirty = A182_DIRTY_CONTENT;
            r->wm.dirty_slot = r->ftp_slot233;
        }
    }
#endif
}

#ifdef REDE_FTP233
static int ftp_mouse_position(int x, unsigned row)
{
    int column = (x - 139) / 7;
    if (row != ftp233.row) return column;
    int at = edit_origin233() + column;
    return at > ftp233.pos ? at - 1 : at; /* Skip the projected caret glyph. */
}
static void ftp_dialog233(amiga174 *r, unsigned action, unsigned key, unsigned scan)
{
    const char *done = 0;
    r->ftp_action233 = 0;
    if (!r->wm.dirty || action == A233_FTP_OPEN || action == A233_FTP_DISMISS)
    {
        r->wm.dirty = 1;
        r->wm.dirty_slot = -1;
    }
    if (action == A233_FTP_OPEN)
    {
        if (!open233()) done = FTP233_ERROR;
    }
    else if (action == A233_FTP_DISMISS)
        done = event233(5, 0, 0, 0);
    else if (action && r->ftp_slot233 >= 0)
    {
        const amiga_window174 *v = &r->wm.win[r->ftp_slot233];
        int x = r->wm.mx - v->x, y = r->wm.my - v->y - (r->wm.screen_top - 36);
        unsigned button = x >= 392 && x < v->w - 5 && y >= 94 && y < 214 ?
                          hit233(391, y) : hit233(x, y);
        unsigned row = button - 20;
        if (action == A233_FTP_DRAG)
        {
            const char *field = rows233() ? field233(ftp233.row) : 0;
            if (field)
                ftp233.pos = amiga_edit_position(ftp_mouse_position(x, ftp233.row), len70(field));
        }
        else if (row < rows233() && field233(row))
        {
            if (action != A233_FTP_CONTEXT || row != ftp233.row || ftp233.anchor == ftp233.pos)
            {
                int pos = ftp_mouse_position(x, row);
                focus233(ftp233.page, row, "");
                const char *field = field233(row);
                amiga_edit_click(field, len70(field), pos, r->ftp_double_click,
                                 &ftp233.pos, &ftp233.anchor);
            }
        }
        else if (button && action == A233_FTP_CLICK)
            done = event233(button, 0, 0, 0);
    }
    else done = event233(0, key, scan, r->flags & 8);
    r->ftp_open233 = !done;
    if (!done) project233(r->ftp_lines233, r->ftp_status233);
    else
    {
        wipe70(r->ftp_lines233, sizeof r->ftp_lines233);
        wipe70(r->ftp_status233, sizeof r->ftp_status233);
        cp(r->notice, sizeof r->notice, done);
        if (r->ftp_slot233 >= 0)
        {
            unsigned op = r->op;
            r->op = A233_FTP_CLOSE;
            AmigaWindowEvent174(r);
            r->op = op;
            r->ftp_action233 = 0;
        }
    }
}
#endif
int amiga_entry(amiga174 *r)
{
#ifdef _WIN32
    if(r->op==A300_TRANSFER_REFRESH){
        r->wm.dirty=1;
        for(int i=0;i<A174_WINDOWS;i++)if(r->wm.win[i].open&&r->wm.win[i].kind==A177_DRAWER)refresh177|=1u<<i;
        if(refresh177)next_refresh177(r);
        return 0;
    }
#endif
    if (r->op == A174_GEOMETRY)
    {
        AmigaGeometry174(r);
        return 0;
    }
    if (r->op == A174_WM_INIT || r->op == A174_MOUSE)
    {
        if (r->op == A174_WM_INIT)
        {
#ifdef REDE_FTP233
            r->ftp_open233 = 0;
            wipe70(&ftp233, sizeof ftp233);
#endif
            r->net_status232 = r->net_background232 = r->net_result232 = 0;
            clear_secret232();
            mounted = 0;
            pending_kind = 0;
            active = 0;
            history_count179 = history_pos179 = 0;
            draft179[0] = 0;
            r->format_progress = 0;
            r->transfer_progress298=0;
            gui_pending = -1;
            refresh177 = 0;
            for (int i = 0; i < A177_DRIVES; i++)
            {
                drives[i][0] = 0;
                directories[i][0] = 0;
            }
        }
        sync_mounts(r);
        prompt179(r);
        unsigned menu_was_open = r->edit_menu_open;
        AmigaWindowEvent174(r);
#ifdef REDE_FTP233
        if (r->ftp_action233)
            ftp_dialog233(r, r->ftp_action233, 0, 0);
#endif
        if (r->edit_menu_open && !menu_was_open)
        {
            amiga_edit_target edit = current_edit(r);
            r->edit_menu_enabled = edit.text && RedeClipboardSize() ? 4u : 0u;
            if (edit.text && !edit.secret && *edit.caret != *edit.anchor)
                r->edit_menu_enabled |= 3u;
        }
        if (r->edit_command) clipboard_edit(r, r->edit_command);
        if (r->wm.shell_slot < 0 && r->net_status232)
        {
            clear_secret232();
            r->len = r->caret = r->shell_anchor = 0;
            r->input[0] = 0;
        }
        if (r->wm.shell_opened)
        {
            pending_kind = 0;
            r->caret = r->shell_anchor = 0;
        }
        r->program[0] = 0;
        gui_command(r);
        return 0;
    }
    r->program[0] = 0;
    r->close = 0;
    if (r->op == A174_INIT)
    {
        r->count = r->len = r->caret = 0;
        r->input[0] = 0;
        pending_kind = 0;
        return 0;
    }
    if (r->op == A174_RESULT)
    {
        if (r->net_result232)
        {
            r->net_result232 = 0;
            if (*r->output)
            {
                unsigned n = 0;
                for (unsigned j = 0; r->output[j]; j++)
                    if (r->output[j] != 13)
                        r->output[n++] = r->output[j];
                r->output[n] = 0;
                if (n) append(r, r->output);
            }
            if (!r->net_status232)
            {
                clear_secret232();
                r->len = r->caret = 0;
                r->input[0] = 0;
            }
            AmigaWindowEvent174(r);
            return 0;
        }
        if(r->success==2&&r->output[0]=='T'&&(pending_kind==3||gui_pending>=0)){
            unsigned n=0;const char *t=r->output+1;
            while(*t>='0'&&*t<='9'&&n<=100)n=n*10+(unsigned)(*t++-'0');
            if(*t==' ')t++;
            r->transfer_progress298=1;r->format_progress=(int)(n<=100?n+1:101);
            cp(r->notice,sizeof r->notice,t);r->program[0]=0;r->wm.dirty=1;return 0;
        }
        if(r->transfer_progress298&&r->success!=2){r->transfer_progress298=0;r->format_progress=0;r->wm.dirty=1;}
        if (gui_pending >= 0)
        {
            gui_result(r);
            return 0;
        }
        if (pending_kind == 4 && r->success == 2 && r->output[0] == 'P')
        {
            unsigned n = 0;
            const char *t = r->output + 1;
            while (*t >= '0' && *t <= '9' && n <= 100)
                n = n * 10 + (unsigned)(*t++ - '0');
            r->format_progress = (int)(n <= 100 ? n + 1 : 101);
            AmigaWindowEvent174(r);
            return 0;
        }
        if (pending_kind == 4 && r->success != 2)
            r->format_progress = 0;
        if (r->output[0])
        {
            append(r, r->output);
        }
        if (r->success == 1)
        {
            if (pending_kind == 1 || pending_kind == 4)
            {
                if (target >= 0)
                {
                    if (pending_kind==4||!eq(drives[target], pending))
                        directories[target][0] = 0;
                    cp(image, sizeof image, pending);
                    cp(drives[target], 13, pending);
                    active = target;
                    mounted = 1;
                    sync_mounts(r);
                }
                else
                    append(r, "Image created; no free drive slot.");
            }
            else if (pending_kind == 2)
            {
                active = target;
                cp(cwd, sizeof cwd, pending);
                mounted = 1;
                cp(image, sizeof image, drives[active]);
            }
            else if (pending_kind == 3)
                refresh_drives177(r, target, target);
        }
        if (r->success != 2)
            pending_kind = 0;
        prompt179(r);
        AmigaWindowEvent174(r);
        if (refresh177)
            next_refresh177(r);
        return 0;
    }
    if (r->op != A174_KEY)
        return 0;
    if (r->edit_menu_open)
    {
        AmigaWindowEvent174(r);
        if (r->edit_command) clipboard_edit(r, r->edit_command);
        return 0;
    }
    unsigned command = amiga_edit_shortcut(r->scan, r->ascii, r->flags);
    if (command && current_edit(r).text)
    {
        r->wm.dirty = 0;
        r->wm.dirty_slot = -1;
        clipboard_edit(r, command);
        return 0;
    }
#ifdef REDE_FTP233
    if (r->ftp_open233 && r->ftp_slot233 == r->wm.front && !r->dialog)
    {
        if (!(r->flags & 1)) ftp_dialog233(r, 0, r->ascii, r->scan & 255);
        return 0;
    }
#endif
    if ((r->scan & 255) == 0x1d || r->dialog || r->wm.front != r->wm.shell_slot ||
        ((r->scan & 255) == 0x53 && (!r->ascii || r->ascii == 127 || (r->flags & 2)) &&
         amiga_starter_id181(r->wm.selection) && r->wm.selected_window < 0))
    {
        AmigaWindowEvent174(r);
        gui_command(r);
        return 0;
    }
    unsigned a = r->ascii;
    if ((r->flags & 1))
    {
        r->wm.dirty = 0;
        r->wm.dirty_slot = -1;
        return 0;
    }
    if (r->net_status232)
    {
        network_key232(r);
        AmigaWindowEvent174(r);
        return 0;
    }
    if (r->caret < 0 || r->caret > r->len)
        r->caret = r->len;
    if (r->shell_anchor < 0 || r->shell_anchor > r->len)
        r->shell_anchor = r->caret;
    unsigned scan = r->scan & 0xff;
    int cols = 1, slot = r->wm.shell_slot;
    if (slot >= 0 && slot < A174_WINDOWS)
    {
        cols = (r->wm.win[slot].w - 39) / 7;
        if (cols < 1)
            cols = 1;
    }
    if ((!a || (r->flags & 2)) &&
        amiga_edit_move(scan, r->flags & 8, r->len, &r->caret, &r->shell_anchor))
        goto changed;
    if (!a || (r->flags & 2) || a == 127)
        switch (scan)
        {
        case 0x48:
            if (history_pos179 == history_count179 && r->len + 8 >= cols && r->caret + 8 >= cols)
                r->caret = r->caret > cols ? r->caret - cols : 0;
            else
                history_move179(r, 1);
            r->shell_anchor = r->caret;
            goto changed;
        case 0x50:
            if (history_pos179 == history_count179 && r->len + 8 >= cols && r->caret < r->len)
                r->caret = r->caret + cols < r->len ? r->caret + cols : r->len;
            else
                history_move179(r, 0);
            r->shell_anchor = r->caret;
            goto changed;
        case 0x49:
        case 0x51:
            goto changed;
        case 0x53:
            if (r->shell_anchor == r->caret && r->caret < r->len) ++r->shell_anchor;
            r->len = amiga_edit_erase(r->input, r->len, &r->caret, &r->shell_anchor);
            goto changed;
        default:
            break;
        }
    if (a == 8 || scan == 14)
    {
        if (r->shell_anchor == r->caret && r->caret > 0) --r->shell_anchor;
        r->len = amiga_edit_erase(r->input, r->len, &r->caret, &r->shell_anchor);
        goto changed;
    }
    if (a != 13 && scan != 0x1c)
    {
        if (a >= 32 && a <= 255 && (r->len < A174_INPUT || r->shell_anchor != r->caret))
        {
            r->len = amiga_edit_erase(r->input, r->len, &r->caret, &r->shell_anchor);
            for (int i = r->len; i >= r->caret; i--)
                r->input[i + 1] = r->input[i];
            r->input[r->caret++] = (char)a;
            r->shell_anchor = r->caret;
            r->len++;
        }
        goto changed;
    }
    goto execute;
changed:
    AmigaWindowEvent174(r);
    return 0;
execute:;
    history_save179(r);
    char line[A174_INPUT + 9] = "1.SYS:> ";
    if (mounted)
    {
        const char *name=amiga_disk_name178(active);
        for(unsigned i=0;i<3;i++)line[2+i]=name[i];
    }
    cat(line, sizeof line, r->input);
    append(r, line);
    char *s = r->input;
    while (*s == ' ')
        s++;
    char *arg = s;
    while (*arg && *arg != ' ')
        arg++;
    if (*arg)
        *arg++ = 0;
    while (*arg == ' ')
        arg++;
    if (len(s) > 4 && upper(s[0]) == 'S' && upper(s[1]) == 'Y' && upper(s[2]) == 'S' && s[3] == ':')
    {
        s += 4;
        if (*s == '/')
            s++;
    }
    unsigned cmdlen = len(s);
    if (cmdlen > 4 && eq(s + cmdlen - 4, ".EXE"))
        s[cmdlen - 4] = 0;
    const char *network = network_name232(s);
    if (network)
    {
        cp(r->program, sizeof r->program, network);
        cp(r->argument, sizeof r->argument, !*arg && eq(network, "FTPSRV.EXE") ? "/config /bg" : arg);
    }
#ifdef REDE_FTP233
    else if (eq(s, "FTPSET"))
    {
        r->len = r->caret = r->shell_anchor = 0;
        r->input[0] = 0;
        r->op = A181_START;
        r->utility_key = A233_FTP_ICON;
        AmigaWindowEvent174(r);
        r->op = A174_KEY;
        if (r->ftp_action233) ftp_dialog233(r, r->ftp_action233, 0, 0);
        return 0;
    }
#endif
    else if (eq(s, "CLEAR") || eq(s, "CLS"))
        r->count = 0;
    else if (eq(s, "ECHO"))
        append(r, arg);
    else if (eq(s, "HELP"))
        append(
            r,
            "SYS:, DF0:-DF9:, HD0:-HD9:, CLOCK, CALC, PAULA [OFF], FORMAT, MOUNT, UNMOUNT, CD, MKDIR, DIR, IMPORT, EXPORT, COPY, MOVE, DELETE, ECHO, CLEAR, VERSION, EXIT\n"
            "SYS:NET/ PING IPCONFIG NETSTAT TELNET FTP FTPSRV FTPSET TRACERT ARP ROUTE NSLOOKUP NETDUMP\n"
            "TRANSFERS, PAUSE id, RESUME id, CANCEL id. Esc cancels the foreground command.");
#ifdef _WIN32
    else if(eq(s,"TRANSFERS")){
        unsigned count=0;rede_transfer300 w;char line[96];
        for(unsigned i=0;i<TM300_SLOTS;i++)if(tc_list300(&w,i)&&w.id){tc_summary300(line,96,&w);append(r,line);count++;}
        if(!count)append(r,"No transfer jobs.");
    }
    else if(eq(s,"PAUSE")||eq(s,"RESUME")||eq(s,"CANCEL")){
        unsigned id=0;const char *t=arg;
        while(*t>='0'&&*t<='9'&&id<=429496729u){unsigned digit=(unsigned)(*t++-'0');if(id==429496729u&&digit>5){id=0;break;}id=id*10+digit;}
        rede_transfer300 w;char line[96];unsigned cmd=eq(s,"PAUSE")?TM300_PAUSE:eq(s,"RESUME")?TM300_RESUME:TM300_CANCEL;
        if(!id||*t||!tc_get300(&w,id,cmd))append(r,"Invalid transfer ID or state.");else{tc_summary300(line,96,&w);append(r,line);}
    }
    else if(eq(s,"PAULA")) {
        int16_t wave[32];int ok=1;
        for(unsigned j=0;j<16;j++) wave[2*j]=wave[2*j+1]=(int16_t)((int)j*4096-32768);
        for(unsigned i=0;i<4;i++) {
            rede_pcm187 q={0};q.version=PCM187_ABI;q.op=PCM189_PAULA_SET;q.accepted=i;
            q.backend=428u+i*143u;q.errors=32;q.queued=1;
            if(!eq(arg,"OFF")) { q.frames=16;q.buffer=(uint32_t)(uintptr_t)wave; }
            if(RedePcmCall(&q)) ok=0;
        }
        append(r,ok?"Paula: four channels configured":"Paula audio unavailable");
    }
#endif
    else if (eq(s, "VERSION"))
        append(r, "ReactOS DE AmigaShell PE32 182");
    else if (eq(s, "CLOCK") || eq(s, "CALC"))
    {
        int id = eq(s, "CLOCK") ? A181_CLOCK_ICON : A181_CALC_ICON;
        prompt179(r);
        r->len = r->caret = 0;
        r->input[0] = 0;
        r->op = A181_START;
        r->utility_key = id;
        AmigaWindowEvent174(r);
        r->op = A174_KEY;
        return 0;
    }
    else if (eq(s, "SYS:") || (eq(s, "CD") && (eq(arg, "SYS:") || eq(arg, "SYS:/"))))
    {
        mounted = 0;
        append(r, "SYS:/ (read-only)");
        cp(r->program, sizeof r->program, "DIR.EXE");
        cp(r->argument, sizeof r->argument, ":SYS");
    }
    else if (eq(s, "DIR") &&
             (eq(arg, "SYS:") || eq(arg, "SYS:/") || (!mounted && (!*arg || eq(arg, "/")))))
    {
        cp(r->program, sizeof r->program, "DIR.EXE");
        cp(r->argument, sizeof r->argument, ":SYS");
    }
    else if (eq(s, "MKDIR") && (eq(arg, "SYS:") ||
                                (len(arg) >= 4 && upper(arg[0]) == 'S' && upper(arg[1]) == 'Y' &&
                                 upper(arg[2]) == 'S' && arg[3] == ':') ||
                                (!mounted && drive_arg(arg) < 0)))
    {
        append(r, "SYS: is read-only. Select a mounted DF drive.");
    }
    else if (eq(s, "EXIT"))
        r->close = 1;
    else if (eq(s, "UNMOUNT"))
    {
        int d = drive_arg(arg);
        if (d < 0)
            d = active;
        drives[d][0] = 0;
        directories[d][0] = 0;
        if (d == active)
        {
            mounted = 0;
            for (int j = 0; j < A177_DRIVES; j++)
                if (drives[j][0])
                {
                    active = j;
                    mounted = 1;
                    cp(image, sizeof image, drives[j]);
                    break;
                }
        }
        sync_mounts(r);
        append(r, "ADF unmounted.");
    }
    else if (eq(s, "FORMAT") || eq(s, "MOUNT"))
    {
        int formatting=eq(s,"FORMAT");
        char *option=arg;while(*option&&*option!=' ')option++;
        if(*option)*option++=0;
        while(*option==' ')option++;
        const char *f=*arg?arg:"DF0.ADF";char leaf[13];
        int requested=drive_arg(f);
        if(requested>=0){
            if(len(f)!=4){append(r,"Use a drive name without an internal path");goto end;}
            if(drives[requested][0])f=drives[requested];
            else{cp(leaf,sizeof leaf,requested<10?"DF0.ADF":"HD0.HDF");leaf[2]=(char)('0'+requested%10);f=leaf;}
        }else{
            /* Legacy C: spelling is only an alias for the image namespace.
             * No FAT32 root file or raw volume is selected. */
            if(upper(f[0])=='C'&&f[1]==':'){f+=2;if(*f=='/'||*f=='\\')f++;}
            if(prefix297(f,"/AMIGA/ADF/"))f+=11;
            else if(prefix297(f,"AMIGA/ADF/"))f+=10;
        }
        unsigned n=len(f);int hard=n>=4&&eq(f+n-4,".HDF");
        if(n<5||n>=sizeof image||(!hard&&!eq(f+n-4,".ADF"))||(requested>=0&&hard!=(requested>=10))){append(r,"Invalid ADF/HDF filename (8.3)");goto end;}
        for(unsigned i=0;i<n;i++)if(f[i]=='/'||f[i]=='\\'||f[i]==':'||f[i]=='|'){append(r,"Use /AMIGA/ADF/<image> only");goto end;}
        int lo=hard?10:0,hi=lo+10;target=requested;
        if(target<0)for(int i=lo;i<hi;i++)if(eq(f,drives[i])){target=i;break;}
        if(target<0)for(int i=lo;i<hi;i++)if(!drives[i][0]){target=i;break;}
        if(requested>=0)for(int i=lo;i<hi;i++)if(i!=requested&&eq(f,drives[i])){append(r,"Image already mounted on another drive");goto end;}
        if(target<0&&!formatting){append(r,"All drive slots of this type are already mounted.");goto end;}
        if(!formatting&&*option){append(r,"Usage: MOUNT image or drive:");goto end;}
        cp(pending,sizeof pending,f);pending_kind=formatting?4:1;
        cp(r->program,sizeof r->program,formatting?"FORMAT.EXE":"MOUNT.EXE");
        cp(r->argument,sizeof r->argument,f);cat(r->argument,sizeof r->argument,formatting?"|":"|:MOUNT");
        if(formatting&&!cat(r->argument,sizeof r->argument,option)){r->program[0]=0;pending_kind=0;append(r,"Invalid format option");}
    }
    else if (drive_arg(s) >= 0 && len(s) == 4 && !*arg)
    {
        int d = drive_arg(s);
        if (!drives[d][0])
            append(r, "Drive not mounted.");
        else
        {
            active = d;
            mounted = 1;
            cp(image, sizeof image, drives[d]);
            char current[140] = "DF0:/";
            const char *name=amiga_disk_name178(d);for(unsigned i=0;i<3;i++)current[i]=name[i];
            cat(current, sizeof current, cwd);
            append(r, current);
            cp(r->program, sizeof r->program, "DIR.EXE");
            cp(r->argument, sizeof r->argument, image);
            cat(r->argument, sizeof r->argument, "|");
            cat(r->argument, sizeof r->argument, cwd);
        }
    }
    else if(eq(s,"IMPORT")||eq(s,"EXPORT")||eq(s,"COPY")||eq(s,"MOVE")||eq(s,"DELETE")){
        int importing=eq(s,"IMPORT"),exporting=eq(s,"EXPORT"),deleting=eq(s,"DELETE");
        char *second=arg;while(*second&&*second!=' ')second++;
        if(*second)*second++=0;
        while(*second==' ')second++;
        if(!*arg||(!deleting&&!*second)||(deleting&&*second)){append(r,"Usage: IMPORT C:file DF0:file | EXPORT DF0:file C:file | COPY/MOVE source target-directory | DELETE path");goto end;}
        const char *amiga=importing?second:arg,*other=importing?arg:second;
        int d=drive_arg(amiga);if(d<0)d=mounted?active:-1;
        char path1[128],path2[128];
        if(d<0||!drives[d][0]||!path(path1,amiga,d)||!*path1){append(r,"Invalid Amiga source/destination path");goto end;}
        cp(r->argument,sizeof r->argument,drives[d]);
        char sep[2]={31,0};char mode[3]={'|',importing?'I':exporting?'E':deleting?'D':eq(s,"MOVE")?'M':'C',0};
        int ok=cat(r->argument,sizeof r->argument,mode)&&cat(r->argument,sizeof r->argument,path1);
        if(importing||exporting)ok=ok&&cat(r->argument,sizeof r->argument,sep)&&cat(r->argument,sizeof r->argument,other);
        else if(!deleting){
            int to=drive_arg(other);if(to<0)to=mounted?active:-1;
            if(to<0||!drives[to][0]||!path(path2,other,to)){append(r,"Invalid Amiga target directory");goto end;}
            ok=ok&&cat(r->argument,sizeof r->argument,sep)&&cat(r->argument,sizeof r->argument,drives[to])&&cat(r->argument,sizeof r->argument,sep)&&cat(r->argument,sizeof r->argument,path2);
        }
        if(!ok){append(r,"File operation path too long");goto end;}
        cp(r->program,sizeof r->program,"FILEOP.EXE");pending_kind=3;target=d;
    }
    else if (eq(s, "DIR") || eq(s, "MKDIR") || eq(s, "CD"))
    {
        int d = drive_arg(arg);
        if (d < 0)
            d = active;
        if (!drives[d][0] || (!mounted && drive_arg(arg) < 0))
        {
            append(r, "No ADF mounted. Use FORMAT or MOUNT.");
            goto end;
        }
        char p[128];
        if (!path(p, arg, d))
        {
            append(r, "Invalid or too long ADF path");
            goto end;
        }
        if (eq(s, "MKDIR") && !*arg)
        {
            append(r, "Usage: MKDIR path");
            goto end;
        }
        cp(r->program, sizeof r->program, eq(s, "MKDIR") ? "MKDIR.EXE" : "DIR.EXE");
        cp(r->argument, sizeof r->argument, drives[d]);
        cat(r->argument, sizeof r->argument, "|");
        if (eq(s, "CD"))
            cat(r->argument, sizeof r->argument, ":CD/");
        cat(r->argument, sizeof r->argument, p);
        if (eq(s, "CD"))
        {
            cp(pending, sizeof pending, p);
            pending_kind = 2;
            target = d;
        }
        else if (eq(s, "MKDIR"))
        {
            pending_kind = 3;
            target = d;
        }
    }
    else if (*s)
        append(r, "Unknown command. Type HELP.");
end:
    prompt179(r);
    r->len = r->caret = 0;
    r->input[0] = 0;
    AmigaWindowEvent174(r);
    return 0;
}
