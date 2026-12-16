/* Byte offsets in the original file. Formatting never enters the disk buffer.
   LF, CR and CRLF remain intact. One empty line follows a final newline. */
enum
{
    CODE_ADVANCE243 = 8,
    CODE_HEIGHT243 = 16,
    CODE_PLAIN243 = 0,
    CODE_BOLD243 = 1,
    CODE_COMMENT243 = 2,
    CODE_CALL249 = 3,
    CODE_INACTIVE265 = 4,
    CODE_GRAY265 = 0x7bef,
    CODE_GREEN248 = 0x0440 /* RGB565 green on white. */
};
#define starts246 (edit241.starts)
#define attrs246 (edit241.attrs)
static unsigned char *saved246;
static int savedCapacity261;
static char shared246[sizeof out->panel.lines];
static struct
{
    int anchor, lineCount, widest, show, preferred, crlf;
    Rect frame;
    int gutter, dragAxis, offset;
    Bar242 bar[2];
} codes246[SLOTS246];
#define code243 (codes246[slot246])
static int is_word243(unsigned c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
}
static int keyword_style249(int start, int n)
{
    static const char do249[] = "DO", with249[] = "WITH";
    static const char *const words[] = {"CLASS",  "OF",       "FORM",  "ENDCLASS",  "PUSHBUTTON",
                                        with249,  "ENDWITH",  "THIS",  "PROCEDURE", "FUNCTION",
                                        "RETURN", "EXIT",     "BREAK", "IF",        "ELSE",
                                        "ENDIF",  "TRY",      "CATCH", "FINALLY",   "ENDTRY",
                                        "WHILE",  "ENDWHILE", "FOR",   "TO",        "STEP",
                                        "ENDFOR", do249, "LOCAL", ".NOT.", ".T.", ".F.", ".AND.",    ".XOR.", ".OR."};
    if (n < 2 || n > 10)
        return 0;
    for (unsigned k = 0; k < sizeof words / sizeof *words; k++)
    {
        const char *s = words[k];
        int i = 0;
        while (i < n && s[i])
        {
            int c = edit241.data[start + i];
            if (c >= 'a' && c <= 'z')
                c -= 32;
            if (c != s[i])
                break;
            i++;
        }
        if (i == n && !s[i])
            return s == do249 || s == with249 ? CODE_CALL249 : CODE_BOLD243;
    }
    return 0;
}
static void lex243(int first, int stop)
{
    unsigned char *b = edit241.data;
    for (int i = first; i < stop;)
    {
        int a = i, c = b[i++], d = b[i], style = CODE_PLAIN243;
        if ((c == '/' && d == '/') || (c == '*' && d == '*') ||
            (c == '&' && d == '&' && !condition_line266(b, 0, 0, a)))
        {
            style = CODE_COMMENT243;
            while (i < edit241.n && b[i] != 10 && b[i] != 13)
                i++;
        }
        else if (c == '/' && d == '*')
        {
            style = CODE_COMMENT243;
            i++;
            while (i < edit241.n)
            {
                if (b[i] == '*' && b[i + 1] == '/')
                {
                    i += 2;
                    break;
                }
                i++;
            }
        }
        else if (c == 39 || c == 34)
        {
            while (i < edit241.n && b[i] != 10 && b[i] != 13)
            {
                if (b[i++] == c)
                {
                    if (b[i] == c)
                        i++;
                    else
                        break;
                }
            }
        }
        else if (is_word243(c))
        {
            while (is_word243(b[i]))
                i++;
            style = keyword_style249(a, i - a);
        }
        else if (c == '.')
        {
            int j = i;
            while (j < edit241.n && j - i < 3 && is_word243(b[j]))
                j++;
            if (b[j] == '.' && keyword_style249(a, j - a + 1))
            {
                style = CODE_BOLD243;
                i = j + 1;
            }
        }
        while (a < i)
            attrs246[a++] = style;
    }
}
static int end243(int line)
{
    int n = starts246[line + 1];
    if (n > starts246[line] && edit241.data[n - 1] == 10)
        n--;
    if (n > starts246[line] && edit241.data[n - 1] == 13)
        n--;
    return n;
}
static int line243(int pos)
{
    int lo = 0, hi = code243.lineCount;
    while (lo + 1 < hi)
    {
        int mid = (lo + hi) / 2;
        if (starts246[mid] <= pos)
            lo = mid;
        else
            hi = mid;
    }
    return lo;
}
static void branches_gui265(void)
{
    ++edit241.sources.generation;
    branches265 s = {.includes=&edit241.sources, .data = edit241.data, .frame = {.active = 1}};
    attrs246[edit241.n] = CODE_PLAIN243;
    for (int ln = 0; ln < code243.lineCount; ++ln)
    {
        int a = starts246[ln], end = end243(ln);
        int block = a && attrs246[a - 1] == CODE_COMMENT243;
        if (!inactive265(&s,a,end,block)) continue;
        /* Preserve the lexer's block-comment state on embedded newlines.
           Mark empty lines too so typing there inherits the inactive style. */
        while (a < end) attrs246[a++] = CODE_INACTIVE265;
        if (attrs246[end] != CODE_COMMENT243) attrs246[end] = CODE_INACTIVE265;
    }
#if APP160_ROLE == 17
    prune266(&edit241.sources);
#endif
}
static int control_line265(const unsigned char *v, int start, int end)
{
    if (!start && end >= 3 && v[0] == 0xef && v[1] == 0xbb && v[2] == 0xbf) start = 3;
    while (start < end && (v[start] == ' ' || v[start] == 9)) ++start;
    while (end > start && (v[end-1] == ' ' || v[end-1] == 9)) --end;
    return start < end && (v[start] == '#' || v[end-1] == 92);
}
static void index243(int initial)
{
    if (initial)
    {
        /* Replacing the complete document invalidates all WFM offsets. */
#if APP160_ROLE == 17
        if (edit241.design)
            leave273();
#endif
        code243.anchor = 0;
        code243.dragAxis = -1;
        code243.crlf = 0;
    }
    code243.lineCount = 1;
    starts246[0] = 0;
    code243.widest = 0;
    code243.preferred = -1;
    code243.show = 1;
    for (int i = 0; i < edit241.n;)
    {
        int c = edit241.data[i++];
        if (c == 13 || c == 10)
        {
            if (c == 13 && edit241.data[i] == 10)
            {
                i++;
                if (initial && code243.lineCount == 1)
                    code243.crlf = 1;
            }
            starts246[code243.lineCount++] = i;
        }
    }
    starts246[code243.lineCount] = edit241.n;
    for (int i = 0; i < code243.lineCount; i++)
        code243.widest = max(code243.widest, end243(i) - starts246[i]);
    if (edit241.cat < 2)
    {
        lex243(0, edit241.n);
        branches_gui265();
    }
}
static void bind246(int id)
{
    if (!document246(id))
        return;
    slot246 = id - DOC246;
}
static void remember246(int at, int removed, const unsigned char *src, int added)
{
    History246 *h = &history246;
    if (h->clean > h->cursor)
        h->clean = -1;
    h->count = h->cursor;
    int offset = 0;
    if (h->count)
    {
        Change246 *last = &h->change[h->count - 1];
        offset = last->offset + last->removed + last->added;
    }
    /* Keep a rolling history for ordinary edits. A single large operation
       can exceed the normal history budget and remains undoable. */
    int limitBytes = max(262144, removed + added);
    if (!grow261((void **)&h->bytes, &h->capacity, min(limitBytes, offset + removed + added), 1))
    {
        h->cursor = h->count = 0;
        h->clean = -1;
        status("Edit applied without undo history due to low memory.");
        return;
    }
    while (h->count >= 128 || offset + removed + added > limitBytes)
    {
        int cut = h->change[0].removed + h->change[0].added;
        offset -= cut;
        bytes242(h->bytes, h->bytes + cut, offset);
        h->count--;
        for (int i = 0; i < h->count; i++)
        {
            h->change[i] = h->change[i + 1];
            h->change[i].offset -= cut;
        }
        if (h->clean >= 0)
            h->clean--;
    }
    h->change[h->count++] = (Change246){at, removed, added, offset, edit241.pos, code243.anchor};
    bytes242(h->bytes + offset, edit241.data + at, removed);
    if (added)
        bytes242(h->bytes + offset + removed, src, added);
    h->cursor = h->count;
}
static void replace_raw246(int a, int b, const unsigned char *src, int len)
{
    if (!len && a == b)
        return;
    unsigned char *v = edit241.data;
    int delta = len - (b - a);
    int ln = edit241.pixel ? 0 : line243(a);
    int start = edit241.pixel ? 0 : starts246[ln];
    int end = edit241.pixel ? 0 : end243(ln);
    int single = !edit241.pixel && b <= end && !breaks261(src, len);
    /* Deleting all text between a lone CR and a lone LF joins two breaks. */
    if (single && !len && a > 0 && v[a - 1] == 13 && v[b] == 10)
        single = 0;
    /* A multiline comment marks its embedded newlines. If the affected
       line intersects such a comment, rebuild the complete lexical state. */
    if (single && edit241.cat < 2 &&
        ((start && attrs246[start - 1] == CODE_COMMENT243) ||
         (end < edit241.n && attrs246[end] == CODE_COMMENT243)))
        single = 0;
    /* Both creating and removing a directive can change the entire suffix. */
    if (single && edit241.cat < 2 &&
        (control_line265(v,start,end) || (ln && control_line265(v,starts246[ln-1],end243(ln-1)))))
        single = 0;
    int inactive = single && edit241.cat < 2 && attrs246[start] == CODE_INACTIVE265;
    if (delta)
        memmove(v + a + len, v + b, edit241.n - b + 1);
    if (len)
        bytes242(v + a, src, len);
    edit241.n += delta;
    code243.anchor = edit241.pos = a + len;
    edit241.dirty = 1;
    if (edit241.pixel)
        return;
    if (single && edit241.cat < 2 && control_line265(v,start,end+delta)) single = 0;
    if (single && edit241.cat < 2)
        for (int i = start; i + 1 < end + delta; i++)
            if (v[i] == '/' && v[i + 1] == '*')
            {
                single = 0;
                break;
            }
    if (!single)
    {
        index243(0);
        return;
    }
    /* Ordinary typing reuses all other lines and their syntax colours. */
    if (delta)
        for (int i = ln + 1; i <= code243.lineCount; i++)
            starts246[i] += delta;
    if (edit241.cat < 2)
    {
        if (delta)
            memmove(attrs246 + end + delta, attrs246 + end, edit241.n - end - delta + 1);
        if (inactive)
            for (int i = start; i < end + delta; ++i) attrs246[i] = CODE_INACTIVE265;
        else
            lex243(start, end + delta);
    }
    if (delta < 0 && end - start == code243.widest)
    {
        code243.widest = 0;
        for (int i = 0; i < code243.lineCount; i++)
            code243.widest = max(code243.widest, end243(i) - starts246[i]);
    }
    else
        code243.widest = max(code243.widest, end + delta - start);
    code243.preferred = -1;
    code243.show = 1;
}
static int replace243(int a, int b, const unsigned char *src, int len)
{
    if (!len && a == b)
        return 0;
    int size = edit241.n - (b - a) + len;
    if (!space261(&edit241, size) ||
        !lines261(&edit241, code243.lineCount + breaks261(src, len) + 2))
        return 0;
    remember246(a, b - a, src, len);
    replace_raw246(a, b, src, len);
    return 1;
}
static void replay246(int redo)
{
    History246 *h = &history246;
    if (redo ? h->cursor >= h->count : !h->cursor)
        return;
    Change246 c = h->change[redo ? h->cursor++ : --h->cursor];
    if (redo)
        replace_raw246(c.pos, c.pos + c.removed, h->bytes + c.offset + c.removed, c.added);
    else
    {
        replace_raw246(c.pos, c.pos + c.added, h->bytes + c.offset, c.removed);
        edit241.pos = c.caret;
        code243.anchor = c.anchor;
    }
    edit241.dirty = h->cursor != h->clean;
}
static void scroll_code243(int axis, int delta)
{
    if (axis)
        edit241.left = limit(edit241.left + delta, 0, max(0, code243.widest + 1 - edit241.cols));
    else
        edit241.top = limit(edit241.top + delta, 0, max(0, code243.lineCount - edit241.rows));
    code243.show = 0;
}
static void text_input241(unsigned c, unsigned sc)
{
    int pos = edit241.pos, ln = line243(pos), lo = starts246[ln], hi = end243(ln);
    int a = min(pos, code243.anchor), b = max(pos, code243.anchor);
    unsigned char *v = edit241.data;
    int shift = cursorFlags & 8, ctrl = cursorFlags & 32;
    if (c == 1)
    {
        code243.anchor = 0;
        edit241.pos = edit241.n;
        code243.show = 1;
        code243.preferred = -1;
        return;
    }
    if (c == 3 || c == 24)
    {
        if (a == b)
            return;
        if (!grow261((void **)&saved246, &savedCapacity261, b - a + 1, 1))
            return;
        bytes242(saved246, v + a, b - a);
        saved246[b - a] = 0;
        copy(clipboard242, sizeof clipboard242, (const char *)saved246);
        copy(shared246, sizeof shared246, (const char *)saved246);
        copy((char *)out->panel.lines, sizeof out->panel.lines, shared246);
        out->panel.automatic = length(shared246);
        largeClip243 = (unsigned)(b - a) >= sizeof out->panel.lines;
        if (largeClip243)
            status(
                "Full selection in editor clipboard. Guest clipboard holds the first 575 bytes.");
        if (c == 24)
            replace243(a, b, 0, 0);
        return;
    }
    if (c == 22)
    {
        const unsigned char *s = (unsigned char *)out->panel.lines;
        if (largeClip243 && (!*s || equal((const char *)s, shared246)))
            s = saved246;
        else if (!*s)
            s = (const unsigned char *)clipboard242;
        else
            largeClip243 = 0;
        int size = length((const char *)s);
        if (size)
            replace243(a, b, s, size);
        return;
    }
    if (c == 8 || sc == 0x53)
    {
        if (a == b)
        {
            if (c == 8 && a > 0)
            {
                a--;
                if (a > 0 && v[a] == 10 && v[a - 1] == 13)
                    a--;
            }
            if (sc == 0x53 && b < edit241.n)
            {
                if (v[b] == 13 && v[b + 1] == 10)
                    b++;
                b++;
            }
        }
        replace243(a, b, 0, 0);
        return;
    }
    if (c == 13 || c == 9 || (c >= 32 && c <= 126))
    {
        unsigned char s[4] = {' ', ' ', ' ', ' '};
        int size = 1;
        if (c == 9)
            size = 4 - (pos - lo) % 4;
        else if (c == 13)
        {
            s[0] = 10;
            if (code243.crlf)
            {
                s[0] = 13;
                s[1] = 10;
                size = 2;
            }
        }
        else
            s[0] = c;
        replace243(a, b, s, size);
        return;
    }
    int vertical = sc == 0x48 || sc == 0x50 || sc == 0x49 || sc == 0x51;
    if (vertical)
    {
        int delta = (sc == 0x48 || sc == 0x49 ? -1 : 1) *
                    (sc == 0x49 || sc == 0x51 ? max(1, edit241.rows - 1) : 1);
        if (code243.preferred < 0)
            code243.preferred = pos - lo;
        int next = limit(ln + delta, 0, code243.lineCount - 1);
        pos = min(end243(next), starts246[next] + code243.preferred);
    }
    else
    {
        code243.preferred = -1;
        if (sc == 0x47)
            pos = ctrl ? 0 : lo;
        else if (sc == 0x4f)
            pos = ctrl ? edit241.n : hi;
        else if (sc == 0x4b)
        {
            if (a != b && !shift)
                pos = a;
            else if (pos)
            {
                pos--;
                if (pos && v[pos] == 10 && v[pos - 1] == 13)
                    pos--;
            }
        }
        else if (sc == 0x4d)
        {
            if (a != b && !shift)
                pos = b;
            else if (pos < edit241.n)
            {
                if (v[pos] == 13 && v[pos + 1] == 10)
                    pos++;
                pos++;
            }
        }
        else
            return;
    }
    edit241.pos = pos;
    if (!shift)
        code243.anchor = pos;
    code243.show = 1;
}
static void code_bar243(int x, int y, int lengthPx, int axis, int value, int total, int visible)
{
    Bar242 *s = &code243.bar[axis];
    if (lengthPx < 48)
        return;
    int track = lengthPx - 36;
    s->range = max(0, total - visible);
    s->size = s->range ? min(track, max(15, track * visible / total)) : track;
    s->travel = track - s->size;
    s->y = (axis ? x : y) + 18;
    int offset = 0;
    if (s->range)
    {
        /* Find floor(value * travel / range) without 32-bit overflow. */
        int remainder = 0;
        for (int i = 0; i < s->travel; i++)
        {
            remainder += value;
            if (remainder >= s->range)
            {
                offset++;
                remainder -= s->range;
            }
        }
    }
    s->thumb = s->y + offset;
    box(x, y, axis ? lengthPx : 18, axis ? 18 : lengthPx, PAPER, 2);
    arrow243(x, y, TEXT_BAR243, 2 * axis, axis, -1);
    arrow243(x + (axis ? lengthPx - 18 : 0), y + (axis ? 0 : lengthPx - 18), TEXT_BAR243,
             2 * axis + 1, axis, 1);
    hit(x + (axis ? 18 : 0), y + (axis ? 0 : 18), axis ? track : 18, axis ? 18 : track,
        TEXT_TRACK243, axis);
    int a = axis ? s->thumb : x + 1, b = axis ? y + 1 : s->thumb;
    box(a, b, axis ? s->size : 16, axis ? 16 : s->size, FACE, code243.dragAxis == axis ? 2 : 1);
    if (s->range)
        hit(a, b, axis ? s->size : 16, axis ? 16 : s->size, TEXT_THUMB243, axis);
}
static void code_text243(int x, int y, const char *s, int ink, int bold)
{
    while (*s && x < clip.x)
    {
        s++;
        x += CODE_ADVANCE243;
    }
    unsigned before = out->count;
    label(x, y, length(s) * CODE_ADVANCE243, s, ink);
    if (before < out->count)
        out->items[before].style |= bold ? 0xc000 : 0x4000;
}
static void draw_code243(int x, int y, int w, int h)
{
    if (w < 110 || h < 68)
        return;
    char num[12];
    digits(num, code243.lineCount);
    int gutter = 12 + max(2, length(num)) * CODE_ADVANCE243;
    int tw = w - 22, th = h - 22;
    int row = line243(edit241.pos), col = edit241.pos - starts246[row];
    /* Keep a visible caret in view while resizing, but preserve an
       independently scrolled viewport when the caret was off-screen. */
    if ((code243.frame.w != tw || code243.frame.h != th) && row >= edit241.top &&
        row < edit241.top + edit241.rows && col >= edit241.left &&
        col < edit241.left + edit241.cols)
        code243.show = 1;
    int rows = edit241.rows = max(1, (th - 4) / 16),
        cols = edit241.cols = max(1, (tw - gutter - 10) / CODE_ADVANCE243);
    code243.frame = (Rect){x + 2, y + 2, tw, th};
    code243.gutter = gutter;
    edit241.ox = x + gutter + 8;
    edit241.oy = y + 4;
    if (code243.show)
    {
        edit241.top = limit(edit241.top, row - rows + 1, row);
        edit241.left = limit(edit241.left, col - cols + 1, col);
    }
    scroll_code243(0, 0);
    scroll_code243(1, 0);
    box(x, y, w, h, WHITE, 2);
    fill(x + 2, y + 2, gutter, th, PAPER);
    hit(x + 2, y + 2, tw, th, EDIT_POS, -1);
    for (int j = 0; j < rows; j++)
    {
        int ln = edit241.top + j;
        if (ln >= code243.lineCount)
            break;
        int t = edit241.oy + j * 16, start = starts246[ln], end = end243(ln);
        if (ln == row)
            fill(x + 2, t, tw, 16, 0xdedc);
        digits(num, ln + 1);
        code_text243(x + gutter - 4 - length(num) * CODE_ADVANCE243, t, num,
                     ln == row ? INK : SHADOW, 0);
        int begin = start + edit241.left, stop = min(end, begin + cols);
        int a = max(begin, min(edit241.pos, code243.anchor)),
            b = min(stop, max(edit241.pos, code243.anchor));
        /* A selected line break remains visible on an empty line. */
        int eol = end < edit241.n && begin <= end && stop == end &&
                  min(edit241.pos, code243.anchor) <= end && max(edit241.pos, code243.anchor) > end;
        if (a < b || eol)
            fill(edit241.ox + (a - begin) * 8, t, min(cols - (a - begin), b - a + eol) * 8, 16, 0x961f);
        for (int at = begin; at < stop;)
        {
            char str[112];
            int styled = edit241.cat < 2 && out->count < MDI_COMMANDS - 320;
            int style = styled ? attrs246[at] : 0;
            int k = at;
            while (k < stop && k - at < 110 && (!styled || attrs246[k] == style))
            {
                unsigned ch = edit241.data[k];
                str[k - at] = ch == 9 ? ' ' : ch >= 32 && ch < 127 ? ch : '?';
                k++;
            }
            str[k - at] = 0;
            code_text243(edit241.ox + (at - begin) * 8, t, str,
                         style == CODE_INACTIVE265 ? CODE_GRAY265 :
                         style == CODE_COMMENT243 ? CODE_GREEN248 : INK,
                         style == CODE_BOLD243 || style == CODE_CALL249);
            at = k;
        }
        if (ln == row && col >= edit241.left && col < edit241.left + cols)
            fill(edit241.ox + (col - edit241.left) * 8, t + 1, 1, 14, INK);
    }
    fill(x + gutter + 2, y + 2, 2, th, SHADOW);
    code_bar243(x + w - 20, y + 2, th, 0, edit241.top, code243.lineCount, rows);
    code_bar243(x + 2, y + h - 20, tw, 1, edit241.left, code243.widest + 1, cols);
    fill(x + w - 20, y + h - 20, 18, 18, FACE);
}
/* Capture belongs to the originating MDI child, not whichever editor
   happened to be painted last. Keep the anchor fixed until button-up. */
static int selecting259, selectX259, selectY259;
static void selectPoint259(int x, int y, int extend)
{
    selectX259 = x;
    selectY259 = y;
    int row = limit((y - edit241.oy) / CODE_HEIGHT243, 0, edit241.rows - 1);
    int ln = min(edit241.top + row, code243.lineCount - 1);
    int col = edit241.left + limit((x - edit241.ox + 4) / CODE_ADVANCE243, 0, edit241.cols);
    if (!extend && x < edit241.ox)
        col = 0;
    edit241.pos = min(end243(ln), starts246[ln] + col);
    if (!extend)
        code243.anchor = edit241.pos;
    code243.preferred = -1;
    code243.show = 0;
}
static void code_point243(int x, int y)
{
    selectPoint259(x, y, 0);
    selecting259 = active;
    code243.show = 1;
}
static void selectionEvent259(int op, int x, int y)
{
    if (active != selecting259 || (x == -32768 && y == -32768))
    {
        selecting259 = 0;
        return;
    }
    int oldTop = edit241.top, oldLeft = edit241.left;
    if (op == MDI_MOVE)
    {
        Rect r = intersect(code243.frame, view);
        if (y < r.y || y >= r.y + r.h)
            scroll_code243(0, y < r.y ? -1 : 1);
        if (x < r.x || x >= r.x + r.w)
            scroll_code243(1, x < r.x ? -2 : 2);
    }
    if (x != selectX259 || y != selectY259 || oldTop != edit241.top || oldLeft != edit241.left)
        selectPoint259(x, y, 1);
    if (op == MDI_UP)
        selecting259 = 0;
}
static void code_scroll_event243(int action, int arg, int x, int y)
{
    if (action == TEXT_BAR243)
    {
        scroll_code243(arg / 2, arg % 2 ? 1 : -1);
        return;
    }
    Bar242 *s = &code243.bar[arg];
    int pos = arg ? x : y;
    if (action == TEXT_THUMB243)
    {
        code243.dragAxis = arg;
        code243.offset = pos - s->thumb;
        return;
    }
    scroll_code243(arg, (pos < s->thumb ? -1 : 1) * (arg ? edit241.cols : edit241.rows));
}
#if APP160_ROLE == 17
static void design_thumb273(int axis, int value);
#endif
static void code_drag243(int op, int x, int y)
{
    int axis = code243.dragAxis;
    Bar242 *s = &code243.bar[axis];
    if (s->travel > 0)
    {
        int p = limit((axis ? x : y) - code243.offset - s->y, 0, s->travel);
        int val = p * (s->range / s->travel) + (p * (s->range % s->travel) + s->travel / 2) / s->travel;
#if APP160_ROLE == 17
        if (edit241.design)
            design_thumb273(axis, val);
        else
#endif
        if (axis)
            edit241.left = val;
        else
            edit241.top = val;
        code243.show = 0;
    }
    if (op == MDI_UP)
        code243.dragAxis = -1;
}
