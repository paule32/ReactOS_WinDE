/* Byte offsets in the original file. Formatting never enters the disk buffer.
   LF, CR and CRLF remain intact. One empty line follows a final newline. */
enum
{
    CODE_ADVANCE243 = 8,
    CODE_HEIGHT243 = 16,
    CODE_PLAIN243 = 0,
    CODE_BOLD243 = 1,
    CODE_COMMENT243 = 2
};
static struct
{
    int anchor, lineCount, starts[EDIT_CAP241 + 2], widest, show, preferred, crlf;
    unsigned char attrs[EDIT_CAP241];
    unsigned char saved[EDIT_CAP241 + 1];
    char shared[sizeof out->panel.lines];
    Rect frame;
    int gutter, dragAxis, offset;
    Bar242 bar[2];
} code243;
static int is_word243(unsigned c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
}
static int keyword243(int start, int n)
{
    static const char *const words[] = {"CLASS",  "OF",       "FORM",  "ENDCLASS",  "PUSHBUTTON",
                                        "WITH",   "ENDWITH",  "THIS",  "PROCEDURE", "FUNCTION",
                                        "RETURN", "EXIT",     "BREAK", "IF",        "ELSE",
                                        "ENDIF",  "TRY",      "CATCH", "FINALLY",   "ENDTRY",
                                        "WHILE",  "ENDWHILE", "FOR",   "TO",        "STEP",
                                        "ENDFOR", ".AND.",    ".XOR.", ".OR."};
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
            return 1;
    }
    return 0;
}
static void lex243(void)
{
    unsigned char *b = edit241.data;
    for (int i = 0; i < edit241.n;)
    {
        int a = i, c = b[i++], d = b[i], style = CODE_PLAIN243;
        if ((c == '/' && d == '/') || (c == '*' && d == '*') || (c == '&' && d == '&'))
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
            if (keyword243(a, i - a))
                style = CODE_BOLD243;
        }
        else if (c == '.')
        {
            int j = i;
            while (j < edit241.n && j - i < 3 && is_word243(b[j]))
                j++;
            if (b[j] == '.' && keyword243(a, j - a + 1))
            {
                style = CODE_BOLD243;
                i = j + 1;
            }
        }
        while (a < i)
            code243.attrs[a++] = style;
    }
}
static int end243(int line)
{
    int n = code243.starts[line + 1];
    if (n > code243.starts[line] && edit241.data[n - 1] == 10)
        n--;
    if (n > code243.starts[line] && edit241.data[n - 1] == 13)
        n--;
    return n;
}
static int line243(int pos)
{
    int lo = 0, hi = code243.lineCount;
    while (lo + 1 < hi)
    {
        int mid = (lo + hi) / 2;
        if (code243.starts[mid] <= pos)
            lo = mid;
        else
            hi = mid;
    }
    return lo;
}
static void index243(int initial)
{
    if (initial)
    {
        code243.anchor = 0;
        code243.dragAxis = -1;
        code243.crlf = 0;
    }
    code243.lineCount = 1;
    code243.starts[0] = 0;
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
            code243.starts[code243.lineCount++] = i;
        }
    }
    code243.starts[code243.lineCount] = edit241.n;
    for (int i = 0; i < code243.lineCount; i++)
        code243.widest = max(code243.widest, end243(i) - code243.starts[i]);
    if (selected < 2)
        lex243();
}
static void replace243(int a, int b, const unsigned char *src, int len)
{
    if (len > EDIT_CAP241 - (edit241.n - (b - a)))
    {
        status("64 KiB limit reached. Text unchanged.");
        return;
    }
    if (!len && a == b)
        return;
    unsigned char *v = edit241.data;
    int delta = len - (b - a);
    if (delta > 0)
        for (int i = edit241.n; i >= b; i--)
            v[i + delta] = v[i];
    if (delta < 0)
        for (int i = b; i <= edit241.n; i++)
            v[i + delta] = v[i];
    for (int i = 0; i < len; i++)
        v[a + i] = src[i];
    edit241.n += delta;
    code243.anchor = edit241.pos = a + len;
    edit241.dirty = 1;
    index243(0);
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
    int pos = edit241.pos, ln = line243(pos), lo = code243.starts[ln], hi = end243(ln);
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
        bytes242(code243.saved, v + a, b - a);
        code243.saved[b - a] = 0;
        copy(clipboard242, sizeof clipboard242, (const char *)code243.saved);
        copy(code243.shared, sizeof code243.shared, (const char *)code243.saved);
        copy((char *)out->panel.lines, sizeof out->panel.lines, code243.shared);
        out->panel.automatic = length(code243.shared);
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
        if (largeClip243 && (!*s || equal((const char *)s, code243.shared)))
            s = code243.saved;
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
        pos = min(end243(next), code243.starts[next] + code243.preferred);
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
    s->thumb = s->y + (s->range ? value * s->travel / s->range : 0);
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
    int row = line243(edit241.pos), col = edit241.pos - code243.starts[row];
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
        int t = edit241.oy + j * 16, start = code243.starts[ln], end = end243(ln);
        if (ln == row)
            fill(x + 2, t, tw, 16, 0xdedc);
        digits(num, ln + 1);
        code_text243(x + gutter - 4 - length(num) * CODE_ADVANCE243, t, num,
                     ln == row ? INK : SHADOW, 0);
        int begin = start + edit241.left, stop = min(end, begin + cols);
        int a = max(begin, min(edit241.pos, code243.anchor)),
            b = min(stop, max(edit241.pos, code243.anchor));
        if (a < b)
            fill(edit241.ox + (a - begin) * 8, t, (b - a) * 8, 16, 0x961f);
        for (int at = begin; at < stop;)
        {
            char str[112];
            int style = selected < 2 ? code243.attrs[at] : 0;
            int k = at;
            while (k < stop && k - at < 110 && (selected >= 2 || code243.attrs[k] == style))
            {
                unsigned ch = edit241.data[k];
                str[k - at] = ch == 9 ? ' ' : ch >= 32 && ch < 127 ? ch : '?';
                k++;
            }
            str[k - at] = 0;
            code_text243(edit241.ox + (at - begin) * 8, t, str,
                         style == CODE_COMMENT243 ? 0x0300 : INK, style == CODE_BOLD243);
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
static void code_point243(int x, int y)
{
    int ln = limit(edit241.top + max(0, y - edit241.oy) / 16, 0, code243.lineCount - 1);
    int col = x < edit241.ox ? 0 : edit241.left + (x - edit241.ox + 4) / 8;
    edit241.pos = code243.anchor = min(end243(ln), code243.starts[ln] + col);
    code243.preferred = -1;
    code243.show = 1;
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
static void code_drag243(int op, int x, int y)
{
    int axis = code243.dragAxis;
    Bar242 *s = &code243.bar[axis];
    if (s->travel > 0)
    {
        int p = limit((axis ? x : y) - code243.offset - s->y, 0, s->travel);
        int val = (int)(((unsigned)p * s->range + s->travel / 2) / s->travel);
        if (axis)
            edit241.left = val;
        else
            edit241.top = val;
        code243.show = 0;
    }
    if (op == MDI_UP)
        code243.dragAxis = -1;
}
