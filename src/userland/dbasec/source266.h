#ifndef REDE_SOURCE266_H
#define REDE_SOURCE266_H
/* Shared path normalization, media checks and read-only include I/O.
   Each caller supplies its interpreter's size limit. */
#include "../shell32/abi.h"
#if defined(_WIN32) || defined(REDE_PP218) || defined(REDE_DYNAMIC_EDITOR)
#include "../shell32/heap.h"
static inline void *do_alloc248(unsigned n)
{
    return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, n);
}
static inline void do_free248(void *p)
{
    HeapFree(GetProcessHeap(), 0, p);
}
#else
#include <stdlib.h>
static inline void *do_alloc248(unsigned n)
{
    return calloc(1, n);
}
static inline void do_free248(void *p)
{
    free(p);
}
#endif
static inline unsigned pp_len218(const char *s)
{
    unsigned n = 0;
    while (s[n])
        n++;
    return n;
}
static inline char pp_upper218(char c)
{
    return c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
}
static inline int pp_sep218(char c)
{
    return c == '/' || c == '\\';
}
static inline int pp_cat218(char *s, unsigned *n, const char *t, unsigned k)
{
    if (k >= 256 - *n)
        return 0;
    for (unsigned i = 0; i < k; i++)
        s[(*n)++] = t[i];
    s[*n] = 0;
    return 1;
}
static inline int pp_fat_display218(char *out, unsigned *n, const char *s)
{
    while (*s)
    {
        unsigned base = 8, ext = 3;
        if (pp_len218(s) < 11)
            return 0;
        while (base && s[base - 1] == ' ')
            base--;
        while (ext && s[8 + ext - 1] == ' ')
            ext--;
        if (!pp_cat218(out, n, s, base) ||
            (ext && (!pp_cat218(out, n, ".", 1) || !pp_cat218(out, n, s + 8, ext))))
            return 0;
        s += 11;
        if (*s)
        {
            if (*s++ != '/')
                return 0;
            if (!pp_cat218(out, n, "/", 1))
                return 0;
        }
    }
    return 1;
}
static inline int pp_resolve218(const char *parent, const char *name, char out[256])
{
    unsigned n = 0;
    char drive = pp_upper218(parent[0]);
    out[0] = 0;
    if (name[0] && name[1] == ':')
    {
        drive = pp_upper218(name[0]);
        name += 2;
        if (!pp_sep218(*name))
            return 0;
    }
    char prefix[4] = {drive, ':', '/', 0};
    if (drive < 'C' || drive > 'Z' || !pp_cat218(out, &n, prefix, 3))
        return 0;
    if (pp_sep218(*name))
    {
        while (pp_sep218(*name))
            name++;
    }
    else
    {
        unsigned k = pp_len218(parent);
        while (k > 3 && !pp_sep218(parent[k - 1]))
            k--;
        if (k > 3 && !pp_cat218(out, &n, parent + 3, k - 3))
            return 0;
    }
    while (*name)
    {
        const char *a = name;
        while (*name && !pp_sep218(*name))
        {
            if (*name == ':' || *name == '*' || *name == '?')
                return 0;
            name++;
        }
        unsigned k = (unsigned)(name - a);
        if (k == 1 && a[0] == '.')
        {
        }
        else if (k == 2 && a[0] == '.' && a[1] == '.')
        {
            if (n <= 3)
                return 0;
            if (out[n - 1] == '/')
                n--;
            while (n > 3 && out[n - 1] != '/')
                n--;
            out[n] = 0;
        }
        else if (k)
        {
            if (n > 3 && out[n - 1] != '/' && !pp_cat218(out, &n, "/", 1))
                return 0;
            if (!pp_cat218(out, &n, a, k))
                return 0;
        }
        while (pp_sep218(*name))
            name++;
    }
    return n > 3 && out[n - 1] != '/';
}
static inline int pp_pack218(const char *s, char out[256], int usb)
{
    unsigned n = 0;
    out[0] = 0;
    if (usb)
    {
        if (!pp_cat218(out, &n, s, 2))
            return 0;
    }
    s += 3;
    while (*s)
    {
        char f[12];
        for (unsigned j = 0; j < 11; j++)
            f[j] = ' ';
        f[11] = 0;
        unsigned k = 0, ext = 0, base = 0;
        while (*s && *s != '/')
        {
            char c = pp_upper218(*s++);
            if (c == '.' && !ext && k)
            {
                base = k;
                ext = 1;
                k = 0;
                continue;
            }
            if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-') ||
                k >= (ext ? 3u : 8u))
                return 0;
            f[(ext ? 8 : 0) + k++] = c;
        }
        if (!k || (ext && !base) || !pp_cat218(out, &n, f, 11))
            return 0;
        if (*s)
        {
            s++;
            if (!pp_cat218(out, &n, "/", 1))
                return 0;
        }
    }
    return n != 0;
}
static inline int pp_read_path266(unsigned pp_drive218, unsigned pp_media218, const char *resolved,
                                  unsigned limit266, unsigned char **data, unsigned *bytes)
{
    unsigned char *p = 0;
    unsigned size = 0;
    unsigned drive = (unsigned char)resolved[0];
    if (drive == 'D')
    {
        rede_cd56 r = {0};
        for (unsigned i = 0; i <= pp_len218(resolved); i++)
            r.path[i] = resolved[i];
        r.version = REDE54_ABI;
        r.op = R56_STAT;
        if (RedeCdStat(&r) || (r.attr & 16) || r.size > limit266)
            return 0;
        size = r.size;
        p = do_alloc248(size ? size : 1);
        if (!p)
            return 0;
        for (unsigned off = 0; off < size;)
        {
            unsigned chunk = size - off > REDE54_IO ? REDE54_IO : size - off;
#ifdef REDE_DBASEW262
            if (!(off & 65535u) && db_break263())
                goto bad;
#endif
            r.offset = off;
            r.length = chunk;
            r.buffer = (uint32_t)(uintptr_t)(p + off);
            r.op = R56_READ;
            if (RedeCdRead(&r) || r.result != chunk)
                goto bad;
            off += chunk;
        }
    }
    else
    {
        rede_request54 r = {0}, m = {0};
        r.version = m.version = REDE54_ABI;
        m.op = R54_MOUNT;
        if(drive=='C')m.flags=REDE290_MOUNT_REUSE;
        if (drive != 'C')
        {
            m.path[0] = (char)drive;
            m.path[1] = ':';
        }
        if (RedeFsCall(&m))
            return 0;
        if (drive != 'C')
        {
            r.flags = m.flags & REDE69_GENERATION_MASK;
            if (!r.flags || (drive == pp_drive218 && pp_media218 && r.flags >> 16 != pp_media218))
                return 0;
        }
        if (!pp_pack218(resolved, r.path, drive != 'C'))
            return 0;
        r.op = R54_OPEN;
        if (RedeFsCall(&r) || r.size > limit266)
            return 0;
        size = r.size;
        p = do_alloc248(size ? size : 1);
        if (!p)
            return 0;
#if defined(REDE_DBASEW262) || defined(APP160_ROLE) || defined(REDE_BC267)
        if (drive == 'C' && size)
        {
            r.op = R54_FETCH250;
            r.offset = 0;
            r.length = size;
            r.buffer = (uint32_t)(uintptr_t)p;
            if (RedeFsCall(&r) || r.result != size)
                goto bad;
        }
        else
#endif
            for (unsigned off = 0; off < size;)
            {
                unsigned chunk = size - off > REDE54_IO ? REDE54_IO : size - off;
#ifdef REDE_DBASEW262
                if (!(off & 65535u) && db_break263())
                    goto bad;
#endif
                r.op = R54_READ;
                r.offset = off;
                r.length = chunk;
                r.buffer = (uint32_t)(uintptr_t)(p + off);
                if (RedeFsCall(&r) || r.result != chunk)
                    goto bad;
                off += chunk;
            }
    }
    *data = p;
    *bytes = size;
    return 1;
bad:
    do_free248(p);
    return 0;
}
#endif
