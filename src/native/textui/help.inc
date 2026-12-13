/* Native, read-only help viewer. MO strings and link targets point into the
 * immutable catalog. Parse into the inactive slot, then commit atomically. */
static struct mo_string literal(const char *p)
{
    struct mo_string r = {(const u8 *)p, (u32)length(p)};
    return r;
}
static int prefix(struct mo_string a, const char *p)
{
    u32 n = (u32)length(p);
    if (n > a.n)
        return 0;
    struct mo_string b = {a.p, n};
    return mo_equal(b, literal(p));
}
static void skip(struct mo_string *a, u32 n)
{
    a->p += n;
    a->n -= n;
}
static void trim(struct mo_string *a)
{
    while (a->n && (a->p[0] == ' ' || a->p[0] == '\t'))
        skip(a, 1);
    while (a->n && (a->p[a->n - 1] == ' ' || a->p[a->n - 1] == '\t'))
        a->n--;
}
static int split_at(struct mo_string *a, const char *end, struct mo_string *part)
{
    u32 n = (u32)length(end);
    for (u32 i = 0; i <= a->n && n <= a->n - i; i++)
    {
        struct mo_string tail = {a->p + i, a->n - i};
        if (prefix(tail, end))
        {
            part->p = a->p;
            part->n = i;
            skip(a, i + n);
            return 1;
        }
    }
    return 0;
}
static struct mo_string unhash(struct mo_string a)
{
    if (a.n && a.p[0] == '#')
        skip(&a, 1);
    return a;
}
/* UTF-8 -> VGA CP437. Invalid sequences consume one byte, never overread. */
static int help_char(struct mo_string *a)
{
    u32 c = a->p[0];
    skip(a, 1);
    if (c < 128)
        return c == '\r' ? '\n' : c;
    int n;
    u32 lo;
    if (c >= 0xc2 && c <= 0xdf)
    {
        c &= 31;
        n = 1;
        lo = 0x80;
    }
    else if (c >= 0xe0 && c <= 0xef)
    {
        c &= 15;
        n = 2;
        lo = 0x800;
    }
    else if (c >= 0xf0 && c <= 0xf4)
    {
        c &= 7;
        n = 3;
        lo = 0x10000;
    }
    else
        return '?';
    if (a->n < (u32)n)
        return '?';
    for (int i = 0; i < n; i++)
    {
        if ((a->p[i] & 0xc0) != 0x80)
            return '?';
        c = (c << 6) | (a->p[i] & 63);
    }
    skip(a, (u32)n);
    if (c < lo || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff))
        return '?';
    switch (c)
    {
    case 0xe4:
    case 0xf6:
    case 0xfc:
    case 0xc4:
    case 0xd6:
    case 0xdc:
    case 0xdf:
        return vga_char((u8)c);
    case 0xe9:
        return 0x82;
    case 0xe8:
        return 0x8a;
    case 0xb0:
        return 0xf8;
    case 0xa0:
        return ' ';
    case 0x2013:
    case 0x2014:
        return '-';
    case 0x2018:
    case 0x2019:
        return '\'';
    case 0x201c:
    case 0x201d:
        return '"';
    default:
        return '?';
    }
}
static struct help_content *help_current(void)
{
    return &s.help_content[s.help_slot];
}
static int help_put(struct help_content *h, int c, int style)
{
    if (h->len >= CAP)
        return 0;
    h->doc[h->len] = (u8)c;
    h->style[h->len++] = (u8)style;
    return 1;
}
static int help_append(struct help_content *h, struct mo_string a, int style)
{
    while (a.n)
    {
        int c = help_char(&a);
        if (c == '\t')
        {
            for (int i = 0; i < 4; i++)
                if (!help_put(h, ' ', style))
                    return 0;
        }
        else if (!help_put(h, c == '\n' || c >= 32 ? c : '?', style))
            return 0;
    }
    return 1;
}
static int help_parse(struct help_content *h, struct mo_string a)
{
    int bold = 0;
    h->len = h->nlinks = h->nanchors = 0;
    /* Help topics use the first translation (singular). */
    for (u32 i = 0; i < a.n; i++)
        if (!a.p[i])
        {
            a.n = i;
            break;
        }
    while (a.n)
    {
        if (prefix(a, "<b>"))
        {
            bold = 128;
            skip(&a, 3);
            continue;
        }
        if (prefix(a, "</b>"))
        {
            bold = 0;
            skip(&a, 4);
            continue;
        }
        if (prefix(a, "<anchor id=\""))
        {
            struct mo_string id;
            skip(&a, 12);
            if (!split_at(&a, "\"></anchor>", &id) || h->nanchors >= HELP_ANCHORS)
                return 0;
            id = unhash(id);
            if (!id.n)
                return 0;
            for (int i = 0; i < h->nanchors; i++)
                if (mo_equal(h->anchors[i].id, id))
                    return 0;
            h->anchors[h->nanchors++] = (struct help_anchor){id, h->len};
            continue;
        }
        int ref = prefix(a, "<ref>"), link = prefix(a, "<link>");
        if (ref || link)
        {
            struct mo_string raw, id, anchor = {0, 0};
            skip(&a, ref ? 5 : 6);
            if (!split_at(&a, ref ? "</ref>" : "</link>", &raw) || h->nlinks >= HELP_LINKS)
                return 0;
            trim(&raw);
            if (!raw.n || raw.p[0] != '\'')
                return 0;
            skip(&raw, 1);
            if (!split_at(&raw, "'", &id) || !id.n)
                return 0;
            trim(&raw);
            if (ref)
            {
                if (raw.n < 2 || raw.p[0] != '#')
                    return 0;
                anchor = unhash(raw);
            }
            else if (raw.n)
                return 0;
            int index = h->nlinks++;
            h->links[index] = (struct help_link){id, anchor, h->len};
            int style = (index + 1) | bold;
            if (!help_append(h, id, style))
                return 0;
            if (ref && (!help_put(h, ' ', style) || !help_put(h, '#', style) ||
                        !help_append(h, anchor, style)))
                return 0;
            continue;
        }
        /* CRLF counts as one newline. Unknown tags are literal text. */
        if (a.p[0] == '\r' && a.n > 1 && a.p[1] == '\n')
            skip(&a, 1);
        int c = help_char(&a);
        if (c == '\t')
        {
            for (int i = 0; i < 4; i++)
                if (!help_put(h, ' ', bold))
                    return 0;
        }
        else if (!help_put(h, c == '\n' || c >= 32 ? c : '?', bold))
            return 0;
    }
    return 1;
}
static void help_extent_clamp(void)
{
    struct editor_state *save = ed;
    ed = &s.help_view;
    clamp_scroll();
    ed = save;
}
static int help_load(struct mo_string topic, struct mo_string anchor)
{
    struct mo_string value;
    int next = s.help_slot ^ 1;
    struct help_content *h = &s.help_content[next];
    if (!mo_lookup(&s.catalog, topic, &value))
    {
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
        /* Keep FTP help available even with an older or missing MO catalog. */
        if (mo_equal(topic, literal("print211")))
            value = literal("<b>Print Manager</b>\n\nConfigure Server, Port, Queue and Token.\nSave writes the Registry. Cancel closes without saving.\nJobs shows local spool files in descending job-ID order.\nPgUp/PgDn and Up/Down navigate the list. Back returns to settings.\nDrag the title bar to move the window. F1 opens this help.\nCtrl+P in the editor sends the current document automatically.\nLocal spool files may include previously sent jobs.\n");
        else if (mo_equal(topic, literal("ftp")))
            value = literal(
                "<b>FTP Settings</b>\n\nListen port and Share folder configure the server.\nAdd User / Del User manage accounts.\nPasswords: 1-24 characters; existing blank = unchanged.\nBlocked prevents login. /public is public, read-only.\nApply stops FTP, saves Registry and restarts FTP.\nCancel discards unsaved changes.\nPASV Address is advertised to remote clients when NAT Mode is on.\nPassive Port Start/End: at least 32 ports, excluding Listen port.\nData Timeout: 1-3600 seconds (idle data connection).\nForward the entire passive port range in QEMU.\nWheel or scrollbars scroll the form and list.\nDrag the title to move the window.\n");
        else
#endif
        {
            s.help_error = "Topic not found";
            return 0;
        }
    }
    if (!help_parse(h, value))
    {
        s.help_error = "Invalid / oversized topic";
        return 0;
    }
    int pos = 0;
    if (anchor.n)
    {
        int found = 0;
        for (int i = 0; i < h->nanchors; i++)
            if (mo_equal(anchor, h->anchors[i].id))
            {
                pos = h->anchors[i].pos;
                found = 1;
                break;
            }
        if (!found)
        {
            s.help_error = "Anchor not found";
            return 0;
        }
    }
    s.help_slot = next;
    s.help_topic = topic;
    s.help_selected = NONE;
    s.help_error = 0;
    struct editor_state *v = &s.help_view;
    v->len = h->len;
    v->top = v->left = 0;
    for (int i = 0; i < h->len; i++)
        v->doc[i] = h->doc[i];
    int row = 0, col = 0;
    for (int i = 0; i < pos; i++)
    {
        if (h->doc[i] == '\n')
        {
            row++;
            col = 0;
        }
        else
            col++;
    }
    v->top = row;
    v->left = col;
    help_extent_clamp();
    return 1;
}
static void help_show(void)
{
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
    s.help_modeless123 = 0;
#endif
    s.help_open = 1;
    s.help_view.x = 6;
    s.help_view.y = 2;
    s.help_view.w = 68;
    s.help_view.h = H - 4;
    s.help_view.len = s.help_view.top = s.help_view.left = 0;
    s.help_depth = 0;
    s.help_selected = NONE;
    s.help_error = 0;
    s.drag = s.kmode = 0;
    s.button_capture = NONE;
    s.help_slot = 0;
    if (!s.catalog.p)
    {
        s.help_error = "Invalid GNU MO catalog";
        return;
    }
    help_load(literal("index"), (struct mo_string){0, 0});
}
static void help_close(void)
{
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
 #ifdef REDE_GUI_EXTERNAL
    if (s.help_modeless123 && s.float_focus123 == 2)
        s.float_focus123 = 0;
#else
    if (s.help_modeless123 && s.float_focus123 == 2)
        s.float_focus123 = nicui121.open   ? 4 + nic_selected126
                           : ftpui122.open ? 1
                           : dnsui114.open ? 3
                                           : 0;
#endif
    s.help_modeless123 = 0;
#endif
    s.help_open = 0;
    s.drag = 0;
    s.button_capture = NONE;
}
static void help_follow(int i)
{
    struct help_content *h = help_current();
    if (i < 0 || i >= h->nlinks)
        return;
    struct help_link l = h->links[i];
    struct help_history prev = {s.help_topic, s.help_view.top, s.help_view.left};
    if (help_load(l.id, l.anchor))
    {
        if (s.help_depth == HELP_HISTORY)
        {
            for (int j = 1; j < HELP_HISTORY; j++)
                s.help_history[j - 1] = s.help_history[j];
            s.help_depth--;
        }
        s.help_history[s.help_depth++] = prev;
    }
}
static void help_back(void)
{
    if (!s.help_depth)
        return;
    struct help_history p = s.help_history[s.help_depth - 1];
    if (help_load(p.topic, (struct mo_string){0, 0}))
    {
        s.help_depth--;
        s.help_view.top = p.top;
        s.help_view.left = p.left;
        help_extent_clamp();
    }
}
static void help_geometry(int x, int y, int w, int h)
{
    struct editor_state *v = &s.help_view;
    v->w = clamp(w, 32, W);
    v->h = clamp(h, 8, H - 2);
    v->x = clamp(x, 0, W - 2);
    v->y = clamp(y, 1, H - 2);
    help_extent_clamp();
}
static void help_scroll(int vertical, int delta, int absolute)
{
    struct editor_state *save = ed;
    ed = &s.help_view;
    TScrollBar b = scrollbar(vertical);
    scroll_to(&b, absolute ? delta : b.offset + delta);
    ed = save;
}
static void help_select(void)
{
    struct help_content *h = help_current();
    if (!h->nlinks || !s.help_view.len)
        return;
    s.help_selected = (s.help_selected + 1) % h->nlinks;
    int p = h->links[s.help_selected].pos, r = 0, c = 0;
    for (int i = 0; i < p; i++)
    {
        if (h->doc[i] == '\n')
        {
            r++;
            c = 0;
        }
        else
            c++;
    }
    struct editor_state *v = &s.help_view;
    if (r < v->top || r >= v->top + v->h - 4)
        v->top = r;
    if (c < v->left || c >= v->left + v->w - 2)
        v->left = c;
    help_extent_clamp();
}
static void help_key(u32 scan, u32 ch)
{
    if (ch == 27 || scan == 0x3b)
    {
        help_close();
        return;
    }
    if (ch == 8)
    {
        help_back();
        return;
    }
    if (ch == 9)
    {
        help_select();
        return;
    }
    if (ch == 13)
    {
        if (s.help_selected >= 0)
            help_follow(s.help_selected);
        else
            help_close();
        return;
    }
    if (scan == 0x48)
        help_scroll(1, -1, 0);
    else if (scan == 0x50)
        help_scroll(1, 1, 0);
    else if (scan == 0x4b)
        help_scroll(0, -1, 0);
    else if (scan == 0x4d)
        help_scroll(0, 1, 0);
    else if (scan == 0x49)
        help_scroll(1, -(s.help_view.h - 4), 0);
    else if (scan == 0x51)
        help_scroll(1, s.help_view.h - 4, 0);
    else if (scan == 0x47)
        help_scroll(1, 0, 1);
    else if (scan == 0x4f)
        help_scroll(1, CAP, 1);
}
/* Button press uses the original logical bounds. Leaving those bounds
 * cancels permanently for this press, even if the pointer returns. */
static int button_hit(int x, int y, int bx, int by, int w)
{
    return y == by && x >= bx && x < bx + w;
}
static int modal_hit(int x, int y)
{
    int rx = x - s.modalx, ry = y - s.modaly;
    if (ry != 7)
        return NONE;
    if (s.modal == M_CLOSE || s.modal == M_POWER_CONFIRM228)
    {
        if (rx >= 19 && rx < 27)
            return 0;
        if (rx >= 30 && rx < 38)
            return 1;
    }
    else if (rx >= 19 && rx < 30)
        return 0;
    return NONE;
}
static int help_hit(int x, int y)
{
    struct editor_state *v = &s.help_view;
    int by = v->y + v->h - 3;
    if (button_hit(x, y, v->x + 2, v->y, 3))
        return 2;
    if (button_hit(x, y, v->x + 2, by, 9))
        return 0;
    if (s.help_depth && button_hit(x, y, v->x + 13, by, 8))
        return 1;
    return NONE;
}
static int button_mouse(int hit, int pressed, int held)
{
    if (s.button_capture >= 0)
    {
        int captured = s.button_capture;
        if (hit != captured)
        {
            s.button_capture = NONE;
            return NONE;
        }
        if (!held)
        {
            s.button_capture = NONE;
            return captured;
        }
        return NONE;
    }
    if (pressed && hit >= 0)
        s.button_capture = hit;
    return NONE;
}
static void help_mouse(int x, int y, int dx, int dy, int pressed, int held, int wheel)
{
    struct editor_state *v = &s.help_view;
    if (!s.drag && s.button_capture < 0 && (y < 1 || y >= H - 1))
        return;
    int result = button_mouse(help_hit(x, y), pressed, held);
    if (result >= 0)
    {
        if (result == 0 || result == 2)
            help_close();
        else
            help_back();
        return;
    }
    if (s.button_capture >= 0)
        return;
    if (s.drag)
    {
        if (!held)
        {
            s.drag = 0;
            return;
        }
        if (s.drag == DR_MOVE)
        {
            s.dragx = clamp(s.dragx + dx, 0, (W - 2) * 8);
            s.dragy = clamp(s.dragy + dy, 16, (H - 2) * 16);
            help_geometry(s.dragx / 8, s.dragy / 16, v->w, v->h);
        }
        else if (s.drag == DR_SIZE)
        {
            s.dragx = clamp(s.dragx + dx, 32 * 8, W * 8);
            s.dragy = clamp(s.dragy + dy, 8 * 16, (H - 2) * 16);
            help_geometry(v->x, v->y, s.dragx / 8, s.dragy / 16);
        }
        else if (s.drag == DR_VSCROLL || s.drag == DR_HSCROLL)
        {
            struct editor_state *save = ed;
            ed = v;
            scrollbar_drag(x, y);
            ed = save;
        }
        return;
    }
    if (wheel && x >= v->x && x < v->x + v->w && y >= v->y && y < v->y + v->h)
        help_scroll(1, -clamp(wheel, -127, 127) * WHEEL_LINES, 0);
    if (!pressed)
        return;
    if (y == v->y && x >= v->x && x < v->x + v->w)
    {
        s.drag = DR_MOVE;
        s.dragx = v->x * 8;
        s.dragy = v->y * 16;
        return;
    }
    if (x == v->x + v->w - 1 && y == v->y + v->h - 1)
    {
        s.drag = DR_SIZE;
        s.dragx = v->w * 8;
        s.dragy = v->h * 16;
        return;
    }
    struct editor_state *save = ed;
    ed = v;
    int handled = scrollbar_press(x, y, 1) || scrollbar_press(x, y, 0);
    ed = save;
    if (handled)
        return;
    if (x > v->x && x < v->x + v->w - 1 && y > v->y && y < v->y + v->h - 3)
    {
        ed = v;
        int p = line_index(v->top + y - v->y - 1);
        if (p >= 0)
        {
            int i = p + v->left + x - v->x - 1;
            if (i < line_end(p) && i < v->len)
            {
                int id = help_current()->style[i] & 127;
                ed = save;
                if (id)
                    help_follow(id - 1);
                return;
            }
        }
        ed = save;
    }
}
