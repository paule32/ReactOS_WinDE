/* Shared Paint and DBIDE file picker. Each application owns its modal state,
   storage policy and presentation packet. The controls only emit draw commands. */
static void accept250(void);
static void close250(void);
static void click250(int);
static void fileGlyph252(int, int);
static void fileMessage252(int, int, int);
static void folderChanged252(int);
static int accepts252(const char *);
static int enterDirectory252(void);
static int sameBytes250(const void *x, const void *y, unsigned n)
{
    const unsigned char *a = x, *b = y;
    for (unsigned i = 0; i < n; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
enum
{
    TREE250,
    ICONS250,
    NAME250,
    SAVE250,
    DISCARD250,
    CANCEL250,
    HELP250,
    TITLE250,
    GRIP250,
    EDIT250,
    BUTTON250,
    SCROLL250,
    SCROLLFILE250
};
enum
{
    NORMAL250,
    TIPS250,
    CONFIRM250,
    DROP250
};
typedef struct
{
    char drive, label[32], dir[256];
    int depth, expanded;
    unsigned ticket;
} node250;
typedef struct
{
    char label[32], iso[256];
} image250;
static struct
{
    node250 *nodes;
    image250 *images;
    int nt, nf, ct, cf, cur, selected, top[2], focus;
    int x, y, w, h, split, body, rows, cols;
    int grab, dx, dy, button, hover, modal, menuOpen, mx, my, hot, wheelPane;
    unsigned tick, iconTick;
    int loading, editDir, scroll, folderOnly;
    const char *caption261;
    char directory[128];
    int caret, anchor;
    char note[96];
    tv_press242 press;
    WdmMenu243 popup;
} sf;
static void *reserve250(void *p, int *cap, int n, unsigned bytes)
{
    if (n <= *cap)
        return p;
    int c = *cap ? *cap : 16;
    while (c < n && c < 65536)
        c *= 2;
    if (c < n)
        return 0;
    void *q = p ? RESIZE247(p, c * bytes) : ALLOC247(c * bytes);
    if (q)
        *cap = c;
    return q;
}
static void note250(const char *s)
{
    copy(sf.note, sizeof sf.note, s);
}
static int add250(int at, const node250 *item)
{
    node250 *p = reserve250(sf.nodes, &sf.ct, sf.nt + 1, sizeof *p);
    if (!p)
        return 0;
    sf.nodes = p;
    memmove(p + at + 1, p + at, (sf.nt - at) * sizeof *p);
    p[at] = *item;
    sf.nt++;
    return 1;
}
static int list250(int row, int expand)
{
    node250 parent = sf.nodes[row];
    int pos = row + 1, cd = parent.drive == 'D';
    int old = sf.nt;
    rede_cd56 disc = {0};
    disc.version = REDE54_ABI;
    disc.op = R56_NEXT;
    copy(disc.path, sizeof disc.path, parent.dir);
    static rede_dirent54 batch[REDE54_LIST];
    unsigned at = 0, n = 0, skip = 0;
    sf.nf = 0;
    for (;;)
    {
        char display[32];
        const char *leaf;
        unsigned attr;
        if (cd)
        {
#if APP160_ROLE == 19
            if (RedeCdNext(&disc))
                goto failed;
            if (!disc.result)
                break;
            disc.name[255] = 0;
            leaf = disc.name;
            attr = disc.attr;
            if (equal(leaf, ".") || equal(leaf, ".."))
                continue;
            copy(display, sizeof display, leaf);
#else
            goto failed;
#endif
        }
        else
        {
            if (at == n)
            {
                if (n && n < REDE54_LIST)
                    break;
                rede_request54 r;
                request250(&r, R54_LIST, parent.drive, parent.ticket, parent.dir);
                r.offset = skip;
                r.length = REDE54_LIST;
                r.buffer = (uint32_t)(uintptr_t)batch;
                if (RedeFsCall(&r) || r.result > REDE54_LIST)
                    goto failed;
                if (!r.result)
                    break;
                n = r.result;
                skip += n;
                at = 0;
            }
            batch[at].name[11] = 0;
            leaf = batch[at].name;
            attr = batch[at++].attr;
            if ((attr & 14) || *leaf == '.' || length(leaf) != 11)
                continue;
            short241(display, leaf);
        }
        if (attr & 16)
        {
            if (!expand)
                continue;
            node250 child = parent;
            unsigned u = length(child.dir);
            if (u + length(leaf) + 2 > sizeof child.dir)
                continue;
            if (u && child.dir[u - 1] != '/')
                append(child.dir, sizeof child.dir, "/");
            append(child.dir, sizeof child.dir, leaf);
            child.depth++;
            child.expanded = 0;
            copy(child.label, sizeof child.label, display);
            if (!add250(pos, &child))
                goto failed;
            pos++;
        }
        else if (accepts252(cd ? leaf : display))
        {
            image250 *p = reserve250(sf.images, &sf.cf, sf.nf + 1, sizeof *p);
            if (!p)
                goto failed;
            sf.images = p;
            copy(p[sf.nf].iso, sizeof p->iso, cd ? leaf : "");
            copy(p[sf.nf++].label, sizeof p->label, display);
        }
    }
    if (expand)
        sf.nodes[row].expanded = pos > row + 1;
    return 1;
failed:
    if (sf.nt > old)
    {
        memmove(sf.nodes + row + 1, sf.nodes + pos, (old - row - 1) * sizeof(node250));
        sf.nt = old;
    }
    sf.nf = 0;
    return 0;
}
static int visible250(int side)
{
    return side ? high(1, sf.body / 55) : sf.rows;
}
static int maximum250(int side)
{
    int total = side ? (sf.nf + sf.cols - 1) / sf.cols : sf.nt;
    return high(0, total - visible250(side));
}
static void layout250(void)
{
    sf.w = low(W - 18, 610);
    sf.h = low(H - 40, 390);
    sf.x = limit(sf.x, 4, W - sf.w - 8);
    sf.y = limit(sf.y, 23, H - sf.h - 8);
    sf.split = sf.folderOnly ? sf.w - 7 : limit(sf.split, 112, sf.w - 160);
    sf.cols = high(1, (sf.w - sf.split - 42) / 104);
    sf.body = sf.h - (sf.folderOnly ? 120 : 151);
    sf.rows = high(1, sf.body / 20);
    for (int i = 0; i < 2; i++)
        sf.top[i] = limit(sf.top[i], 0, maximum250(i));
}
static void reveal250(int side, int row)
{
    int *t = sf.top + side;
    *t = limit(*t, high(0, row - visible250(side) + 1), low(row, maximum250(side)));
}
static void choose250(int row, int toggle)
{
    if (row < 0 || row >= sf.nt)
        return;
    sf.cur = row;
    sf.iconTick = 0;
    if (sf.loading && sf.selected >= 0)
    {
        name[0] = 0;
        sf.caret = sf.anchor = 0;
    }
    sf.selected = -1;
    sf.top[1] = 0;
    int collapse = toggle && sf.nodes[row].expanded;
    if (collapse)
    {
        int end = row + 1;
        while (end < sf.nt && sf.nodes[end].depth > sf.nodes[row].depth)
            end++;
        memmove(sf.nodes + row + 1, sf.nodes + end, (sf.nt - end) * sizeof(node250));
        sf.nt -= end - row - 1;
        sf.nodes[row].expanded = 0;
    }
    int ok = list250(row, !collapse && !sf.nodes[row].expanded);
    folderChanged252(ok);
    reveal250(0, row);
}
static void setName250(const char *s)
{
    sf.editDir = sf.scroll = 0;
    copy(name, sizeof name, s);
    sf.anchor = 0;
    sf.caret = length(name);
}

static void initPicker252(int loading)
{
    sf.caption261 = 0;
    sf.folderOnly = 0;
    sf.loading = loading;
    sf.iconTick = 0;
    sf.menuOpen = sf.modal = sf.grab = sf.hover = sf.nt = sf.nf = 0;
    sf.press = (tv_press242){0};
    sf.top[0] = sf.top[1] = 0;
    sf.focus = NAME250;
    sf.selected = -1;
    sf.tick = 0;
    sf.wheelPane = -1;
    sf.split = 190;
    sf.x = (W - low(610, W - 18)) / 2;
    sf.y = (H - low(390, H - 40)) / 2;
    layout250();

    sf.editDir = sf.scroll = sf.cur = 0;
    sf.directory[0] = 0;
}
static void revealFolder252(int root, const char *path)
{
    choose250(root, 0);
    for (unsigned n = 11; sf.nt && n < length(path) && path[n] == '/'; n += 12)
    {
        int found = 0;
        for (int i = sf.cur + 1; i < sf.nt && sf.nodes[i].depth > sf.nodes[sf.cur].depth; i++)
        {
            if (length(sf.nodes[i].dir) == n && sameBytes250(sf.nodes[i].dir, path, n))
            {
                choose250(i, 0);
                found = 1;
                break;
            }
        }
        if (!found)
            break;
    }
    if (!sf.nt)
        note250("Out of memory. Cancel and retry.");
}
/* One coordinate model for drawing, hit testing and scrolling. */
static tv_rect pane250(int side)
{
    int x = sf.x + (side ? sf.split + 5 : 10);
    return (tv_rect){x, sf.y + 55, side ? sf.w - sf.split - 15 : sf.split - 13, sf.body + 4};
}
static tv_rect input250(void)
{
    return (tv_rect){sf.x + 89, sf.y + sf.h - 84, sf.w - 100, 25};
}
static tv_rect question250(void)
{
    int w = low(sf.w - 18, 403), h = sf.modal == TIPS250 ? 164 : 118;
    return (tv_rect){sf.x + (sf.w - w) / 2, sf.y + (sf.h - h) / 2, w, h};
}
static tv_rect btn250(int i)
{
    if (sf.modal)
    {
        tv_rect a = question250();
        return (tv_rect){a.x + a.w / 2 +
                             (sf.modal == TIPS250 ? -43
                              : i                 ? 5
                                                  : -91),
                         a.y + a.h - 36, 86, 26};
    }
    int w = low((sf.w - 42) / 4, 92);
    return (tv_rect){sf.x + sf.w - 11 - 4 * w - 21 + i * (w + 7), sf.y + sf.h - 34, w, 26};
}
static int hit250(tv_rect a, int x, int y)
{
    return inside(x, y, a.x, a.y, a.w, a.h);
}
static int thumb250(int side, int *len, int *range)
{
    tv_rect p = pane250(side);
    int track = p.h - 36, m = maximum250(side), rows = visible250(side);
    *len = high(14, track * rows / (rows + m));
    *range = track - *len;
    return p.y + 18 + *range * sf.top[side] / high(1, m);
}
static void box250(int x, int y, int w, int h, int color, int style)
{
    if (w > 0 && h > 0 && x >= 4 && y >= 23 && x + w <= W && y + h <= H &&
        wire->count < MDI_COMMANDS)
        wire->items[wire->count++] = (draw240){x, y, w, h, color, style};
}
static void ink250(int x, int y, int w, int h, int color)
{
    box250(x, y, w, h, color, 0);
}
static void button250(int i, const char *label)
{
    tv_rect a = btn250(i);
    tv_button242 b;
    TButtonCreate242(&b, a.x, a.y, a.w, a.h, length(label), sf.press.armed && sf.button == i);
    box250(a.x, a.y, a.w, a.h, FACE, b.bevel);
    if (!sf.modal && sf.focus == SAVE250 + i)
    {
        ink250(a.x + 4, a.y + 3, a.w - 8, 1, BLACK);
        ink250(a.x + 4, a.y + a.h - 4, a.w - 8, 1, BLACK);
    }
    text(b.labelX, b.labelY, a.w - 5, label, BLACK);
}
static void scroll250(int side)
{
    tv_rect a = pane250(side);
    int x = a.x + a.w - 18, y = a.y + 2, sz, travel, top = thumb250(side, &sz, &travel);
    ink250(x, y, 16, a.h - 4, 0xe71c);
    for (int k = 0; k < 2; k++)
    {
        int b = k ? a.y + a.h - 18 : y;
        box250(x, b, 16, 16, FACE, 1);
        for (int i = 0; i < 5; i++)
            ink250(x + 7 - i, b + (k ? 10 - i : 5 + i), 1 + 2 * i, 1,
                   maximum250(side) ? BLACK : GRAY);
    }
    if (maximum250(side))
        box250(x, top, 16, sz, FACE, 1);
}
static void tree250(void)
{
    tv_rect a = pane250(0);
    box250(a.x, a.y, a.w, a.h, WHITE, 2);
    for (int j = 0; j < sf.rows && sf.top[0] + j < sf.nt; j++)
    {
        int i = sf.top[0] + j, y = a.y + 2 + 20 * j, on = sf.cur == i;
        node250 *node = sf.nodes + i;
        int x = a.x + 5 + low(node->depth * 12, a.w - 92);
        if (on)
            ink250(a.x + 2, y, a.w - 20, 20, NAVY);
        ink250(x, y + 5, 10, 10, GRAY);
        ink250(x + 1, y + 6, 8, 8, WHITE);
        ink250(x + 2, y + 9, 6, 1, BLACK);
        if (!node->expanded)
            ink250(x + 5, y + 7, 1, 6, BLACK);
        if (!node->depth)
        {
            ink250(x + 14, y + 5, 17, 11, BLACK);
            ink250(x + 15, y + 6, 15, 8, FACE);
            ink250(x + 17, y + 8, 11, 2, GRAY);
            ink250(x + 26, y + 12, 3, 1, 0x0400);
        }
        else
        {
            ink250(x + 14, y + 6, 17, 11, BLACK);
            ink250(x + 14, y + 4, 8, 3, BLACK);
            ink250(x + 15, y + 5, 6, 2, GOLD);
            ink250(x + 15, y + 7, 15, 9, GOLD);
            ink250(x + 15, y + 8, 15, 1, WHITE);
        }
        text(x + 36, y + 2, a.x + a.w - 55 - x, node->label, on ? WHITE : BLACK);
    }
    scroll250(0);
}
static void icons250(void)
{
    tv_rect a = pane250(1);
    box250(a.x, a.y, a.w, a.h, WHITE, 2);
    int cw = (a.w - 20) / sf.cols;
    if (!sf.nf)
        text(a.x + 9, a.y + 12, a.w - 29, APP160_ROLE == 19 ? "No pictures" : "No matching files",
             GRAY);
    for (int j = 0; j < visible250(1) * sf.cols; j++)
    {
        int i = sf.top[1] * sf.cols + j;
        if (i >= sf.nf)
            break;
        const char *s = sf.images[i].label;
        int x = a.x + 2 + (j % sf.cols) * cw, y = a.y + 3 + (j / sf.cols) * 55, m = x + cw / 2,
            on = i == sf.selected;
        if (on)
            ink250(x + 1, y, cw - 2, 54, NAVY);

        fileGlyph252(m, y + 5);
        text(x + high(3, (cw - 7 * (int)length(s)) / 2), y + 34, cw - 6, s, on ? WHITE : BLACK);
    }
    scroll250(1);
}
static void menu250(void)
{
    WdmContext243 context = {0};
    context.allow = 1;
    WdmMenuBuild243(&sf.popup, &context, WM_FILENAME250, sf.mx, sf.my, W, H, sf.hot);
    WdmMenu243 *m = &sf.popup;
    ink250(m->x + 3, m->y + 3, m->w, m->h, m->shadow);
    box250(m->x, m->y, m->w, m->h, m->face, 1);
    for (int i = 0; i < m->count; i++)
    {
        WdmRow243 *r = m->rows + i;
        if (!r->name)
        {
            ink250(r->x + 2, r->y + 3, r->w - 4, 1, GRAY);
            ink250(r->x + 2, r->y + 4, r->w - 4, 1, WHITE);
            continue;
        }
        ink250(r->x, r->y, r->w, r->h, r->bg);
        text(r->x + 6, r->y + 3, r->w - 80, r->name, r->fg);
        text(r->x + r->w - 64, r->y + 3, 60, r->key, r->fg);
    }
}

static tv_rect directoryBox252(void)
{
    return (tv_rect){sf.x + 89, sf.y + 28, sf.w - 100, 23};
}
static char *entry252(void)
{
    return sf.editDir ? sf.directory : name;
}
static void field252(int dir)
{
    if (dir != sf.editDir)
    {
        sf.editDir = dir;
        sf.tick = sf.anchor = sf.scroll = 0;
        sf.caret = length(entry252());
    }
    sf.focus = NAME250;
}
static void drawEntry252(tv_rect a, int dir)
{
    const char *s = dir ? sf.directory : name;
    int n = length(s), cells = high(1, (a.w - 11) / 8);
    int current = dir == sf.editDir;
    int l = current ? low(sf.caret, sf.anchor) : 0;
    int r = current ? high(sf.caret, sf.anchor) : 0;
    int first = dir ? high(0, n - cells) : 0;
    if (current)
    {
        sf.scroll = limit(sf.scroll, high(0, sf.caret - cells), low(sf.caret, high(0, n - cells)));
        first = sf.scroll;
    }
    int start = high(first, l), stop = low(first + cells, r);
    box250(a.x, a.y, a.w, a.h, WHITE, 2);
    if (start < stop)
        ink250(a.x + 5 + (start - first) * 8, a.y + 4, (stop - start) * 8, 17,
               sf.focus == NAME250 ? NAVY : GRAY);
    for (int i = first; i < n && i < first + cells; i++)
    {
        char c[2] = {s[i], 0};
        unsigned ix = wire->count;
        text(a.x + 5 + (i - first) * 8, a.y + 4, 8, c, i >= l && i < r ? WHITE : BLACK);
        if (wire->count > ix)
            wire->items[ix].style |= 0x4000;
    }
    if (current && l == r && sf.focus == NAME250)
        ink250(a.x + 5 + (l - first) * 8, a.y + 4, 1, 17, BLACK);
}
static void drawSave250(void)
{
    layout250();
    int x = sf.x, y = sf.y, w = sf.w, h = sf.h;
    ink250(x + 4, y + 4, w, h, 0x4208);
    box250(x, y, w, h, FACE, 1);
    ink250(x + 3, y + 3, w - 6, 21, sf.modal ? GRAY : NAVY);
    text(x + 10, y + 5, w - 44, sf.caption261 ? sf.caption261 : sf.folderOnly ? "Open Folder" : sf.loading ? "Open File" : "Save File", WHITE);
    box250(x + w - 24, y + 5, 18, 17, FACE, 1);
    text(x + w - 19, y + 5, 12, "X", BLACK);

#if APP160_ROLE == 19
    char where[320] = "";
    if (sf.nt)
    {
        node250 *p = sf.nodes + sf.cur;
        if (p->drive == 'D')
            copy(where, sizeof where, p->dir);
        else
        {
            path_text241(where, sizeof where, p->dir);
            where[0] = p->drive;
        }
    }
    text(x + 12, y + 32, 77, sf.loading ? "Look in" : "Save in", BLACK);
    box250(x + 89, y + 28, w - 100, 23, WHITE, 2);
    text(x + 95, y + 32, w - 113, where + high(0, (int)length(where) - (w - 115) / 8), BLACK);

#else
    text(x + 12, y + 32, 77, sf.folderOnly ? "Folder" : sf.loading ? "Look in" : "Save in", BLACK);
    drawEntry252(directoryBox252(), 1);
#endif
    tree250();
    if (!sf.folderOnly)
    {
        icons250();
        int t = x + sf.split - 2;
        ink250(t, y + 56, 1, sf.body + 2, WHITE);
        ink250(t + 4, y + 56, 1, sf.body + 2, GRAY);
        for (int j = -2; j <= 2; j++)
            ink250(t + 1, y + 56 + sf.body / 2 + j * 4, 3, 2, GRAY);
        tv_rect a = input250();
        text(x + 12, a.y + 5, 77, "File name", BLACK);

        drawEntry252(a, 0);
    }
    text(x + 12, y + h - 55, w - 24, sf.note, NAVY);
    button250(0, sf.folderOnly ? "Open" : sf.loading ? "Load" : "Save");
    button250(1, APP160_ROLE == 19 ? "Discard" : "Reset");
    button250(2, "Cancel");
    button250(3, "Help");
    if (sf.menuOpen)
        menu250();
    if (sf.modal)
    {
        tv_rect q = question250();
        x = q.x;
        y = q.y;
        w = q.w;
        ink250(x + 4, y + 4, w, q.h, 0x4208);
        box250(x, y, w, q.h, FACE, 1);
        ink250(x + 3, y + 3, w - 6, 21, NAVY);

        fileMessage252(x, y, w);
    }
}
static void edit250(unsigned c, int flags)
{
    char *value = entry252();
    int cap = sf.editDir ? sizeof sf.directory : sizeof name;
    int sc = flags & 255, n = length(value), lo = low(sf.anchor, sf.caret),
        hi = high(sf.anchor, sf.caret);
    if (c == WM_TIPS243)
    {
        sf.modal = TIPS250;
        return;
    }
    if (c == 1)
    {
        sf.anchor = 0;
        sf.caret = n;
        return;
    }
    if (sc == 0x47 || sc == 0x4f || sc == 0x4b || sc == 0x4d)
    {
        int shift = flags & 0x800;
        sf.caret = sc == 0x47   ? 0
                   : sc == 0x4f ? n
                   : sc == 0x4b ? (!shift && lo != hi ? lo : high(0, sf.caret - 1))
                                : (!shift && lo != hi ? hi : low(n, sf.caret + 1));
        if (!shift)
            sf.anchor = sf.caret;
        return;
    }
    if (c == 3 || c == 24)
    {
        if (lo == hi)
            return;
        memcpy(wire->panel.lines, value + lo, hi - lo);
        wire->panel.automatic = hi - lo;
        if (c == 3)
            return;
    }
    char insert[128];
    int k = 0;
    if (c == 8)
    {
        if (lo == hi && lo > 0)
            lo--;
    }
    else if (c == 127 || sc == 83)
    {
        if (lo == hi && hi < n)
            hi++;
    }
    else if (c != 24)
    {
        char ch[2] = {(char)c, 0};
        const char *src = c == 22 ? (const char *)wire->panel.lines : ch;
        if (!*src)
            return;
        while (*src)
        {
            unsigned u = (unsigned char)*src++;
            if (u >= 'a' && u <= 'z')
                u -= 32;
            int separator = APP160_ROLE == 17 && (u == '/' || u == '\\' || u == ':');
            if (k >= cap - 1 || (!legal241(u) && u != '.' && !separator))
            {
                note250("Use letters, digits, a dash or underscore and a file extension.");
                return;
            }
            insert[k++] = u;
        }
    }
    if (n + k - (hi - lo) >= cap)
    {
        note250("File name is too long. Use 8.3 format.");
        return;
    }
    memmove(value + lo + k, value + hi, n - hi + 1);
    if (k)
        memcpy(value + lo, insert, k);
    sf.caret = sf.anchor = lo + k;
    sf.selected = -1;
}
static void select250(int i)
{
    if (i < 0 || i >= sf.nf)
        return;
    sf.selected = i;
    setName250(sf.images[i].label);
    reveal250(1, i / sf.cols);
}
static void popupAction250(int row)
{
    sf.menuOpen = 0;
    if (row >= 0 && row < sf.popup.count && sf.popup.rows[row].enabled)
        edit250(sf.popup.rows[row].arg, 0);
}
static void key250(unsigned c, int flags)
{
    int sc = flags & 255;
    if (sf.grab)
    {
        sf.grab = 0;
        sf.press = (tv_press242){0};
    }
    if (sf.menuOpen)
    {
        if (sc == 72 || sc == 80)
            sf.hot = WdmMenuNext243(&sf.popup, sf.hot, sc == 72 ? -1 : 1);
        else if (c == 13)
            popupAction250(sf.hot);
        else
        {
            sf.menuOpen = 0;
            if (c != 27)
                key250(c, flags);
        }
        return;
    }
    if (c == 27)
    {
        close250();
        return;
    }
    if (sf.modal)
    {
        if (c == 13)
            click250(0);
        return;
    }
    if (sc == 59)
    {
        sf.modal = TIPS250;
        return;
    }
    if (sf.folderOnly)
    {
        if (c == 13 && sf.focus <= NAME250)
        {
            accept250();
            return;
        }
        if (c == 9)
        {
            do
                sf.focus = (sf.focus + ((flags & 0x800) ? 6 : 1)) % 7;
            while (sf.focus == ICONS250);
            if (sf.focus == NAME250)
                field252(1);
            return;
        }
        if (c && !(c == ' ' && sf.focus >= SAVE250) && c != 13)
            field252(1);
    }
    if (c == 9)
    {
        int backwards = flags & 0x800;
        if (APP160_ROLE == 17)
        {
            if (sf.focus == NAME250 && sf.editDir && !backwards)
            {
                enterDirectory252();
                return;
            }
            if ((sf.focus == NAME250 && !sf.editDir && backwards) ||
                (sf.focus == ICONS250 && !backwards))
            {
                field252(1);
                return;
            }
            if (sf.focus == SAVE250 && backwards)
            {
                field252(0);
                return;
            }
        }
        sf.focus = (sf.focus + (backwards ? 6 : 1)) % 7;
        return;
    }
    if (c == (sf.loading ? 15u : 19u))
    {
        accept250();
        return;
    }
    if (c == 13 || (c == ' ' && sf.focus >= SAVE250))
    {
        if (sf.focus == NAME250 && sf.editDir)
            enterDirectory252();
        else if (sf.focus == TREE250)
            choose250(sf.cur, 1);
        else
            click250(high(0, sf.focus - SAVE250));
        return;
    }
    if (sf.focus < NAME250 && (sc == 72 || sc == 80 || sc == 75 || sc == 77 || sc == 71 ||
                               sc == 79 || sc == 73 || sc == 81))
    {
        int side = sf.focus, step = side ? sf.cols : 1;
        int n = side ? sf.nf : sf.nt, at = side ? sf.selected : sf.cur;
        if (!n)
            return;
        if (!side && (sc == 75 || sc == 77))
        {
            if (sf.nodes[at].expanded == (sc == 75))
                choose250(at, 1);
            else if (sc == 75 && sf.nodes[at].depth)
            {
                int j = at - 1;
                while (j > 0 && sf.nodes[j].depth >= sf.nodes[at].depth)
                    j--;
                choose250(j, 0);
            }
            return;
        }
        int delta = sc == 72   ? -step
                    : sc == 80 ? step
                    : sc == 75 ? -1
                    : sc == 77 ? 1
                    : sc == 71 ? -n
                    : sc == 79 ? n
                               : (sc == 73 ? -1 : 1) * step * visible250(side);
        int target = limit(at < 0 ? 0 : at + delta, 0, n - 1);
        if (side)
            select250(target);
        else
            choose250(target, 0);
        return;
    }
    if (c || sc == 83 || sf.focus == NAME250)
    {
        sf.focus = NAME250;
        edit250(c, flags);
    }
}
static int char250(int x)
{
    return limit(sf.scroll + (x - input250().x - 1) / 8, 0, length(entry252()));
}
static void pointer250(int x, int y, int op, int right, unsigned tick)
{
    if (x == -32768 && y == -32768)
    {
        sf.grab = 0;
        sf.press = (tv_press242){0};
        return;
    }
    if (sf.grab)
    {
        int g = sf.grab;
        if (op == MDI_UP)
            sf.grab = 0;
        if (g == BUTTON250)
        {
            if (TButtonEvent242(&sf.press, op, x, y))
                click250(sf.button);
        }
        else if (g == TITLE250)
        {
            sf.x = x - sf.dx;
            sf.y = y - sf.dy;
            layout250();
        }
        else if (g == GRIP250)
        {
            sf.split = x - sf.x - sf.dx;
            layout250();
        }
        else if (g == EDIT250)
            sf.caret = char250(x);
        else
        {
            int side = g - SCROLL250, len, travel;
            thumb250(side, &len, &travel);
            sf.top[side] =
                limit((y - sf.dy - pane250(side).y - 18) * maximum250(side) / high(1, travel), 0,
                      maximum250(side));
        }
        return;
    }
    if (sf.menuOpen)
    {
        int item = -1;
        for (int i = 0; i < sf.popup.count; i++)
        {
            WdmRow243 *r = sf.popup.rows + i;
            if (r->enabled && inside(x, y, r->x, r->y, r->w, r->h))
                item = i;
        }
        sf.hot = item;
        if (op == MDI_DOWN)
            popupAction250(item);
        return;
    }
    sf.wheelPane = hit250(pane250(0), x, y) ? 0 : hit250(pane250(1), x, y) ? 1 : -1;
    sf.hover = !sf.folderOnly && !sf.modal && inside(x, y, sf.x + sf.split - 3, sf.y + 55, 8, sf.body + 4);
    if (op != MDI_DOWN)
        return;
    int inDir = APP160_ROLE == 17 && hit250(directoryBox252(), x, y);
    if (right)
    {
        if (!sf.modal && (inDir || (!sf.folderOnly && hit250(input250(), x, y))))
        {
            field252(inDir);
            sf.menuOpen = 1;
            sf.mx = x;
            sf.my = y;
            sf.hot = -1;
        }
        return;
    }
    for (int i = 0; i < (sf.modal ? (sf.modal == TIPS250 ? 1 : 2) : 4); i++)
    {
        tv_rect a = btn250(i);
        if (hit250(a, x, y))
        {
            sf.button = i;
            sf.grab = BUTTON250;
            sf.press.bounds = a;
            TButtonEvent242(&sf.press, op, x, y);
            return;
        }
    }
    if (sf.modal)
        return;
    if (inside(x, y, sf.x + sf.w - 24, sf.y + 5, 18, 17))
    {
        close250();
        return;
    }
    if (inside(x, y, sf.x + 3, sf.y + 3, sf.w - 6, 21))
    {
        sf.grab = TITLE250;
        sf.dx = x - sf.x;
        sf.dy = y - sf.y;
        return;
    }
    if (sf.hover)
    {
        sf.grab = GRIP250;
        sf.dx = x - sf.x - sf.split;
        return;
    }
    if (inDir || (!sf.folderOnly && hit250(input250(), x, y)))
    {
        if (sf.editDir != inDir)
        {
            if (inDir)
                field252(1);
            else
                enterDirectory252();
            return;
        }
        int at = char250(x);
        if (sf.focus == NAME250 && sf.tick && tick - sf.tick <= 45 && abs(sf.dx - x) <= 4)
        {
            sf.anchor = 0;
            sf.caret = length(entry252());
            sf.tick = 0;
        }
        else
        {
            sf.caret = sf.anchor = at;
            sf.tick = tick;
            sf.dx = x;
            sf.grab = EDIT250;
        }
        sf.focus = NAME250;
        return;
    }
    for (int side = 0; side < (sf.folderOnly ? 1 : 2); side++)
    {
        tv_rect a = pane250(side);
        if (!hit250(a, x, y))
            continue;
        sf.focus = side;
        if (x >= a.x + a.w - 18)
        {
            int sz, travel, t = thumb250(side, &sz, &travel), d = 0;
            if (y < a.y + 18)
                d = -1;
            else if (y >= a.y + a.h - 18)
                d = 1;
            else if (y < t)
                d = -visible250(side);
            else if (y >= t + sz)
                d = visible250(side);
            else
            {
                sf.grab = SCROLL250 + side;
                sf.dy = y - t;
            }
            sf.top[side] = limit(sf.top[side] + d, 0, maximum250(side));
            return;
        }
        if (!side)
        {
            int row = (y - a.y - 2) / 20;
            if (row >= sf.rows || row + sf.top[0] >= sf.nt)
                return;
            row += sf.top[0];
            choose250(row, x < a.x + 18 + low(sf.nodes[row].depth * 12, a.w - 92));
        }
        else
        {
            int row = (y - a.y - 3) / 55, col = (x - a.x - 2) / ((a.w - 20) / sf.cols);
            if (row < visible250(1) && col < sf.cols)
            {
                int index = (row + sf.top[1]) * sf.cols + col;
                if (index >= sf.nf)
                    return;
                int twice = sf.loading && sf.selected == index && sf.iconTick &&
                            tick - sf.iconTick <= 45 && abs(sf.dx - x) <= 4 && abs(sf.dy - y) <= 4;
                select250(index);
                sf.focus = sf.loading ? ICONS250 : NAME250;
                sf.iconTick = twice ? 0 : tick;
                sf.dx = x;
                sf.dy = y;
                if (twice)
                    accept250();
            }
        }
        return;
    }
}

static int dialogInput252(panel159_wire *p)
{
    if (p->op == MDI_DOWN && p->a == ~0u)
    {
        close250();
        return 1;
    }
    if (W < 356 || H < 348)
    {
        if (p->op == MDI_KEY && p->a == 27)
            close250();
        return 1;
    }
    if (p->op == MDI_KEY)
        key250(p->a, p->b);
    else if (p->op == MDI_WHEEL)
    {
        if (!sf.modal && !sf.menuOpen)
        {
            int side = sf.folderOnly ? 0 : sf.wheelPane >= 0 ? sf.wheelPane : sf.focus != TREE250;
            sf.top[side] = limit(sf.top[side] - limit((int)p->a, -32, 32) * 2, 0, maximum250(side));
        }
    }
    else
        pointer250((int16_t)p->a, (int16_t)(p->a >> 16), p->op, p->b == ~0u, p->b);
    return 1;
}
