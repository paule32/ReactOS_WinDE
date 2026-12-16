#ifndef REDE_DOCUMENT_H
#define REDE_DOCUMENT_H
#include <stdint.h>
#include "../shell32/heap.h"
#include "../tvision/utf8.h"
#include "../dbasec/branches265.h"
/* All sizes are checked against the signed editor coordinate domain, not
 * an arbitrary document limit. Allocation failure never truncates text. */
#define TEXT143_MAX 0x7ffffff0u
#ifndef TEXT143_ALLOC
#define TEXT143_ALLOC(n) HeapAlloc(GetProcessHeap(),0,(uint32_t)(n))
#define TEXT143_FREE(p) ((void)HeapFree(GetProcessHeap(),0,(p)))
#endif
typedef struct
{
    int start, width;
    unsigned short block, inactive;
} text_line143;
typedef struct
{
    int a, removed, added, before_pos, before_anchor, after_pos, after_anchor;
    uint32_t bytes;
    uint64_t before, after;
} text_change143;
typedef struct
{
    unsigned char *data, *history;
    int len, cap, gap;
    uint32_t history_cap, history_len, cursor;
    uint64_t revision, sequence;
    text_line143 *lines;
    int line_cap, rows, width;
    includes266 sources;
} text143;
static void text_copy143(void *d, const void *s, uint32_t n)
{
    unsigned char *a = d;
    const unsigned char *b = s;
    for (uint32_t i = 0; i < n; i++)
        a[i] = b[i];
}
static void text_move143(void *d, const void *s, uint32_t n)
{
    unsigned char *a = d;
    const unsigned char *b = s;
    if (a < b)
    {
        for (uint32_t i = 0; i < n; i++)
            a[i] = b[i];
    }
    else if (a > b)
    {
        while (n)
        {
            n--;
            a[n] = b[n];
        }
    }
}
static int text_growth143(uint32_t current, uint32_t need, uint32_t *out)
{
    if (need > TEXT143_MAX)
        return 0;
    uint32_t n = current ? current : 4096;
    while (n < need)
    {
        if (n > TEXT143_MAX / 2)
        {
            n = need;
            break;
        }
        n *= 2;
    }
    *out = n;
    return 1;
}
static unsigned char text_at143(const text143 *t, int p)
{
    return t->data[p < t->gap ? p : p + (t->cap - t->len)];
}
static void text_read143(const text143 *t, int at, unsigned char *out, int n)
{
    for (int i = 0; i < n; i++)
        out[i] = text_at143(t, at + i);
}
static int text_reserve143(text143 *t, int need)
{
    if (need < 0)
        return 0;
    if (need <= t->cap)
        return 1;
    uint32_t cap;
    if (!text_growth143((uint32_t)t->cap, (uint32_t)need, &cap))
        return 0;
    unsigned char *p = TEXT143_ALLOC(cap);
    if (!p && cap != (uint32_t)need)
    {
        cap = (uint32_t)need;
        p = TEXT143_ALLOC(cap);
    }
    if (!p)
        return 0;
    if (t->data)
    {
        text_copy143(p, t->data, t->gap);
        text_copy143(p + cap - (t->len - t->gap), t->data + t->cap - (t->len - t->gap),
                     t->len - t->gap);
        TEXT143_FREE(t->data);
    }
    t->data = p;
    t->cap = (int)cap;
    return 1;
}
static void text_gap143(text143 *t, int at)
{
    int free = t->cap - t->len;
    if (at < t->gap)
        text_move143(t->data + at + free, t->data + at, t->gap - at);
    else if (at > t->gap)
        text_move143(t->data + t->gap, t->data + t->gap + free, at - t->gap);
    t->gap = at;
}
static unsigned char *text_flat143(text143 *t)
{
    if (t->data)
        text_gap143(t, t->len);
    return t->data;
}
static unsigned text_decode143(const text143 *t, int p, int *q)
{
    unsigned char a[4];
    int n = t->len - p;
    if (n > 4)
        n = 4;
    if (n <= 0)
    {
        *q = p;
        return 0;
    }
    text_read143(t, p, a, n);
    int k;
    unsigned c = utf59_decode(a, n, 0, &k);
    *q = p + k;
    return c;
}
static int text_next143(const text143 *t, int p)
{
    int q;
    (void)text_decode143(t, p, &q);
    return q;
}
static int text_prev143(const text143 *t, int p)
{
    if (p <= 0)
        return 0;
    for (int a = p > 4 ? p - 4 : 0; a < p - 1; a++)
    {
        int q;
        unsigned c = text_decode143(t, a, &q);
        if (q == p && c <= 0x10ffffu)
            return a;
    }
    return p - 1;
}
/* The lexer advances by spans, with only block-comment state carried from
 * line to line. Line comments swallow all later markers; strings shield them. */
typedef struct
{
    int at, end, color, block;
    unsigned quote;
} text_lexer143;
static int text_word143(unsigned c)
{
    return c >= 128 || c == '_' || (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z');
}
static int text_kw143(const text143 *t, int a, int b, const char *s)
{
    int i = a;
    for (; i < b && *s; i++, s++)
    {
        unsigned c = text_at143(t, i);
        if (c >= 'a' && c <= 'z')
            c -= 32;
        if (c != (unsigned char)*s)
            return 0;
    }
    return i == b && !*s;
}
static int text_style143(const text143 *t, text_lexer143 *l, int p, int end)
{
    while (p >= l->end && l->at < end)
    {
        int a = l->at, b = a + 1, color = 0x1e;
        unsigned c = text_at143(t, a), n = b < end ? text_at143(t, b) : 0;
        if (l->block)
        {
            color = 0x17;
            if (c == '*' && n == '/')
            {
                b++;
                l->block = 0;
            }
        }
        else if (l->quote)
        {
            if (c == l->quote)
            {
                if (n == c)
                    b++;
                else
                    l->quote = 0;
            }
        }
        else if ((c == '/' && n == '/') || (c == '*' && n == '*') ||
                 (c == '&' && n == '&' && !condition_line266(t->data, t->gap, t->cap - t->len, a)))
        {
            color = 0x17;
            b = end;
        }
        else if (c == '/' && n == '*')
        {
            color = 0x17;
            b++;
            l->block = 1;
        }
        else if (c == '\'' || c == '"')
            l->quote = c;
        else if (text_word143(c))
        {
            while (b < end && text_word143(text_at143(t, b)))
                b++;
            if (text_kw143(t, a, b, "CLASS") || text_kw143(t, a, b, "OF") ||
                text_kw143(t, a, b, "ENDCLASS"))
                color = 0x1f;
            else if (text_kw143(t, a, b, "PROCEDURE") || text_kw143(t, a, b, "FUNCTION") ||
                     text_kw143(t, a, b, "RETURN") || text_kw143(t, a, b, "LOCAL"))
                color = 0x16;
            else if (text_kw143(t, a, b, "DO") || text_kw143(t, a, b, "WITH"))
                color = 0; /* bold marker, rendered white on blue by display_cell248 */
        }
        l->at = l->end = b;
        l->color = color;
    }
    return l->color;
}
static int text_line_end143(const text143 *t, int p)
{
    while (p < t->len && text_at143(t, p) != '\r' && text_at143(t, p) != '\n')
        p = text_next143(t, p);
    return p;
}
static int text_scan_line143(const text143 *t, int p, int *block, int *width, int custom)
{
    int end = text_line_end143(t, p), w = 0;
    text_lexer143 l = {p, p, 0x1e, *block, 0};
    for (int a = p; a < end;)
    {
        int q;
        unsigned c = text_decode143(t, a, &q);
        int cells = utf59_width(c, custom);
        w = w > 0x7ffffff0 - cells ? 0x7ffffff0 : w + cells;
        a = q;
    }
    if (end > p)
        (void)text_style143(t, &l, end - 1, end);
    *block = l.block;
    *width = w;
    return end < t->len ? text_next143(t, end) : t->len + 1;
}
static int text_line_reserve143(text143 *t, int n)
{
    if (n <= t->line_cap)
        return 1;
    if (n < 0 || (uint32_t)n > TEXT143_MAX / sizeof(text_line143))
        return 0;
    uint32_t cap;
    if (!text_growth143((uint32_t)t->line_cap * sizeof(text_line143),
                        (uint32_t)n * sizeof(text_line143), &cap))
        return 0;
    text_line143 *p = TEXT143_ALLOC(cap);
    if (!p && cap != (uint32_t)n * sizeof(*p))
    {
        cap = (uint32_t)n * sizeof(*p);
        p = TEXT143_ALLOC(cap);
    }
    if (!p)
        return 0;
    if (t->lines)
    {
        text_copy143(p, t->lines, (uint32_t)t->rows * sizeof(*p));
        TEXT143_FREE(t->lines);
    }
    t->lines = p;
    t->line_cap = (int)(cap / sizeof(*p));
    return 1;
}
static int text_row143(const text143 *t, int p)
{
    int lo = 0, hi = t->rows;
    while (lo + 1 < hi)
    {
        int m = lo + (hi - lo) / 2;
        if (t->lines[m].start <= p)
            lo = m;
        else
            hi = m;
    }
    return lo;
}
/* Rebuild only affected lines; reuse the old suffix when its shifted start
 * and incoming lexical state agree. Offsets in the reused suffix are moved
 * by the edit delta. If memory is exhausted the caller uses linear fallback. */
static void text_index143(text143 *t, int a, int b, int delta, int custom)
{
    int old = t->rows, first = 0, suffix = old, p = 0, block = 0, count = 0, w = 0;
    if (old)
    {
        first = text_row143(t, a);
        if (first)
            first--;
        suffix = text_row143(t, b) + 1;
        p = t->lines[first].start;
        block = t->lines[first].block;
    }
    int start = p, initial = block;
    while (p <= t->len)
    {
        while (suffix < old && t->lines[suffix].start + delta < p)
            suffix++;
        if (count && suffix < old && t->lines[suffix].start + delta == p &&
            t->lines[suffix].block == block)
            break;
        p = text_scan_line143(t, p, &block, &w, custom);
        count++;
    }
    if (p > t->len)
        suffix = old;
    int remain = old - suffix;
    if (count > 0x7ffffff0 - first - remain || !text_line_reserve143(t, first + count + remain))
    {
        t->rows = 0;
        t->width = 0;
        return;
    }
    if (remain)
    {
        text_move143(t->lines + first + count, t->lines + suffix,
                     (uint32_t)remain * sizeof(*t->lines));
        for (int i = first + count; i < first + count + remain; i++)
            t->lines[i].start += delta;
    }
    p = start;
    block = initial;
    for (int i = first; i < first + count; i++)
    {
        int in = block, at = p;
        p = text_scan_line143(t, p, &block, &w, custom);
        t->lines[i] = (text_line143){at, w, in, 0};
    }
    t->rows = first + count + remain;
    t->width = 0;
    /* A reused suffix may have a different conditional parent. Evaluate
       directive prefixes during the existing width pass, never on scroll. */
    ++t->sources.generation;
    branches265 s = {.includes=&t->sources,.data=t->data, .gap=t->gap, .skip=t->cap-t->len,
                     .frame={.active=1}};
    for (int i = 0; i < t->rows; i++)
    {
        text_line143 *line = t->lines + i;
        if (line->width > t->width) t->width = line->width;
        int end = i+1 < t->rows ? t->lines[i+1].start : t->len;
        while (end > line->start && (text_at143(t,end-1) == 10 || text_at143(t,end-1) == 13)) --end;
        line->inactive = inactive265(&s,line->start,end,line->block);
    }
#ifdef REDE_DYNAMIC_EDITOR
    prune266(&t->sources);
#endif
}
static int text_history_reserve143(text143 *t, uint32_t need)
{
    if (need <= t->history_cap)
        return 1;
    uint32_t cap;
    if (!text_growth143(t->history_cap, need, &cap))
        return 0;
    unsigned char *p = TEXT143_ALLOC(cap);
    if (!p && cap != need)
    {
        cap = need;
        p = TEXT143_ALLOC(cap);
    }
    if (!p)
        return 0;
    if (t->history)
    {
        text_copy143(p, t->history, t->history_len);
        TEXT143_FREE(t->history);
    }
    t->history = p;
    t->history_cap = cap;
    return 1;
}
static void text_raw143(text143 *t, int a, int b, const unsigned char *p, int n, int custom)
{
    int delta = n - (b - a);
    text_gap143(t, a);
    t->len -= b - a;
    if (n)
        text_copy143(t->data + t->gap, p, (uint32_t)n);
    t->gap += n;
    t->len += n;
    text_index143(t, a, b, delta, custom);
}
static int text_replace143(text143 *t, int a, int b, const unsigned char *p, int n, int pos,
                           int anchor, int custom)
{
    if (a < 0 || b < a || b > t->len || n < 0 || (n && !p))
        return 0;
    uint32_t newlen = (uint32_t)(t->len - (b - a)) + (uint32_t)n;
    uint32_t payload = (uint32_t)(b - a) + (uint32_t)n,
             over = (uint32_t)sizeof(text_change143) + 4u;
    if (newlen > TEXT143_MAX || payload > TEXT143_MAX - over ||
        t->cursor > TEXT143_MAX - over - payload)
        return 0;
    uint32_t bytes = (payload + over + 7u) & ~7u;
    if (bytes > TEXT143_MAX - t->cursor)
        return 0;
    if (!text_reserve143(t, (int)newlen) || !text_history_reserve143(t, t->cursor + bytes))
        return 0;
    text_change143 r = {a, b - a, n, pos, anchor, a + n, a + n, bytes, t->revision, ++t->sequence};
    unsigned char *base = t->history + t->cursor;
    text_copy143(base, &r, sizeof r);
    text_read143(t, a, base + sizeof r, b - a);
    if (n)
        text_copy143(base + sizeof r + b - a, p, n);
    text_copy143(base + bytes - 4, &bytes, 4);
    text_raw143(t, a, b, base + sizeof r + b - a, n, custom);
    t->cursor += bytes;
    t->history_len = t->cursor;
    t->revision = r.after;
    return 1;
}
static int text_undo143(text143 *t, int redo, int *pos, int *anchor, int custom)
{
    uint32_t at, bytes;
    if (redo)
    {
        if (t->cursor == t->history_len)
            return 0;
        at = t->cursor;
    }
    else
    {
        if (!t->cursor)
            return 0;
        text_copy143(&bytes, t->history + t->cursor - 4, 4);
        at = t->cursor - bytes;
    }
    text_change143 r;
    text_copy143(&r, t->history + at, sizeof r);
    const unsigned char *p = t->history + at + sizeof r;
    int old = redo ? r.removed : r.added, n = redo ? r.added : r.removed;
    if (!text_reserve143(t, t->len - old + n))
        return -1;
    text_raw143(t, r.a, r.a + old, p + (redo ? r.removed : 0), n, custom);
    t->cursor = redo ? at + r.bytes : at;
    t->revision = redo ? r.after : r.before;
    *pos = redo ? r.after_pos : r.before_pos;
    *anchor = redo ? r.after_anchor : r.before_anchor;
    return 1;
}
static void text_dispose143(text143 *t)
{
    clear_includes266(&t->sources);
    if (t->data)
        TEXT143_FREE(t->data);
    if (t->history)
        TEXT143_FREE(t->history);
    if (t->lines)
        TEXT143_FREE(t->lines);
    *t = (text143){0};
}
#endif
