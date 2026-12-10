#ifndef REDE_UTF8_59_H
#define REDE_UTF8_59_H
#include "glyphmap.h"
/* Byte offsets remain authoritative. Invalid UTF-8 bytes are losslessly
 * represented by private sentinels (not Unicode scalar values). */
static inline unsigned utf59_decode(const unsigned char *d, int n, int p, int *next)
{
    unsigned c = d[p], v, low;
    int k;
    *next = p + 1;
    if (c == '\r')
    {
        if (p + 1 < n && d[p + 1] == '\n')
            *next = p + 2;
        return '\n';
    }
    if (c < 128)
        return c;
    if (c >= 0xc2 && c <= 0xdf)
    {
        v = c & 31;
        k = 2;
        low = 128;
    }
    else if (c >= 0xe0 && c <= 0xef)
    {
        v = c & 15;
        k = 3;
        low = 2048;
    }
    else if (c >= 0xf0 && c <= 0xf4)
    {
        v = c & 7;
        k = 4;
        low = 65536;
    }
    else
        return 0x110000u + c;
    if (k > n - p)
        return 0x110000u + c;
    for (int i = 1; i < k; i++)
    {
        unsigned b = d[p + i];
        if ((b & 192) != 128)
            return 0x110000u + c;
        v = (v << 6) | (b & 63);
    }
    if (v < low || v > 0x10ffffu || (v >= 0xd800 && v <= 0xdfff))
        return 0x110000u + c;
    *next = p + k;
    return v;
}
static inline int utf59_next(const unsigned char *d, int n, int p)
{
    int q;
    if (p >= n)
        return n;
    (void)utf59_decode(d, n, p, &q);
    return q;
}
static inline int utf59_prev(const unsigned char *d, int n, int p)
{
    if (p <= 0)
        return 0;
    /* Find a valid token ending at p, including a CRLF pair. */
    for (int q = p > 4 ? p - 4 : 0; q < p - 1; q++)
    {
        int end;
        unsigned c = utf59_decode(d, n, q, &end);
        if (end == p && c <= 0x10ffffu)
            return q;
    }
    return p - 1;
}
static inline int utf59_encode(unsigned c, unsigned char b[4])
{
    if (c < 128)
    {
        b[0] = (unsigned char)c;
        return 1;
    }
    if (c < 2048)
    {
        b[0] = (unsigned char)(0xc0 | (c >> 6));
        b[1] = (unsigned char)(0x80 | (c & 63));
        return 2;
    }
    if (c >= 0xd800 && c <= 0xdfff)
        return 0;
    if (c < 65536)
    {
        b[0] = (unsigned char)(0xe0 | (c >> 12));
        b[1] = (unsigned char)(0x80 | ((c >> 6) & 63));
        b[2] = (unsigned char)(0x80 | (c & 63));
        return 3;
    }
    if (c > 0x10ffffu)
        return 0;
    b[0] = (unsigned char)(0xf0 | (c >> 18));
    b[1] = (unsigned char)(0x80 | ((c >> 12) & 63));
    b[2] = (unsigned char)(0x80 | ((c >> 6) & 63));
    b[3] = (unsigned char)(0x80 | (c & 63));
    return 4;
}
static inline unsigned utf59_key(unsigned c)
{
    return c >= 128 && c < 160 ? ansi59[c - 128] : c;
}
static inline unsigned utf59_glyph(unsigned c, int custom)
{
    unsigned g = 0;
    if (c >= 32 && c <= 126)
        return c;
    if (c >= 160 && c <= 255)
        g = latin59[c - 160];
    else if (c > 255 && c <= 0xffff)
        for (unsigned i = 0; i < sizeof(extra59) / sizeof(extra59[0]); i++)
            if (extra59[i].cp == c)
            {
                g = extra59[i].glyph;
                break;
            }
    return (g & 256) && !custom ? 0 : g & 255;
}
/* Return visible VGA cells, not bytes of the source. LF and CRLF retain
 * their line-break semantics. Other controls and missing glyphs are escaped. */
static inline int utf59_cells(unsigned c, int custom, unsigned char out[10])
{
    unsigned g = utf59_glyph(c, custom), n;
    char kind;
    if (c == '\n' || c == '\r')
        return 0;
    if (g)
    {
        out[0] = (unsigned char)g;
        return 1;
    }
    if (c >= 0x110000u)
    {
        c -= 0x110000u;
        n = 2;
        kind = 'x';
    }
    else if (c <= 255)
    {
        n = 2;
        kind = 'x';
    }
    else if (c <= 65535)
    {
        n = 4;
        kind = 'u';
    }
    else
    {
        n = 8;
        kind = 'U';
    }
    out[0] = '\\';
    out[1] = (unsigned char)kind;
    for (unsigned i = 0; i < n; i++)
    {
        unsigned v = (c >> ((n - 1 - i) * 4)) & 15;
        out[i + 2] = (unsigned char)(v < 10 ? '0' + v : 'A' + v - 10);
    }
    return (int)n + 2;
}
static inline int utf59_width(unsigned c, int custom)
{
    unsigned char b[10];
    return utf59_cells(c, custom, b);
}
static inline void utf59_coords(const unsigned char *d, int p, int custom, int *r, int *c)
{
    int i = 0, row = 0, col = 0;
    while (i < p)
    {
        int q;
        unsigned u = utf59_decode(d, p, i, &q);
        if (u == '\n')
        {
            row++;
            col = 0;
        }
        else
            col += utf59_width(u, custom);
        i = q;
    }
    *r = row;
    *c = col;
}
#endif
