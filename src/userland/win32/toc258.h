/* HELP.EXE contents panel. TOC storage is separate from the MO mapping,
 * so splitting lines never changes catalog keys or compressed data. */
typedef struct
{
    const char *label, *name;
    int page, parent;
    unsigned char depth, branch, open, hit, visible, saved;
} Topic258;
static Topic258 *topics258;
static int *rows258;
static char *lines258;
static int topicsN258, rowsN258, top258, selected258 = -1;
static int treeFocus258, filterFocus258, splitDrag258, down258, thumbDrag258;
static int iconDown258, preferred258 = 229, selectFilter258;
static char filter258[96];
enum { ROW258 = 23, TREE_Y258 = 91 };

static int paneSize258(void)
{
    return limit(preferred258, 105, max254(105, W - 175));
}
static int capacity258(void)
{
    return max254(1, (H - 26 - TREE_Y258) / ROW258);
}
static int lastTop258(void)
{
    return max254(0, rowsN258 - capacity258());
}
static int fold258(int c)
{
    return c >= 192 && c <= 222 && c != 215 ? c + 32 : lower254(c);
}
static int matches258(const char *s)
{
    while (*s)
    {
        const char *p = s, *q = filter258;
        while (*p && *q)
        {
            if (fold258(code254(&p)) != fold258(code254(&q)))
                break;
            if (!*q)
                return 1;
        }
        code254(&s);
    }
    return 0;
}
static void visible258(void)
{
    rowsN258 = 0;
    for (int i = topicsN258 - 1; i >= 0; --i)
    {
        Topic258 *t = topics258 + i;
        if (!*filter258 || matches258(t->label) || matches258(t->name))
            t->hit = 1;
        if (t->hit && t->parent >= 0)
            topics258[t->parent].hit = 1;
    }
    for (int i = 0; i < topicsN258; ++i)
    {
        Topic258 *t = topics258 + i;
        t->visible = t->hit && (t->parent < 0 ||
            (topics258[t->parent].visible && topics258[t->parent].open));
        t->hit = 0;
        if (t->visible)
            rows258[rowsN258++] = i;
    }
    top258 = limit(top258, 0, lastTop258());
}
static void filterChanged258(int hadFilter)
{
    for (int i = 0; i < topicsN258; ++i)
    {
        Topic258 *t = topics258 + i;
        if (!hadFilter)
            t->saved = t->open;
        t->open = *filter258 ? 1 : t->saved;
    }
    top258 = 0;
    visible258();
}
static void sync258(void)
{
    int found = -1;
    if (selected258 >= 0 && topics258[selected258].page == page254)
        found = selected258;
    else
        for (int i = 0; i < topicsN258; ++i)
            if (topics258[i].page == page254)
            {
                found = i;
                break;
            }
    selected258 = found;
    if (found < 0)
        return;
    if (*filter258 && !topics258[found].visible)
    {
        filter258[0] = 0;
        filterChanged258(1);
    }
    for (int p = topics258[found].parent; p >= 0; p = topics258[p].parent)
        topics258[p].open = 1;
    visible258();
    for (int i = 0; i < rowsN258; i++)
        if (rows258[i] == found)
            top258 = limit(top258, max254(0, i - capacity258() + 1), i);
}
static void clearTree258(void)
{
    if (lines258)
        FREE247(lines258);
    if (topics258)
        FREE247(topics258);
    if (rows258)
        FREE247(rows258);
    lines258 = 0;
    topics258 = 0;
    rows258 = 0;
    selected258 = -1;
    top258 = rowsN258 = topicsN258 = pane258 = 0;
    filter258[0] = selectFilter258 = treeFocus258 = filterFocus258 = 0;
    down258 = splitDrag258 = thumbDrag258 = 0;
}
static int buildTree258(void)
{
    clearTree258();
    int toc = named258(&book, "index.toc", 0);
    unsigned cap = book.count;
    if (toc >= 0)
    {
        const char *raw = topic254(toc);
        if (book.compressed && prefix257(raw, "Z1:"))
            lines258 = inflateText257(raw + 3);
        else if (length(raw) <= 131072)
        {
            lines258 = ALLOC247(length(raw) + 1);
            if (lines258)
                memcpy(lines258, raw, length(raw) + 1);
        }
        if (!lines258)
            goto bad;
        cap = 1;
        for (const char *s = lines258; *s && cap < 16384; ++s)
            if (*s == '\n')
                cap++;
    }
    topics258 = ALLOC247(cap * sizeof *topics258);
    rows258 = ALLOC247(cap * sizeof *rows258);
    if (!topics258 || !rows258)
        goto bad;
    if (toc < 0)
    {
        /* Legacy files have no TOC. Keep their topics available as roots. */
        unsigned bytes = 0;
        for (unsigned i = 0; i < book.count; ++i)
            bytes += 2 * (length(id254(i)) + 1);
        lines258 = ALLOC247(bytes);
        if (!lines258)
            goto bad;
        char *out = lines258;
        for (unsigned i = 0; i < book.count; ++i)
        {
            const char *key = id254(i);
            if (!*key)
                continue;
            const char *title = title258(key);
            char *label = out;
            memcpy(out, title, length(title) + 1);
            out += length(title) + 1;
            const char *name = internal258(key);
            memcpy(out, name, length(name) + 1);
            topics258[topicsN258++] = (Topic258){label, out, (int)i, -1, 0, 0, 1, 0, 0, 0};
            out += length(out) + 1;
        }
    }
    else
    {
        int parents[64], depth = -1;
        char *next = lines258;
        while (*next)
        {
            char *s = next, *end = next;
            while (*end && *end != '\n')
                ++end;
            next = *end ? end + 1 : end;
            *end = 0;
            while (end > s && (end[-1] == '\r' || end[-1] == ' '))
                *--end = 0;
            if (!*s)
                continue;
            int spaces = 0;
            while (s[spaces] == ' ')
                ++spaces;
            if (spaces % 2 || spaces / 2 > depth + 1 || spaces >= 128 ||
                (unsigned)topicsN258 >= cap || end[-1] != '>')
                goto bad;
            depth = spaces / 2;
            char *label = s + spaces, *mark = label;
            while (*mark && *mark != '<')
                ++mark;
            if (mark == label || !*mark)
                goto bad;
            char *name = mark + 1;
            *--end = 0;
            while (mark > label && mark[-1] == ' ')
                --mark;
            *mark = 0;
            while (*name == ' ')
                ++name;
            while (end > name && end[-1] == ' ')
                *--end = 0;
            if (!*name)
                goto bad;
            int parent = depth ? parents[depth - 1] : -1;
            if (parent >= 0)
                topics258[parent].branch = 1;
            parents[depth] = topicsN258;
            int page = target258(name, label);
            topics258[topicsN258++] = (Topic258){label, name, page == toc ? -1 : page,
                                                 parent, (unsigned char)depth, 0, 1, 0, 0, 0};
        }
    }
    if (!topicsN258)
        goto bad;
    pane258 = paneSize258();
    visible258();
    sync258();
    return 1;
bad:
    clearTree258();
    return 0;
}

static int indent258(int index)
{
    return 11 + min254(15 * topics258[index].depth, pane258 - 87);
}
static int treeThumb258(int *height, int *travel)
{
    int track = H - 26 - TREE_Y258;
    *height = max254(13, track * capacity258() / max254(capacity258(), rowsN258));
    *travel = track - *height;
    return TREE_Y258 + *travel * top258 / max254(1, lastTop258());
}
static void treeIcon258(int x, int y, const Topic258 *t)
{
    if (t->branch)
    {
        fill254(x, y + 2, 11, 11, 0x606060);
        fill254(x + 1, y + 3, 9, 9, 0xffffff);
        fill254(x + 2, y + 7, 7, 1, 0);
        if (!t->open)
            fill254(x + 5, y + 4, 1, 7, 0);
        fill254(x + 15, y + 1, 7, 3, 0x885900);
        fill254(x + 15, y + 3, 15, 11, 0x885900);
        fill254(x + 16, y + 4, 13, 9, 0xffcb53);
        if (t->open)
            for (int j = 0; j < 8; j++)
                fill254(x + 18 - j / 3, y + 6 + j, 13, 1, j ? 0xffe994 : 0xb37e16);
    }
    else
    {
        fill254(x + 16, y, 12, 15, 0x385887);
        fill254(x + 17, y + 1, 10, 13, 0xf6faff);
        for (int j = 0; j < 3; j++)
            fill254(x + 19, y + 4 + 3 * j, 6, 1, 0x346ab0);
    }
}
static void drawTree258(void)
{
    if (!pane258)
        return;
    int edge = pane258 - 2;
    fill254(6, 61, edge - 6, H - 87, 0xffffff);
    bevel254(edge, 61, 8, H - 87, splitDrag258 != 0);
    for (int i = -2; i <= 2; i++)
        fill254(edge + 2, H / 2 + i * 4, 4, 1, 0x666666);
    bevel254(6, 61, edge - 6, 27, 1);
    fill254(8, 63, edge - 10, 23, selectFilter258 ? 0x000080 : 0xffffff);
    clipRight = edge - 5;
    const char *q = filter258;
    int width = 0;
    Style254 style = {0, 0, 0, 0, 0};
    while (*q)
        width += advance254(code254(&q), style);
    q = filter258;
    while (*q && width > edge - 24)
        width -= advance254(code254(&q), style);
    if (!*q && !filterFocus258)
        label254(13, 65, "Filter...", 0x707070);
    else
        label254(13, 65, q, selectFilter258 ? 0xffffff : 0);
    if (filterFocus258 && !selectFilter258)
        fill254(13 + width, 66, 1, 17, 0);
    clipRight = edge;
    if (lastTop258())
    {
        int height, travel, y = treeThumb258(&height, &travel);
        fill254(edge - 13, TREE_Y258, 13, H - 26 - TREE_Y258, 0xe6e6e6);
        bevel254(edge - 13, y, 13, height, thumbDrag258 != 0);
        clipRight -= 13;
    }
    if (!rowsN258)
        label254(13, TREE_Y258 + 3, "No matches", 0x666666);
    for (int r = 0; r < capacity258() && top258 + r < rowsN258; ++r)
    {
        int index = rows258[top258 + r], y = TREE_Y258 + r * ROW258;
        int x = indent258(index), active = selected258 == index;
        Topic258 *t = topics258 + index;
        if (active)
            fill254(7, y, clipRight - 7, ROW258, 0x000080);
        treeIcon258(x, y + 4, t);
        label254(x + 35, y + 2, t->label, active ? 0xffffff : t->page < 0 ? 0x888888 : 0x18202b);
    }
    clipRight = W - 4;
}
static void choose258(int index)
{
    int id = topics258[index].page;
    if (id < 0)
    {
        notice254 = "Topic not found in this catalog";
        return;
    }
    selected258 = index;
    if (id != page254 || scroll254)
        visit258(id);
    sync258();
}
static int treeKey258(unsigned c, unsigned sc)
{
    if (c == 6)
    {
        treeFocus258 = filterFocus258 = 1;
        selectFilter258 = !!*filter258;
        return 1;
    }
    if (!treeFocus258 || c == 15 || sc == 59 || sc == 63)
        return 0;
    if (c == 27)
    {
        if (*filter258)
        {
            filter258[0] = 0;
            filterChanged258(1);
        }
        else
            treeFocus258 = filterFocus258 = 0;
        selectFilter258 = 0;
        return 1;
    }
    if (filterFocus258)
    {
        if (c == 1)
            selectFilter258 = !!*filter258;
        else if (c == 13)
        {
            for (int i = 0; i < rowsN258; ++i)
            {
                Topic258 *t = topics258 + rows258[i];
                if (!*filter258 || matches258(t->label) || matches258(t->name))
                {
                    choose258(rows258[i]);
                    break;
                }
            }
        }
        else if (c == 8 || sc == 83 || (c >= 32 && c < 127))
        {
            int had = !!*filter258;
            unsigned n = selectFilter258 ? 0 : length(filter258);
            if (c == 8 || sc == 83)
                n = n ? n - 1 : 0;
            else if (n + 1 < sizeof filter258)
                filter258[n++] = c;
            filter258[n] = selectFilter258 = 0;
            filterChanged258(had);
        }
        else if (sc == 80)
            filterFocus258 = 0;
        return 1;
    }
    int row = 0;
    while (row < rowsN258 && rows258[row] != selected258)
        row++;
    if (sc == 72 || sc == 80)
    {
        if (rowsN258)
            choose258(rows258[row == rowsN258 ? 0 : limit(row + (sc == 72 ? -1 : 1), 0, rowsN258 - 1)]);
        return 1;
    }
    if (row < rowsN258 && (sc == 75 || sc == 77))
    {
        Topic258 *t = topics258 + selected258;
        if (sc == 75 && (!t->branch || !t->open) && t->parent >= 0)
            choose258(t->parent);
        else if (t->branch)
        {
            t->open = sc == 77;
            visible258();
        }
        return 1;
    }
    return 0;
}
static int treeMouse258(int op, int x, int y)
{
    int edge = pane258 - 2;
    if (splitDrag258)
    {
        preferred258 = limit(x - splitDrag258 + 3, 105, max254(105, W - 175));
        if (pane258 != preferred258)
        {
            pane258 = preferred258;
            layout254();
        }
        if (op == MDI_UP)
            splitDrag258 = 0;
        return 1;
    }
    if (thumbDrag258)
    {
        int size, travel;
        treeThumb258(&size, &travel);
        int delta = limit(y - TREE_Y258 - thumbDrag258 + 1, 0, travel);
        top258 = delta * lastTop258() / max254(1, travel);
        if (op == MDI_UP)
            thumbDrag258 = 0;
        return 1;
    }
    int inside = x >= 6 && x < edge && y >= TREE_Y258 && y < H - 26;
    int row = inside ? (y - TREE_Y258) / ROW258 : -1;
    int index = row >= 0 && row < capacity258() && row + top258 < rowsN258 ? rows258[top258 + row] : -1;
    int toggle = index >= 0 && topics258[index].branch &&
                 x >= indent258(index) - 3 && x < indent258(index) + 14;
    if (down258)
    {
        if (op == MDI_UP)
        {
            int apply = down258 == index + 1 && toggle == iconDown258;
            down258 = 0;
            if (apply && toggle)
            {
                topics258[index].open ^= 1;
                visible258();
            }
            else if (apply)
                choose258(index);
        }
        return 1;
    }
    if (op != MDI_DOWN)
        return 0;
    filterFocus258 = selectFilter258 = treeFocus258 = 0;
    if (x < 6 || y < 61 || y >= H - 26 || x >= edge + 8)
        return 0;
    if (x >= edge)
    {
        splitDrag258 = 1 + x - edge;
        return 1;
    }
    treeFocus258 = 1;
    if (y < TREE_Y258)
        filterFocus258 = 1;
    else if (lastTop258() && x >= edge - 13)
    {
        int size, travel, start = treeThumb258(&size, &travel);
        if (y >= start && y < start + size)
            thumbDrag258 = 1 + y - start;
        else
            top258 = limit(top258 + (y < start ? -1 : 1) * capacity258(), 0, lastTop258());
    }
    else if (index >= 0)
    {
        down258 = index + 1;
        iconDown258 = toggle;
    }
    return 1;
}
