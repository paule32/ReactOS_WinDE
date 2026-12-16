/* One in-place editor. Text selection uses half-open [anchor,caret) offsets. */
static struct
{
    int mode, index, limit, pos, anchor, left, x, changed;
    char value[MEMO_TEXT270 + 1];
} cell;
static char clipboard242[MEMO_TEXT270 + 1];
static int largeClip243;
/* The short copy is also used when the host does not supply a clipboard. */
static void copy_short243(const char *text, int len)
{
    largeClip243 = 0;
    for (int k = 0; k < len; k++)
        clipboard242[k] = text[k];
    clipboard242[len] = 0;
    copy((char *)out->panel.lines, sizeof out->panel.lines, clipboard242);
    out->panel.automatic = min(len, (int)sizeof out->panel.lines - 1);
}
static int begin_cell242(int mode, int i)
{
    if (mode == VIEWER && !viewer.adding && viewer.row < 0)
    {
        status("Use Add to start a new record.");
        return 0;
    }
    cell.mode = mode;
    cell.index = i;
    cell.changed = cell.left = 0;
    if (mode == DESIGN)
    {
        select_cell(i, 0);
        cell.limit = 10;
        copy(cell.value, 11, table.fields[i].name);
        status("Field name: 10 characters. Enter accepts, Esc cancels. Ctrl+C copies.");
    }
    else if (db242.fields[i].type == 'M')
    {
        const unsigned char *text;
        int n = memo_text270(i, &text);
        viewer.field = i;
        if (n < 0 || n > MEMO_TEXT270)
        {
            cell.mode = 0;
            status("Memo is read-only. Maximum editable size is 65535 bytes.");
            return 0;
        }
        for (int k = 0; k < n; k++)
            if (!text[k])
            {
                cell.mode = 0;
                status("Binary memo is read-only.");
                return 0;
            }
        cell.limit = MEMO_TEXT270;
        bytes242((unsigned char *)cell.value, text, n);
        cell.value[n] = 0;
        status("Memo: Shift+Enter inserts a line break. Ctrl+S saves. Esc cancels.");
    }
    else
    {
        viewer.field = i;
        const Field *f = &db242.fields[i];
        cell.limit = f->width;
        const unsigned char *src = viewer.data + db242.offset[i];
        int n = f->width;
        while (n && src[n - 1] == ' ')
            n--;
        if (f->type != 'C')
            while (n && *src == ' ')
            {
                src++;
                n--;
            }
        for (int k = 0; k < n; k++)
            cell.value[k] = src[k] ? src[k] : ' ';
        cell.value[n] = 0;
        status(f->type == 'D'   ? "Date: YYYYMMDD"
               : f->type == 'L' ? "Logical: T, F or ?"
               : f->type == 'C' ? "Enter accepts this value. Esc cancels."
                                : "Number: use a decimal point.");
    }
    cell.anchor = 0;
    cell.pos = length(cell.value);
    return 1;
}
static int finish_cell242(void)
{
    if (!cell.mode || !cell.changed)
    {
        cell.mode = 0;
        return 1;
    }
    int i = cell.index;
    if (cell.mode == DESIGN)
    {
        if (!*cell.value || !valid_char(cell.value[0], 1))
        {
            status("A field name must start with a letter.");
            return 0;
        }
        for (int j = 0; j < table.count; j++)
            if (j != i && equal(cell.value, table.fields[j].name))
            {
                status("Duplicate field name.");
                return 0;
            }
        if (!equal(table.fields[i].name, cell.value))
        {
            copy(table.fields[i].name, 11, cell.value);
            table.dirty = 1;
        }
    }
    else if (db242.fields[i].type == 'M')
    {
        if (!edit_memo270(i, cell.value))
            return 0;
    }
    else
    {
        unsigned char clean[254];
        Field *f = db242.fields + i;
        if (!record_value242(f, clean, (const unsigned char *)cell.value, length(cell.value)))
        {
            status(f->type == 'D'   ? "Invalid date. Use YYYYMMDD."
                   : f->type == 'L' ? "Use T, F, Y, N or ?."
                                    : "Value does not fit the field width or decimal scale.");
            return 0;
        }
        bytes242(viewer.data + db242.offset[i], clean, f->width);
        viewer.dirty = 1;
    }
    cell.mode = 0;
    status("Value accepted.");
    return 1;
}
static void cell_put242(unsigned c)
{
    int a = min(cell.pos, cell.anchor), b = max(cell.pos, cell.anchor), n = length(cell.value);
    if (c)
    {
        if (cell.mode == DESIGN)
        {
            if (c >= 'a' && c <= 'z')
                c -= 32;
            if (!valid_char(c, a == 0))
                return;
        }
        if (n - b + a >= cell.limit)
        {
            status("Field length limit reached.");
            return;
        }
    }
    if (!c && a == b)
        return;
    for (int k = b; k <= n; k++)
        cell.value[k - b + a] = cell.value[k];
    if (c)
    {
        for (int k = n - b + a; k >= a; k--)
            cell.value[k + 1] = cell.value[k];
        cell.value[a++] = c;
    }
    cell.anchor = cell.pos = a;
    cell.changed = 1;
}
static void edit_key242(unsigned c, unsigned sc)
{
    int n = length(cell.value), a = min(cell.pos, cell.anchor), b = max(cell.pos, cell.anchor);
    if (c == 1)
    {
        cell.anchor = 0;
        cell.pos = n;
        return;
    }
    if (c == 3 || c == 24)
    {
        if (a == b)
        {
            a = 0;
            b = n;
        }
        copy_short243(cell.value + a, b - a);
        if (c == 24)
        {
            cell.anchor = a;
            cell.pos = b;
            cell_put242(0);
        }
        return;
    }
    if (c == 22)
    {
        char *shared = (char *)out->panel.lines;
        if (*shared)
        {
            int k = 0;
            while (k < (int)sizeof out->panel.lines - 1 && shared[k] && shared[k] == clipboard242[k])
                k++;
            if (k < (int)sizeof out->panel.lines - 1)
                copy(clipboard242, sizeof out->panel.lines, shared);
        }
        if (cell.mode == VIEWER && db242.fields[cell.index].type == 'M')
        {
            int count = length(clipboard242);
            if (!count)
                return;
            if (count + a + n - b > cell.limit)
            {
                status("Paste would exceed the 65535-byte memo limit.");
                return;
            }
            cell_put242(0);
            for (int i = n - b + a; i >= a; i--)
                cell.value[i + count] = cell.value[i];
            bytes242((unsigned char *)cell.value + a, (unsigned char *)clipboard242, count);
            cell.anchor = cell.pos = a + count;
            cell.changed = 1;
            return;
        }
        for (int i = 0; clipboard242[i]; i++)
            if (clipboard242[i] >= 32)
                cell_put242((unsigned char)clipboard242[i]);
        return;
    }
    if (c == 8 || sc == 0x53)
    {
        if (a == b)
            cell.anchor = limit(cell.pos + (c == 8 ? -1 : 1), 0, n);
        cell_put242(0);
        return;
    }
    if (sc == 0x47 || sc == 0x4f || sc == 0x4b || sc == 0x4d)
    {
        cell.pos = sc == 0x47 ? 0 : sc == 0x4f ? n : limit(cell.pos + (sc == 0x4b ? -1 : 1), 0, n);
        if (!(cursorFlags & 8))
            cell.anchor = cell.pos;
        return;
    }
    if (c >= 32 && c <= 126)
        cell_put242(c);
}
static void mono242(int x, int y, int w, const char *s, int ink)
{
    unsigned before = out->count;
    label(x, y, w, s, ink);
    if (out->count > before)
        out->items[before].style |= 0x8000;
}
static void draw_cell242(int x, int y, int w, int h)
{
    box(x, y, w, h, WHITE, 2);
    int cols = max(1, (w - 10) / 6);
    cell.x = x + 4;
    cell.left = limit(cell.left, max(0, cell.pos - cols), cell.pos);
    int a = max(cell.left, min(cell.anchor, cell.pos)),
        b = min(cell.left + cols, max(cell.anchor, cell.pos));
    if (b > a)
        fill(x + 4 + 6 * (a - cell.left), y + 2, (b - a) * 6, h - 4, 0xb6df);
    /* Keep long memo text out of the bounded MDI drawing packet. */
    char shown[140];
    copy(shown, min(cols + 1, (int)sizeof shown), cell.value + cell.left);
    for (int i = 0; shown[i]; i++)
        if ((unsigned char)shown[i] < 32)
            shown[i] = '|';
    mono242(x + 4, y + (h - 16) / 2, w - 8, shown, INK);
    fill(x + 4 + 6 * (cell.pos - cell.left), y + 3, 1, h - 6, INK);
}
static void position_cell242(int x)
{
    cell.pos = cell.anchor = limit(cell.left + (x - cell.x + 3) / 6, 0, length(cell.value));
}
static void draw_viewer242(int x, int y, int w, int h)
{
    char text[100], num[12];
    copy(text, sizeof text,
         viewer.adding    ? "New record"
         : viewer.row < 0 ? "No records"
                          : "Record ");
    if (viewer.row >= 0)
    {
        digits(num, viewer.ordinal);
        append(text, 100, num);
        append(text, 100, " / ");
        digits(num, db242.live);
        append(text, 100, num);
    }
    if (viewer.dirty || (cell.mode == VIEWER && cell.changed))
        append(text, 100, "  *");
    label(x + 12, y + 7, 200, text, NAVY);
    char path[112];
    display_path241(path, sizeof path, 2, viewer.path, db242.local);
    label(x + 208, y + 7, w - 222, path, TEAL);
    int rows = viewer.rows = limit((h - 101) / 27, 1, 16), a = x + 12, b = y + 30;
    viewer.top = limit(viewer.top, 0, max(0, db242.count - rows));
    box(a, b, w - 24, rows * 27 + 6, PAPER, 2);
    for (int j = 0; j < rows && viewer.top + j < db242.count; j++)
    {
        int i = viewer.top + j, t = b + 5 + 27 * j;
        Field *f = db242.fields + i;
        if (viewer.field == i)
            fill(a + 3, t - 1, w - 49, 25, 0xdedf);
        label(a + 10, t + 3, 95, f->name, INK);
        char desc[20] = {f->type, '(', 0};
        digits(num, f->width);
        append(desc, 20, num);
        if (f->dec)
        {
            append(desc, 20, ",");
            digits(num, f->dec);
            append(desc, 20, num);
        }
        append(desc, 20, ")");
        label(a + 111, t + 3, 70, desc, TEAL);
        int u = a + 184, ew = f->type == 'M' ? w - 238 : min(w - 238, 12 + 6 * f->width);
        if (cell.mode == VIEWER && cell.index == i)
            draw_cell242(u, t, ew, 22);
        else
        {
            box(u, t, ew, 22, viewer.adding || viewer.row >= 0 ? WHITE : FACE, 2);
            char value[255];
            int n = f->width;
            if (f->type == 'M')
            {
                const unsigned char *text;
                n = memo_text270(i, &text);
                n = limit(n, 0, (ew - 7) / 6);
                for (int k = 0; k < n; k++)
                    value[k] = text[k] < 32 ? ' ' : text[k];
            }
            else
            {
                for (int k = 0; k < n; k++)
                    value[k] = viewer.data[db242.offset[i] + k];
                while (n && value[n - 1] == ' ')
                    n--;
            }
            value[n] = 0;
            mono242(u + 4, t + 3, ew - 7, value, INK);
        }
        hit(u, t, ew, 22, VALUE242, i);
    }
    table_bar242(x + w - 32, b + 2, rows * 27 + 2, 1, viewer.top, db242.count, rows);
    static const char *const names[] = {"Apply", "Add", "Del",   "<<",  "<",
                                        ">",     ">>",  "Close", "Help"};
    static const int bw[] = {77, 58, 58, 45, 43, 43, 45, 72, 61};
    int u = a;
    for (int i = 0; i < 9; i++)
    {
        button(u, y + h - 60, bw[i], 26, names[i], RECORD242, i);
        u += bw[i] + 5 + ((i == 2 || i == 6) ? 7 : 0);
    }
    if (order_count271())
    {
        char orderName[96] = "F6   Order: ";
        if (!viewer.order)
            append(orderName, sizeof orderName, "Physical");
        else
        {
            int mdx;
            const unsigned char *h = order_header271(viewer.order, &mdx);
            append(orderName, sizeof orderName, mdx ? "MDX / " : "NDX / ");
            append(orderName, sizeof orderName, (const char *)h + 24);
        }
        button(a, y + h - 30, 308, 25, orderName, ORDER271, 0);
        label(a + 322, y + h - 26, w - 350, "Tab: next field   Ctrl+S: Apply", INK);
    }
    else
        label(a, y + h - 26, w - 28,
              "Tab: next field    Ctrl+S: Apply    Dates: YYYYMMDD    Logical: T / F / ?", INK);
}
