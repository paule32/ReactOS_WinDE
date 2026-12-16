#ifndef REDE_PRG_HIGHLIGHT_H
#define REDE_PRG_HIGHLIGHT_H
#include "../../userland/dbasec/branches265.h"
/* Byte-oriented lexer: ASCII keywords, UTF-8 bytes preserved. */
static int prg_word141(unsigned c)
{
    return c >= 128 || c == '_' || (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z');
}
static int prg_eq141(const unsigned char *p, int n, const char *q)
{
    int i = 0;
    for (; i < n && q[i]; i++)
    {
        unsigned c = p[i];
        if (c >= 'a' && c <= 'z')
            c -= 32;
        if (c != (unsigned char)q[i])
            return 0;
    }
    return i == n && !q[i];
}
static void prg_highlight141(const unsigned char *d, int n, unsigned char *out)
{
    int i = 0, mode = 0;
    unsigned quote = 0;
    while (i < n)
    {
        unsigned c = d[i], next = i + 1 < n ? d[i + 1] : 0;
        int a = 0x1e;
        if (mode == 1)
        {
            if (c == '\r' || c == '\n')
                mode = 0;
            else
                a = 0x17;
        }
        else if (mode == 2)
        {
            a = 0x17;
            if (c == '*' && next == '/')
            {
                out[i++] = a;
                out[i++] = a;
                mode = 0;
                continue;
            }
        }
        else if (quote)
        {
            if (c == quote)
            {
                if (next == quote)
                {
                    out[i++] = a;
                    out[i++] = a;
                    continue;
                }
                quote = 0;
            }
            else if (c == '\r' || c == '\n')
                quote = 0;
        }
        else if ((c == '/' && next == '/') || (c == '*' && next == '*') ||
                 (c == '&' && next == '&' && !condition_line266(d, 0, 0, i)))
        {
            mode = 1;
            a = 0x17;
            out[i++] = a;
            out[i++] = a;
            continue;
        }
        else if (c == '/' && next == '*')
        {
            mode = 2;
            a = 0x17;
            out[i++] = a;
            out[i++] = a;
            continue;
        }
        else if (c == '\'' || c == '"')
            quote = c;
        else if (prg_word141(c))
        {
            int j = i + 1;
            while (j < n && prg_word141(d[j]))
                j++;
            int k = j - i;
            if (prg_eq141(d + i, k, "CLASS") || prg_eq141(d + i, k, "OF") ||
                prg_eq141(d + i, k, "ENDCLASS"))
                a = 0x1f;
            else if (prg_eq141(d + i, k, "PROCEDURE") || prg_eq141(d + i, k, "FUNCTION") ||
                     prg_eq141(d + i, k, "RETURN") || prg_eq141(d + i, k, "LOCAL"))
                a = 0x16;
            else if (prg_eq141(d + i, k, "DO") || prg_eq141(d + i, k, "WITH"))
                a = 0; /* bold marker, rendered white on blue by display_cell248 */
            while (i < j)
                out[i++] = a;
            continue;
        }
        out[i++] = a;
    }
    branches265 s = {.data=d, .frame={.active=1}};
    for (i = 0; i < n;)
    {
        int first = i;
        while (i < n && d[i] != 10 && d[i] != 13) ++i;
        if (inactive265(&s,first,i,first && out[first-1] == 0x17))
            while (first < i) out[first++] = 0x17;
        if (i < n && d[i] == 13) ++i;
        if (i < n && d[i] == 10) ++i;
    }
}
#endif
