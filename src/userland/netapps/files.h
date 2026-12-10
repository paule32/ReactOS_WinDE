#ifndef REDE_FILES72_H
#define REDE_FILES72_H
#include "common.h"
#include "../shell32/abi.h"
/* Strict short names, no traversal or wildcard; C: is the only supported
 * local FTP filesystem. Root is represented by an empty packed path. */
static inline int pack72(const char *s, char out[12])
{
    unsigned i = 0, j = 0;
    for (unsigned k = 0; k < 11; k++)
        out[k] = ' ';
    out[11] = 0;
    while (*s && *s != '.')
    {
        int c = up70((uint8_t)*s++);
        if (i == 8 || !((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return 0;
        out[i++] = (char)c;
    }
    if (!i)
        return 0;
    if (*s == '.')
    {
        s++;
        while (*s)
        {
            int c = up70((uint8_t)*s++);
            if (j == 3 ||
                !((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'))
                return 0;
            out[8 + j++] = (char)c;
        }
        if (!j)
            return 0;
    }
    return !*s;
}
static inline int root72(const char *s, char out[256])
{
    if (up70(s[0]) != 'C' || s[1] != ':' || s[2] != '\\')
        return 0;
    s += 3;
    unsigned n = 0;
    out[0] = 0;
    while (*s)
    {
        char name[13];
        unsigned k = 0;
        while (*s && *s != '\\' && *s != '/')
        {
            if (k == 12)
                return 0;
            name[k++] = *s++;
        }
        name[k] = 0;
        if (n + 12 >= 256 || !pack72(name, out + n))
            return 0;
        n += 11;
        if (*s)
        {
            s++;
            if (!*s)
                return 1;
            out[n++] = '/';
        }
    }
    return 1;
}
static inline int file_path72(const char *root, const char *name, char out[256])
{
    unsigned n = len70(root);
    if (n > 243)
        return 0;
    for (unsigned i = 0; i < n; i++)
        out[i] = root[i];
    if (n)
        out[n++] = '/';
    return pack72(name, out + n);
}
static inline int fs72(uint32_t op, const char *path, uint32_t offset, void *buffer,
                       uint32_t length, rede_request54 *r)
{
    *r = (rede_request54){0};
    r->version = REDE54_ABI;
    r->op = op;
    r->offset = offset;
    r->length = length;
    r->buffer = (uint32_t)(uintptr_t)buffer;
    unsigned n = len70(path);
    if (n >= sizeof r->path)
        return -1;
    for (unsigned i = 0; i <= n; i++)
        r->path[i] = path[i];
    return RedeFsCall(r) ? -1 : 0;
}
static inline unsigned unpack72(const char *name, char *out)
{
    unsigned n = 0;
    for (unsigned i = 0; i < 8 && name[i] != ' '; i++)
        out[n++] = name[i];
    if (name[8] != ' ')
    {
        out[n++] = '.';
        for (unsigned i = 8; i < 11 && name[i] != ' '; i++)
            out[n++] = name[i];
    }
    out[n] = 0;
    return n;
}
#endif
