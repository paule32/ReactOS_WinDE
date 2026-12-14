/* Local help layout. No scripting, external resources or OS navigation.
 * Coordinates are document-relative. Only the visible area is rasterized. */
#include "glyphs254.h"
enum
{
    BOLD254 = 1,
    ITALIC254 = 2,
    UNDER254 = 4,
    STRIKE254 = 8,
    GLYPH254 = 0,
    FILL254,
    FRAME254,
    IMAGE254,
    MAX_NODES254 = 32768
};
typedef struct
{
    int x, y, w, h, kind, color, face, flags, ch, link;
} Node254;
typedef struct
{
    int color, face, flags, center, link;
} Style254;
typedef struct
{
    char name[12];
    Style254 old;
    int bg, left, right;
} Tag254;
typedef struct
{
    int id, w, h;
    unsigned *pixels;
} Image254;
typedef struct
{
    int page, offset;
} History254;
static int pane258; /* Width reserved for the tree including its splitter. */
static Node254 *nodes;
static int count254, docHeight, page254 = -1, scroll254, W = 748, H = 522;
static int historyN;
static History254 history254[32];
static Image254 images254[24];
static int imageN;
static char links254[256][160];
static int linkN;
static struct
{
    char name[128];
    int y;
} anchors254[128];
static int anchorN;
static int first254, x254, y254, left254, right254, lh254, pendingSpace;
static Style254 style254;
static int min254(int a, int b)
{
    return a < b ? a : b;
}
static int max254(int a, int b)
{
    return a > b ? a : b;
}
static int viewHeight254(void)
{
    return max254(1, H - 87);
}
static int maxScroll254(void)
{
    return max254(0, docHeight - viewHeight254());
}
static int lower254(int c)
{
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}
static int same254(const char *a, const char *b)
{
    while (*a && lower254(*a) == lower254(*b))
    {
        a++;
        b++;
    }
    return !*a && !*b;
}
static int starts254(const char *s, const char *prefix)
{
    while (*prefix)
        if (*s++ != *prefix++)
            return 0;
    return 1;
}
static int number254(const char *v, int def)
{
    if (*v < '0' || *v > '9')
        return def;
    int n = 0;
    while (*v >= '0' && *v <= '9')
        n = min254(n * 10 + *v++ - '0', 2048);
    return n;
}
static int color254(const char *v, int def)
{
    static const char *names[] = {"black", "white",  "yellow", "blue",   "red",    "green",
                                  "navy",  "silver", "gray",   "maroon", "purple", "teal",
                                  "aqua",  "orange", "lime",   "fuchsia"};
    static const int colors[] = {0,        0xffffff, 0xffff00, 0x0000ff, 0xff0000, 0x008000,
                                 0x000080, 0xc0c0c0, 0x808080, 0x800000, 0x800080, 0x008080,
                                 0x00ffff, 0xffa500, 0x00ff00, 0xff00ff};
    for (int i = 0; i < 16; i++)
        if (same254(v, names[i]))
            return colors[i];
    if (*v != '#')
        return def;
    int n = length(++v), rgb = 0;
    if (n != 3 && n != 6)
        return def;
    while (*v)
    {
        int c = lower254(*v++), k = c >= '0' && c <= '9'   ? c - '0'
                                    : c >= 'a' && c <= 'f' ? c - 'a' + 10
                                                           : -1;
        if (k < 0)
            return def;
        rgb = n == 3 ? rgb * 256 + k * 17 : rgb * 16 + k;
    }
    return rgb;
}
static void attr254(const char *s, const char *key, char *dst, int cap, int css)
{
    *dst = 0;
    while (*s)
    {
        while (space254(*s) || *s == ';' || *s == '/')
            s++;
        if (!*s)
            return;
        const char *name = s;
        while (*s && !space254(*s) && *s != (css ? ':' : '=') && *s != ';')
            s++;
        int len = (int)(s - name);
        while (space254(*s))
            s++;
        if (*s != (css ? ':' : '='))
            continue;
        s++;
        while (space254(*s))
            s++;
        char q = (*s == '"' || *s == '\'') ? *s++ : 0;
        const char *v = s;
        while (*s && (q ? *s != q : css ? *s != ';' : !space254(*s)))
            s++;
        const char *end = s;
        if (q && *s)
            s++;
        while (end > v && space254(end[-1]))
            end--;
        int i = 0;
        while (i < len && key[i] && lower254(name[i]) == key[i])
            i++;
        if (i == len && !key[i] && end - v < cap)
        {
            memcpy(dst, v, end - v);
            dst[end - v] = 0;
            return;
        }
    }
}
#define ATTR254(k, out) attr254(attrs, k, out, sizeof(out), 0)
static int code254(const char **ptr)
{
    const unsigned char *p = (const unsigned char *)*ptr;
    int c = *p++;
    if (c == '&')
    {
        static const char *entities[] = {"amp;",  "lt;",   "gt;",   "quot;", "apos;",  "nbsp;",
                                         "bull;", "auml;", "ouml;", "uuml;", "szlig;", "copy;"};
        static const unsigned char vals[] = {38, 60, 62, 34, 39, 160, 127, 228, 246, 252, 223, 169};
        for (int i = 0; i < 12; i++)
            if (starts254((const char *)p, entities[i]))
            {
                c = vals[i];
                p += length(entities[i]);
                break;
            }
        if (c == 38 && *p == '#')
        {
            const unsigned char *q = p + 1;
            int base = 10, n = 0;
            if (*q == 'x' || *q == 'X')
            {
                q++;
                base = 16;
            }
            while (*q && n < 0x110000)
            {
                int a = lower254(*q), d = a >= '0' && a <= '9'   ? a - '0'
                                          : a >= 'a' && a <= 'f' ? a - 'a' + 10
                                                                 : 16;
                if (d >= base)
                    break;
                n = n * base + d;
                q++;
            }
            if (*q == ';')
            {
                c = n;
                p = q + 1;
            }
        }
    }
    else if (c >= 128)
    {
        int need = c >= 240 ? 3 : c >= 224 ? 2 : c >= 192 ? 1 : 0;
        c = need ? c & ((1 << (6 - need)) - 1) : '?';
        while (need--)
        {
            if ((*p & 192) != 128)
            {
                c = '?';
                break;
            }
            c = c * 64 + (*p++ & 63);
        }
    }
    *ptr = (const char *)p;
    const int special[] = {8226, 8364, 8594, 8592, 8211, 8222, 8220, 8221, 8230, 8217};
    for (int i = 0; i < 10; i++)
        if (c == special[i])
            return 127 + i;
    return c >= 32 && c <= 255 ? c : '?';
}
static int advance254(int c, Style254 s)
{
    return glyph254[s.face][c - 32].advance + !!(s.flags & BOLD254);
}
static int emit254(int kind, int x, int y, int w, int h, int color, int ch)
{
    if (count254 >= MAX_NODES254)
        return -1;
    nodes[count254] =
        (Node254){x, y, w, h, kind, color, style254.face, style254.flags, ch, style254.link};
    return count254++;
}
static void line254(int gap)
{
    if (style254.center && x254 > left254)
    {
        int d = max254(0, (right254 - x254) / 2);
        for (int i = first254; i < count254; i++)
            if (nodes[i].kind == GLYPH254 || nodes[i].kind == IMAGE254)
                nodes[i].x += d;
    }
    y254 += lh254 + gap;
    x254 = left254;
    first254 = count254;
    lh254 = pendingSpace = 0;
}
static void letter254(int ch)
{
    int w = advance254(ch, style254), h = glyph254[style254.face][ch - 32].h + 2;
    if (x254 + w > right254 && x254 > left254)
        line254(0);
    emit254(GLYPH254, x254, y254, w, h, style254.color, ch);
    x254 += w;
    lh254 = max254(lh254, h);
}
static void text254(const char **cursor)
{
    const char *s = *cursor;
    if (space254(*s))
    {
        pendingSpace = 1;
        *cursor = s + 1;
        return;
    }
    const char *p = s;
    int width = 0;
    while (*p && *p != '<' && !space254(*p))
        width += advance254(code254(&p), style254);
    if (pendingSpace && x254 > left254)
    {
        if (x254 + advance254(32, style254) + width > right254)
            line254(0);
        else
            letter254(32);
    }
    pendingSpace = 0;
    while (s < p && count254 < MAX_NODES254)
        letter254(code254(&s));
    *cursor = p;
}
static int resolve254(const char *ref)
{
    if (!*ref)
        return -1;
    int id = target258(ref, 0);
    if (id >= 0 || *ref == '/')
        return id;
    char path[320];
    const char *base = internal258(id254(page254));
    int slash = 0;
    for (int i = 0; base[i]; i++)
        if (base[i] == '/')
            slash = i + 1;
    if (slash > 0 && slash < 150)
    {
        memcpy(path, base, slash);
        path[slash] = 0;
        append(path, sizeof path, ref);
        if ((id = target258(path, 0)) >= 0)
            return id;
    }
    path[0] = '/';
    path[1] = 0;
    append(path, sizeof path, ref);
    return target258(path, 0);
}
static void image254(const char *attrs)
{
    char ref[160], val[48];
    ATTR254("src", ref);
    int id = resolve254(ref), i = 0;
    while (i < imageN && images254[i].id != id)
        i++;
    if (i == imageN && i < 24 && id >= 0)
    {
        Image254 *pic = &images254[i];
        pic->id = id;
        pic->pixels = picture254(id, &pic->w, &pic->h);
        imageN++;
    }
    if (i == imageN || !images254[i].pixels)
    {
        ATTR254("alt", val);
        const char *msg = *val ? val : "[image unavailable]";
        while (*msg)
            letter254(code254(&msg));
        return;
    }
    Image254 *pic = &images254[i];
    ATTR254("width", val);
    int w = limit(number254(val, pic->w), 1, max254(1, right254 - left254));
    ATTR254("height", val);
    int h = max254(1, number254(val, pic->h * w / pic->w));
    if (x254 + w > right254 && x254 > left254)
        line254(0);
    emit254(IMAGE254, x254, y254, w, h, 0, i);
    x254 += w;
    lh254 = max254(lh254, h + 3);
}
static void layout254(void)
{
    count254 = first254 = linkN = anchorN = lh254 = pendingSpace = 0;
    x254 = left254 = 18 + pane258;
    right254 = max254(left254 + 36, W - 39);
    y254 = 8;
    style254 = (Style254){0x18202b, 0, 0, 0, 0};
    docHeight = 0;
    if (page254 < 0)
        return;
    const char *p = topic254(page254);
    char *expanded = 0;
    if (book.compressed && prefix257(p, "Z1:"))
    {
        expanded = inflateText257(p + 3);
        if (!expanded)
        {
            notice254 = "Invalid compressed help text";
            return;
        }
        p = expanded;
    }
    else if (length(p) > 131072)
    {
        notice254 = "HTML page exceeds 128 KiB";
        return;
    }
    Tag254 stack[32];
    int depth = 0;
    int border = 0, rowY = 0, rowBottom = 0, col = 0, rowStart = 0;
    int cell[32], cells = 0;
    while (*p && count254 < MAX_NODES254)
    {
        if (*p != '<')
        {
            text254(&p);
            continue;
        }
        if (starts254(p, "<!--"))
        {
            p += 4;
            while (*p && !starts254(p, "-->"))
                p++;
            if (*p)
                p += 3;
            continue;
        }
        p++;
        int closing = *p == '/';
        if (closing)
            p++;
        char tag[12] = {0}, attrs[768], val[160], css[320], quote = 0;
        int n = 0;
        while (*p && *p != '>' && *p != '/' && !space254(*p))
        {
            if (n < 11)
                tag[n++] = lower254(*p);
            p++;
        }
        n = 0;
        while (*p && (quote || *p != '>'))
        {
            if (quote && *p == quote)
                quote = 0;
            else if (!quote && (*p == '\'' || *p == '"'))
                quote = *p;
            if (n < 767)
                attrs[n++] = *p;
            p++;
        }
        attrs[n] = 0;
        if (*p)
            p++;
        if (!*tag)
            continue;
        int heading = tag[0] == 'h' && tag[1] >= '1' && tag[1] <= '4' && !tag[2] ? tag[1] - 48 : 0;
        int td = equal(tag, "td") || equal(tag, "th");
        int block = heading || equal(tag, "p") || equal(tag, "div") || equal(tag, "center") ||
                    equal(tag, "li") || equal(tag, "ul") || equal(tag, "table") ||
                    equal(tag, "tr") || td;
        if (!closing)
        {
            ATTR254("id", val);
            if (!*val && equal(tag, "a"))
                ATTR254("name", val);
            if (*val && anchorN < 128)
            {
                copy(anchors254[anchorN].name, 128, val);
                anchors254[anchorN++].y = y254 + (block ? lh254 : 0);
            }
            if (equal(tag, "br"))
            {
                line254(lh254 ? 0 : 20);
                continue;
            }
            if (equal(tag, "hr"))
            {
                line254(4);
                emit254(FILL254, left254, y254, right254 - left254, 1, 0x8795a7, 0);
                y254 += 6;
                continue;
            }
            if (equal(tag, "img"))
            {
                image254(attrs);
                continue;
            }
        }
        if (!block && !equal(tag, "b") && !equal(tag, "strong") && !equal(tag, "em") &&
            !equal(tag, "i") && !equal(tag, "u") && !equal(tag, "s") && !equal(tag, "strike") &&
            !equal(tag, "font") && !equal(tag, "a") && !equal(tag, "span") && !equal(tag, "code"))
            continue;
        if (closing)
        {
            if (!depth || !equal(stack[depth - 1].name, tag))
                continue;
            Tag254 *t = &stack[--depth];
            if (block)
                line254(td ? 4 : equal(tag, "li") ? 2 : 6);
            if (t->bg >= 0)
                nodes[t->bg].h = max254(1, y254 - nodes[t->bg].y);
            if (td)
                rowBottom = max254(rowBottom, y254);
            if (equal(tag, "tr"))
            {
                rowBottom = max254(rowBottom, rowY + 26);
                for (int i = 0; i < cells; i++)
                    if (cell[i] >= 0)
                        nodes[cell[i]].h = rowBottom - rowY;
                y254 = rowBottom;
            }
            left254 = t->left;
            right254 = t->right;
            style254 = t->old;
            if (block)
                x254 = left254;
            continue;
        }
        if (depth == 32)
        {
            notice254 = "HTML nesting limit reached";
            break;
        }
        if (block)
            line254(heading ? 4 : 0);
        Tag254 *t = &stack[depth++];
        copy(t->name, sizeof t->name, tag);
        t->old = style254;
        t->left = left254;
        t->right = right254;
        t->bg = -1;
        if (heading)
            style254.face = heading;
        if (equal(tag, "b") || equal(tag, "strong") || equal(tag, "th"))
            style254.flags |= BOLD254;
        if (equal(tag, "i") || equal(tag, "em"))
            style254.flags |= ITALIC254;
        if (equal(tag, "u"))
            style254.flags |= UNDER254;
        if (equal(tag, "s") || equal(tag, "strike"))
            style254.flags |= STRIKE254;
        if (equal(tag, "code"))
            style254.face = 5;
        if (equal(tag, "center"))
            style254.center = 1;
        if (equal(tag, "font"))
        {
            ATTR254("face", val);
            if (*val)
                style254.face = (same254(val, "Consolas") || same254(val, "Courier New") ||
                                 same254(val, "monospace"))
                                    ? 5
                                    : 0;
            ATTR254("color", val);
            style254.color = color254(val, style254.color);
        }
        if (equal(tag, "a"))
        {
            ATTR254("href", val);
            if (*val && linkN < 256)
            {
                copy(links254[linkN++], 160, val);
                style254.link = linkN;
                style254.color = 0x003fac;
                style254.flags |= UNDER254;
            }
        }
        if (equal(tag, "ul"))
            left254 += 14;
        if (equal(tag, "li"))
        {
            letter254(127);
            left254 += 16;
        }
        if (equal(tag, "table"))
        {
            ATTR254("border", val);
            border = min254(8, number254(val, 0));
        }
        if (equal(tag, "tr"))
        {
            rowStart = left254;
            col = rowStart;
            rowY = y254;
            rowBottom = rowY;
            cells = 0;
        }
        if (td)
        {
            ATTR254("width", val);
            int w = limit(number254(val, 180), 24, max254(24, right254 - col));
            if (cells < 32)
                cell[cells++] = emit254(FRAME254, col, rowY, w, 0, 0x627182, border);
            left254 = col + 6;
            right254 = col + w - 6;
            col += w;
            y254 = rowY + 4;
        }
        if (block)
            x254 = left254;
        ATTR254("style", css);
        if (*css)
        {
            attr254(css, "color", val, sizeof val, 1);
            style254.color = color254(val, style254.color);
            attr254(css, "background-color", val, sizeof val, 1);
            int bg = color254(val, -1);
            if (bg >= 0 && block)
            {
                t->bg = emit254(FILL254, left254, y254, right254 - left254, 0, bg, 0);
                y254 += 5;
                x254 = left254 += 6;
                right254 -= 6;
            }
            attr254(css, "text-align", val, sizeof val, 1);
            if (same254(val, "center"))
                style254.center = 1;
        }
    }
    if (expanded)
        FREE247(expanded);
    line254(10);
    if (count254 == MAX_NODES254)
        notice254 = "Page layout limit reached";
    docHeight = y254;
    scroll254 = limit(scroll254, 0, maxScroll254());
}
static void setPage254(int id, int offset)
{
    for (int i = 0; i < imageN; i++)
        if (images254[i].pixels)
            FREE247(images254[i].pixels);
    imageN = 0;
    page254 = id;
    scroll254 = offset;
    notice254 = 0;
    layout254();
}
static void visit258(int id)
{
    if (historyN == 32)
    {
        memmove(history254, history254 + 1, 31 * sizeof *history254);
        historyN--;
    }
    history254[historyN++] = (History254){page254, scroll254};
    setPage254(id, 0);
}
static void follow254(const char *ref)
{
    char key[160];
    copy(key, sizeof key, ref);
    char *hash = key;
    while (*hash && *hash != '#')
        hash++;
    const char *anchor = "";
    if (*hash)
    {
        *hash = 0;
        anchor = hash + 1;
    }
    int id = *key ? resolve254(key) : page254;
    if (id < 0)
    {
        notice254 = "Topic not found in this catalog";
        return;
    }
    visit258(id);
    if (*anchor)
    {
        for (int i = 0; i < anchorN; i++)
            if (equal(anchors254[i].name, anchor))
            {
                scroll254 = min254(maxScroll254(), anchors254[i].y);
                return;
            }
        notice254 = "Anchor not found";
    }
}
