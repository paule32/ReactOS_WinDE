#ifndef REDE_FILE_ENTRY366_H
#define REDE_FILE_ENTRY366_H
#include "file_overlay364.h"

typedef struct {
    int caret, anchor, scroll;
} file_entry366;

static void draw_file_entry366(tv_rect a,const char *s,file_entry366 *entry,
                               int current,int focused,int align_end)
{
    int n = length(s), cells = high(1, (a.w - 11) / 8);
    int l = current ? low(entry->caret, entry->anchor) : 0;
    int r = current ? high(entry->caret, entry->anchor) : 0;
    int first = align_end ? high(0, n - cells) : 0;
    if (current)
    {
        entry->scroll = limit(entry->scroll, high(0, entry->caret - cells), low(entry->caret, high(0, n - cells)));
        first = entry->scroll;
    }
    int start = high(first, l), stop = low(first + cells, r);
    box250(a.x, a.y, a.w, a.h, WHITE, 2);
    if (start < stop)
        ink250(a.x + 5 + (start - first) * 8, a.y + 4, (stop - start) * 8, 17,
               focused ? NAVY : GRAY);
    for (int i = first; i < n && i < first + cells; i++)
    {
        char c[2] = {s[i], 0};
        unsigned ix = wire->count;
        text(a.x + 5 + (i - first) * 8, a.y + 4, 8, c, i >= l && i < r ? WHITE : BLACK);
        if (wire->count > ix)
            wire->items[ix].style |= 0x4000;
    }
    if (current && l == r && focused)
        ink250(a.x + 5 + (l - first) * 8, a.y + 4, 1, 17, BLACK);
}
static int file_entry_key366(file_entry366 *entry,char *value,int cap,int allow_path,
                             unsigned c,int flags,const char **error)
{
    *error=0;
    int sc = flags & 255, n = length(value), lo = low(entry->anchor, entry->caret),
        hi = high(entry->anchor, entry->caret);
    if (c == 1)
    {
        entry->anchor = 0;
        entry->caret = n;
        return 0;
    }
    if (sc == 0x47 || sc == 0x4f || sc == 0x4b || sc == 0x4d)
    {
        int shift = flags & 0x800;
        entry->caret = sc == 0x47   ? 0
                   : sc == 0x4f ? n
                   : sc == 0x4b ? (!shift && lo != hi ? lo : high(0, entry->caret - 1))
                                : (!shift && lo != hi ? hi : low(n, entry->caret + 1));
        if (!shift)
            entry->anchor = entry->caret;
        return 0;
    }
    if (c == 3 || c == 24)
    {
        if (lo == hi)
            return 0;
        memcpy(wire->panel.lines, value + lo, hi - lo);
        wire->panel.automatic = hi - lo;
        if (c == 3)
            return 0;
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
            return 0;
        while (*src)
        {
            unsigned u = (unsigned char)*src++;
            if (u >= 'a' && u <= 'z')
                u -= 32;
            int separator = allow_path && (u == '/' || u == '\\' || u == ':');
            if (k >= cap - 1 || (!legal241(u) && u != '.' && !separator))
            {
                *error="Use letters, digits, a dash or underscore and a file extension.";
                return 0;
            }
            insert[k++] = u;
        }
    }
    if (n + k - (hi - lo) >= cap)
    {
        *error="File name is too long. Use 8.3 format.";
        return 0;
    }
    memmove(value + lo + k, value + hi, n - hi + 1);
    if (k)
        memcpy(value + lo, insert, k);
    entry->caret = entry->anchor = lo + k;
    return 1;
}
#endif
