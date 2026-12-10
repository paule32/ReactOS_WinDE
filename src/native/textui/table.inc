/* Stage 30 Fix 35: bounded schema editor and classic level-5 DBF writer. */
#define TD_MAX 128
struct td_field
{
    char name[12], width[4], dec[2];
    u8 kind, index, sort;
};
static struct
{
    struct td_field f[TD_MAX];
    char file[9];
    int open, x, y, w, h, top, left, row, col, pos, count, drop, choice, drag, dx, dy;
    const char *msg;
} td;
static const char *const td_types[] = {"Zeichen", "Dezimal", "Float", "Datum", "Logisch", "Memo"};
static const char *const td_sorts[] = {"ASSOC", "DESC"};
static const char td_codes[] = "CNFDLM";
static unsigned td_beeps;
#ifndef REDE_TEXTUI_MODULE
unsigned textui_table_beeps(void)
{
    return td_beeps;
}
#endif
static void td_beep(void)
{
    td_beeps++;
#ifdef REDE_SHELL54
    (void)RedeBeep();
#elif defined(REDE_TEXTUI_MODULE)
    u8 old;
    __asm__ volatile("inb $0x61,%0" : "=a"(old));
    __asm__ volatile("outb %0,$0x43" ::"a"((u8)0xb6));
    __asm__ volatile("outb %0,$0x42" ::"a"((u8)0x97));
    __asm__ volatile("outb %0,$0x42" ::"a"((u8)0x0a));
    __asm__ volatile("outb %0,$0x61" ::"a"((u8)(old | 3)));
    /* Bounded port-read delay, no dependence on interrupts. */
    unsigned edges = 0;
    u8 prev = 0;
    for (unsigned i = 0; i < 200000 && edges < 88; i++)
    {
        u8 v;
        __asm__ volatile("inb $0x61,%0" : "=a"(v));
        v &= 32;
        if (v != prev)
        {
            edges++;
            prev = v;
        }
    }
    __asm__ volatile("outb %0,$0x61" ::"a"(old));
#endif
}
static void td_warn(const char *m)
{
    td.msg = m;
    td_beep();
}
static void td_default(int r)
{
    struct td_field *f = &td.f[r];
    for (unsigned i = 0; i < sizeof(*f); i++)
        ((u8 *)f)[i] = 0;
    f->width[0] = '1';
    f->dec[0] = '0';
}
static void td_show(void)
{
    for (unsigned i = 0; i < sizeof(td); i++)
        ((u8 *)&td)[i] = 0;
    td.open = 1;
    td.x = 3;
    td.y = 3;
    td.w = 74;
    td.h = 18;
    td.count = 1;
    td.col = -1;
    td_default(0);
    s.menu = NONE;
    s.context = 0;
    s.drag = 0;
}
static int td_num(const char *p)
{
    int n = 0;
    if (!*p)
        return -1;
    while (*p)
    {
        if (*p < '0' || *p > '9')
            return -1;
        n = n * 10 + *p++ - '0';
    }
    return n;
}
static void td_type(int k)
{
    struct td_field *f = &td.f[td.row];
    if (f->kind == k)
    {
        td.drop = 0;
        return;
    }
    f->kind = k;
    f->dec[0] = '0';
    f->dec[1] = 0;
    f->width[0] = k == 3 ? '8' : '1';
    f->width[1] = k == 5 ? '0' : 0;
    f->width[2] = 0;
    td.drop = 0;
    td.pos = 0;
}
static void td_le16(u8 *p, unsigned n)
{
    p[0] = (u8)n;
    p[1] = (u8)(n >> 8);
}
static u8 td_buf[32 + 32 * TD_MAX + 2];
static const char *td_validate(int *head, int *record, int *memo)
{
    *head = 33 + 32 * td.count;
    *record = 1;
    *memo = 0;

    for (int i = 0; i < td.count; i++)
    {
        struct td_field *f = &td.f[i];
        int n = length(f->name), w = td_num(f->width), d = td_num(f->dec);
        td.row = i;
        if (!n || n > 10)
        {
            td.col = 0;
            return "Feldname: 1 bis 10 Zeichen in DBF 5.";
        }
        if (f->name[0] < 'A' || f->name[0] > 'Z')
        {
            td.col = 0;
            return "Feldname muss mit Buchstaben beginnen.";
        }
        for (int j = 0; j < i; j++)
            if (dos_eq(f->name, td.f[j].name))
            {
                td.col = 0;
                return "Feldname bereits vorhanden.";
            }
        if (f->kind == 0 && (w < 1 || w > 254 || d != 0))
        {
            td.col = 2;
            return "DBF 5: Zeichenlaenge 1-254, Dezimalstellen 0.";
        }
        if (f->kind == 1 || f->kind == 2)
        {
            if (w < 1 || w > 15)
            {
                td.col = 2;
                return "Numerische Laenge: 1-15.";
            }
            if (d < 0 || d > 7 || (d && d + 2 > w))
            {
                td.col = 3;
                return "Dezimalstellen: 0-7; Platz fuer Punkt.";
            }
        }
        if (f->kind >= 3 && (w != (f->kind == 3 ? 8 : f->kind == 4 ? 1 : 10) || d != 0))
        {
            td.col = 2;
            return "Ungueltige feste Feldlaenge.";
        }
        if (f->kind == 5)
            *memo = 1;
        *record += w;
        if (*record > 4000)
        {
            td.col = 2;
            return "DBF 5 DOS: Satzlaenge maximal 4000 Bytes.";
        }
    }
    return 0;
}
static fat32 *td_target69 = &dos_fs;
static int td_write(const char *path, const void *data, u32 n, int exists)
{
    fatfile f;
    u32 done;
    u8 b[512];
    if (exists ? (fat_open(td_target69, path, &f) || fat_truncate(&f, 0))
               : fat_create(td_target69, path, &f))
        goto bad;
    if (fat_write_extend(&f, data, n, &done) || done != n || fat_open(td_target69, path, &f) ||
        f.size != n)
        goto bad;
    for (u32 pos = 0; pos < n;)
    {
        u32 chunk = n - pos;
        if (chunk > sizeof(b))
            chunk = sizeof(b);
        if (fat_read(&f, b, chunk, &done) || done != chunk ||
            !fmt_equal(b, (const char *)data + pos, chunk))
            goto bad;
        pos += chunk;
    }
    return 0;
bad:
    if (td_target69 == &dos_fs)
        dos.write_locked = 1;
    return -1;
}
static void of_save_show(void);
static void td_save(void)
{
    int h, r, m, old = td.row;
    const char *err = td_validate(&h, &r, &m);
    if (err)
    {
        td.pos = 0;
        td_warn(err);
        return;
    }
    td.row = old;
    of_save_show();
}
static int td_save_path(const char *path, const char *mpath, const char *spath, int exists,
                        int mexists, int sexists)
{
    int h, r, m, old = td.row;
    const char *err = td_validate(&h, &r, &m);
    td.row = old;
    if (err)
    {
        td_warn(err);
        return -1;
    }
    for (int i = 0; i < h + 1; i++)
    {
        td_buf[i] = 0;
    }
    td_buf[0] = m ? 0x8b : 3;
    u16 date = dos_today();
    if (date)
    {
        td_buf[1] = (u8)(80 + (date >> 9));
        td_buf[2] = (date >> 5) & 15;
        td_buf[3] = date & 31;
    }
    td_le16(td_buf + 8, h);
    td_le16(td_buf + 10, r);
    int indexed = 0;
    for (int i = 0; i < td.count; i++)
    {
        struct td_field *f = &td.f[i];
        u8 *p = td_buf + 32 + 32 * i;
        for (int j = 0; f->name[j]; j++)
            p[j] = f->name[j];
        p[11] = td_codes[f->kind];
        p[16] = (u8)td_num(f->width);
        p[17] = (u8)td_num(f->dec);
        p[31] = f->index;
        indexed |= f->index;
    }
    td_buf[h - 1] = 13;
    td_buf[h] = 26;
    fat_dos_date(date);
    if (m)
    {
        u8 memo[512] = {0};
        memo[0] = 1;
        memo[20] = 0;
        memo[21] = 2;
        for (int i = 0; i < 8; i++)
            memo[8 + i] = mpath[length(mpath) - 11 + i];
        if (td_write(mpath, memo, 512, mexists))
        {
            td_warn("DBT konnte nicht erstellt werden.");
            return -1;
        }
    }
    if (td_write(path, td_buf, (u32)h + 1, exists))
    {
        td_warn(m ? "DBF Fehler; DBT kann vorhanden sein." : "DBF Schreibfehler; Datei pruefen.");
        return -1;
    }
    if (spath)
    { /* Separate text metadata: never modify reserved DBF bytes. */
        int at = 0;
        for (int i = 0; i < td.count; i++)
        {
            struct td_field *f = &td.f[i];
            for (int j = 0; f->name[j]; j++)
                td_buf[at++] = f->name[j];
            td_buf[at++] = ' ';
            const char *q = td_sorts[f->sort];
            while (*q)
                td_buf[at++] = *q++;
            td_buf[at++] = '\r';
            td_buf[at++] = '\n';
        }
        if (td_write(spath, td_buf, (u32)at, sexists))
        {
            td_warn("DBF gespeichert; SRT Schreibfehler.");
            return -1;
        }
    }
    td.msg = indexed ? "DBF gespeichert. Index: nur Kennzeichen." : "DBF gespeichert.";
    return 0;
}
static int td_rows(void)
{
    return td.h - 6;
}
static const int td_offsets[] = {0, 13, 27, 36, 44, 51};
static const int td_widths[] = {11, 13, 7, 7, 5, 7};
static void td_scroll(void)
{
    td.top = clamp(td.top, 0, max(0, td.count - td_rows()));
    td.left = clamp(td.left, 0, max(0, 58 - (td.w - 2)));
}
static void td_visible(void)
{
    if (td.row < td.top)
        td.top = td.row;
    if (td.row >= td.top + td_rows())
        td.top = td.row - td_rows() + 1;
    if (td.col >= 0)
    {
        int x = td_offsets[td.col] + td.pos;
        if (x < td.left)
            td.left = x;
        if (x >= td.left + td.w - 2)
            td.left = x - (td.w - 3);
    }
    td_scroll();
}
static char *td_edit(int *cap)
{
    struct td_field *f = &td.f[td.row];
    if (td.col < 0)
    {
        *cap = 8;
        return td.file;
    }
    if (td.col == 0)
    {
        *cap = 11;
        return f->name;
    }
    if (td.col == 2 && f->kind < 3)
    {
        *cap = 3;
        return f->width;
    }
    if (td.col == 3 && (f->kind == 1 || f->kind == 2))
    {
        *cap = 1;
        return f->dec;
    }
    *cap = 0;
    return 0;
}
static void td_focus(int col)
{
    td.col = col;
    int cap;
    char *p = td_edit(&cap);
    td.pos = p ? length(p) : 0;
    td_visible();
}
static void td_key(u32 scan, u32 ch)
{
    td.msg = 0;
    if (td.drop)
    {
        if (ch == 27)
        {
            td.drop = 0;
            return;
        }
        if (scan == 0x48 || scan == 0x50)
        {
            int n = td.drop == 2 ? 2 : 6;
            td.choice = (td.choice + (scan == 0x48 ? n - 1 : 1)) % n;
            return;
        }
        if (ch == 13 || ch == ' ')
        {
            if (td.drop == 2)
            {
                td.f[td.row].sort = td.choice;
                td.drop = 0;
            }
            else
                td_type(td.choice);
            return;
        }
        return;
    }
    if (scan == 0x3c)
    {
        td_save();
        td_visible();
        return;
    }
    if (scan == 0x3e || ch == 27)
    {
        td.open = 0;
        return;
    }
    if (scan == 0x52)
    {
        if (td.count == TD_MAX)
        {
            td_warn("Maximal 128 Felder.");
            return;
        }
        td.row = td.count++;
        td_default(td.row);
        td_focus(0);
        return;
    }
    if (scan == 0x43)
    {
        if (td.count == 1)
        {
            td_default(0);
        }
        else
        {
            for (int i = td.row; i < td.count - 1; i++)
                td.f[i] = td.f[i + 1];
            td.count--;
            td.row = min(td.row, td.count - 1);
        }
        td_focus(0);
        return;
    }
    if (ch == 9)
    {
        td_focus(td.col == 5 ? -1 : td.col + 1);
        return;
    }
    if (scan == 0x48 || scan == 0x50)
    {
        td.row = clamp(td.row + (scan == 0x48 ? -1 : 1), 0, td.count - 1);
        td_focus(max(td.col, 0));
        return;
    }
    if (td.col == 1 && (ch == 13 || ch == ' ' || scan == 0x4d))
    {
        td.drop = 1;
        td.choice = td.f[td.row].kind;
        return;
    }
    if (td.col == 5 && (ch == 13 || ch == ' ' || scan == 0x4d))
    {
        td.drop = 2;
        td.choice = td.f[td.row].sort;
        return;
    }
    if (td.col == 4 && (ch == ' ' || ch == 13))
    {
        td.f[td.row].index ^= 1;
        return;
    }
    int cap;
    char *p = td_edit(&cap);
    if (!p)
        return;
    int n = length(p);
    td.pos = clamp(td.pos, 0, n);
    if (scan == 0x4b)
        td.pos = max(0, td.pos - 1);
    else if (scan == 0x4d)
        td.pos = min(n, td.pos + 1);
    else if (scan == 0x47)
        td.pos = 0;
    else if (scan == 0x4f)
        td.pos = n;
    else if (ch == 8 || scan == 0x53)
    {
        if (ch == 8 && td.pos)
            td.pos--;
        else if (ch == 8)
            return;
        if (td.pos < n)
            for (int i = td.pos; i < n; i++)
                p[i] = p[i + 1];
    }
    else if (ch >= 32)
    {
        int c = dos_upper((int)ch);
        if ((td.col <= 0
                 ? !((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (td.col < 0 && c == '_'))
                 : !(c >= '0' && c <= '9')) ||
            n >= cap)
        {
            td_beep();
            return;
        }
        for (int i = n; i >= td.pos; i--)
            p[i + 1] = p[i];
        p[td.pos++] = (char)c;
    }
    td_visible();
}
static int td_limit(int vertical)
{
    return vertical ? max(0, td.count - td_rows()) : max(0, 58 - (td.w - 2));
}
static int td_track(int vertical)
{
    return (vertical ? td.h : td.w) - 4;
}
static int td_thumb(int vertical)
{
    int page = vertical ? td_rows() : td.w - 2, limit = td_limit(vertical);
    int n = td_track(vertical);
    return limit ? clamp(n * page / (page + limit), 1, n - 1) : n;
}
static int td_thumb_at(int vertical)
{
    int limit = td_limit(vertical), off = vertical ? td.top : td.left;
    return 2 + (limit ? (off * (td_track(vertical) - td_thumb(vertical)) + limit / 2) / limit : 0);
}
static void td_scroll_set(int vertical, int offset)
{
    if (vertical)
        td.top = offset;
    else
        td.left = offset;
    td_scroll();
}
static void td_scroll_press(int vertical, int p)
{
    int limit = td_limit(vertical), off = vertical ? td.top : td.left,
        page = vertical ? td_rows() : td.w - 2, end = (vertical ? td.h : td.w) - 2,
        at = td_thumb_at(vertical), n = td_thumb(vertical);
    if (!limit)
        return;
    if (p == 1)
        td_scroll_set(vertical, off - 1);
    else if (p == end)
        td_scroll_set(vertical, off + 1);
    else if (p < at)
        td_scroll_set(vertical, off - page);
    else if (p >= at + n)
        td_scroll_set(vertical, off + page);
    else
    {
        td.drag = vertical ? 3 : 4;
        td.dx = p - at;
        td.dy = p;
    }
}
static void td_cell(int x, int y, int c, int a)
{
    if (x >= td.left && x < td.left + td.w - 2)
        cell(td.x + 1 + x - td.left, y, c, a);
}
static void td_text(int x, int y, const char *p, int a, int width)
{
    for (int i = 0; i < width; i++)
    {
        int c = *p ? *p++ : ' ';
        td_cell(x + i, y, c, a);
    }
}
static void td_draw(void)
{
    int x = td.x, y = td.y, w = td.w, h = td.h;
    rectangle_shadow(x, y, w, h);
    box_frame(x, y, w, h, 0x1f);
    text(x + 1, y, "[X]", 0x1f, x + w - 1);
    text(x + max(5, (w - 24) / 2), y, " dBASE Tabellen Designer ", 0x1f, x + w - 1);
    text(x + 2, y + 1, "Datei: ", 0x1f, x + w - 1);
    fill(x + 9, y + 1, 8, 1, ' ', td.col < 0 ? 0x70 : 0x17);
    text(x + 9, y + 1, td.file, td.col < 0 ? 0x70 : 0x17, x + 17);
    text(x + 17, y + 1, ".DBF", 0x1f, x + w - 1);
    const char *labels[] = {"Feldname", "Feldtyp", "Laenge", "Dezimal", "Index", "Sort"};
    for (int c = 0; c < 6; c++)
        td_text(td_offsets[c], y + 2, labels[c], 0x1f, td_widths[c]);
    s.caret = NONE;
    if (td.col < 0 && y + 1 < H - 1 && x + 9 + min(td.pos, 7) < W)
        s.caret = (y + 1) * W + x + 9 + min(td.pos, 7);
    for (int j = 0; j < td_rows() && j + td.top < td.count; j++)
    {
        int row = j + td.top, yy = y + 3 + j;
        struct td_field *f = &td.f[row];
        const char *p[] = {f->name, td_types[f->kind],        f->width,
                           f->dec,  f->index ? "[X]" : "[ ]", td_sorts[f->sort]};
        for (int c = 0; c < 6; c++)
            td_text(td_offsets[c], yy, p[c], row == td.row && c == td.col ? 0x70 : 0x17,
                    td_widths[c]);
        td_cell(25, yy, 25, 0x70);
        td_cell(57, yy, 25, 0x70);
        if (row == td.row && td.col >= 0)
        {
            int cx = td_offsets[td.col] + min(td.pos, td_widths[td.col] - 1) - td.left;
            if (cx >= 0 && cx < w - 2 && x + 1 + cx < W && yy < H - 1)
                s.caret = yy * W + x + 1 + cx;
        }
    }
    text(x + 1, y + h - 3, td.msg ? td.msg : "Ins: Feld  F9: Entfernen  F2: Speichern",
         td.msg ? 0x4f : 0x1f, x + w - 1);
    text(x + 1, y + h - 2, "Tab: Spalte  Pfeile: Cursor/Zeile", 0x1f, x + w - 1);
    for (int j = 1; j < h - 1; j++)
        cell(x + w - 1, y + j,
             j == 1                                                    ? 24
             : j == h - 2                                              ? 25
             : j >= td_thumb_at(1) && j < td_thumb_at(1) + td_thumb(1) ? 219
                                                                       : 176,
             0x1f);
    for (int i = 1; i < w - 1; i++)
        cell(x + i, y + h - 1,
             i == 1                                                    ? 27
             : i == w - 2                                              ? 26
             : i >= td_thumb_at(0) && i < td_thumb_at(0) + td_thumb(0) ? 219
                                                                       : 176,
             0x1f);
    if (td.drop)
    {
        int n = td.drop == 2 ? 2 : 6,
            xx = clamp(x + 1 + (td.drop == 2 ? 51 : 13) - td.left, x + 1, x + w - 15),
            yy = clamp(y + 4 + td.row - td.top, 1, 24 - n);
        for (int j = 0; j < n; j++)
        {
            fill(xx, yy + j, 13, 1, ' ', j == td.choice ? 0x70 : 0x17);
            text(xx, yy + j, td.drop == 2 ? td_sorts[j] : td_types[j], j == td.choice ? 0x70 : 0x17,
                 xx + 13);
        }
        s.caret = NONE;
    }
}
static void td_mouse(int x, int y, int pressed, int held, int wheel)
{
    if (td.drag)
    {
        if (!held)
        {
            td.drag = 0;
            return;
        }
        if (td.drag == 1)
        {
            td.x = clamp(x - td.dx, 0, W - 2);
            td.y = clamp(y - td.dy, 1, H - 2);
        }
        else if (td.drag == 2)
        {
            td.w = clamp(x - td.x + 1, 28, W);
            td.h = clamp(y - td.y + 1, 9, H - 2);
            td_scroll();
        }
        else
        {
            int v = td.drag == 3, p = v ? y - td.y : x - td.x, travel = td_track(v) - td_thumb(v);
            if (p != td.dy && travel > 0)
            {
                td_scroll_set(v, (clamp(p - td.dx - 2, 0, travel) * td_limit(v) + travel / 2) /
                                     travel);
                td.dy = p;
            }
        }
        return;
    }
    if (wheel && x >= td.x && x < td.x + td.w && y >= td.y && y < td.y + td.h)
    {
        td.top -= wheel;
        td_scroll();
    }
    if (!pressed || y < 1 || y >= H - 1)
        return;
    if (td.drop)
    {
        int n = td.drop == 2 ? 2 : 6,
            xx = clamp(td.x + 1 + (td.drop == 2 ? 51 : 13) - td.left, td.x + 1, td.x + td.w - 15),
            yy = clamp(td.y + 4 + td.row - td.top, 1, 24 - n);
        if (x >= xx && x < xx + 13 && y >= yy && y < yy + n)
        {
            if (td.drop == 2)
            {
                td.f[td.row].sort = y - yy;
                td.drop = 0;
            }
            else
                td_type(y - yy);
        }
        else
            td.drop = 0;
        return;
    }
    int a = x - td.x, b = y - td.y;
    if (a < 0 || a >= td.w || b < 0 || b >= td.h)
        return;
    if (!b)
    {
        if (a >= 1 && a <= 3)
            td.open = 0;
        else
        {
            td.drag = 1;
            td.dx = a;
            td.dy = b;
        }
        return;
    }
    if (a == td.w - 1 && b == td.h - 1)
    {
        td.drag = 2;
        return;
    }
    if (a == td.w - 1)
    {
        td_scroll_press(1, b);
        return;
    }
    if (b == td.h - 1)
    {
        td_scroll_press(0, a);
        return;
    }
    if (b == 1)
    {
        td_focus(-1);
        return;
    }
    if (b >= 3 && b < 3 + td_rows() && td.top + b - 3 < td.count)
    {
        td.row = td.top + b - 3;
        int c = a - 1 + td.left;
        for (int i = 5; i >= 0; i--)
            if (c >= td_offsets[i])
            {
                td_focus(i);
                if (i == 1)
                {
                    td.drop = 1;
                    td.choice = td.f[td.row].kind;
                }
                if (i == 4)
                    td.f[td.row].index ^= 1;
                if (i == 5)
                {
                    td.drop = 2;
                    td.choice = td.f[td.row].sort;
                }
                int cap;
                char *p = td_edit(&cap);
                if (p)
                    td.pos = clamp(c - td_offsets[i], 0, length(p));
                break;
            }
    }
}
