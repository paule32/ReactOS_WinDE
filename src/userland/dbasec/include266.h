#ifndef REDE_INCLUDE266_H
#define REDE_INCLUDE266_H
#include "source266.h"

/* Cache only directive text and physical line numbers per document.
   Re-evaluate the directives at every inclusion, even for the same file. */
struct include266
{
    include266 *next;
    char path[256];
    unsigned char *directives;
    unsigned used, capacity, busy, seen;
};
static void drop266(include266 *f)
{
    if (f->directives)
        do_free248(f->directives);
    do_free248(f);
}
static void clear_includes266(includes266 *c)
{
    while (c->files)
    {
        include266 *f = c->files;
        c->files = f->next;
        drop266(f);
    }
    c->count = 0;
}
static void prune266(includes266 *c)
{
    include266 **link = &c->files;
    while (*link)
    {
        include266 *f = *link;
        if (f->seen == c->generation)
            link = &f->next;
        else
        {
            *link = f->next;
            drop266(f);
            --c->count;
        }
    }
}
static void root266(includes266 *c, unsigned drive, unsigned media, const char *packed)
{
    clear_includes266(c);
    c->media = media;
    if (drive == 'D')
    {
        pp266_cp(c->root, packed, sizeof c->root);
        return;
    }
    c->root[0] = (char)(drive ? drive : 'C');
    c->root[1] = ':';
    c->root[2] = '/';
    c->root[3] = 0;
    unsigned n = 3;
    if (packed[0] && !pp_fat_display218(c->root, &n, packed))
        c->root[0] = 0;
}
static int record266(include266 *f, unsigned row, const char *cmd)
{
    unsigned n = pp266_len(cmd) + 1;
    if (f->used > 0x7ffffff0u - 4 - n)
        return 0;
    unsigned need = f->used + 4 + n;
    if (need > f->capacity)
    {
        unsigned cap = need < 512 ? 512 : need < 0x40000000u ? need * 2 : need;
        unsigned char *a = do_alloc248(cap);
        if (!a)
            return 0;
        for (unsigned i = 0; i < f->used; ++i)
            a[i] = f->directives[i];
        if (f->directives)
            do_free248(f->directives);
        f->directives = a;
        f->capacity = cap;
    }
    for (unsigned i = 0; i < 4; ++i)
        f->directives[f->used++] = (unsigned char)(row >> (8 * i));
    for (unsigned i = 0; i < n; ++i)
        f->directives[f->used++] = (unsigned char)cmd[i];
    return 1;
}
static int collect266(include266 *f, const unsigned char *src, unsigned bytes)
{
    unsigned at = 0, row = 1;
    int block = 0;
    if (bytes >= 3 && src[0] == 0xef && src[1] == 0xbb && src[2] == 0xbf)
        at = 3;
    while (at < bytes)
    {
        unsigned first = row, n = 0;
        for (;;)
        {
            while (at < bytes && src[at] != '\r' && src[at] != '\n')
            {
                if (!src[at] || n + 1 >= PP218_LINE)
                    return 0;
                line266[n++] = (char)src[at++];
            }
            if (at < bytes)
            {
                if (src[at++] == '\r' && at < bytes && src[at] == '\n')
                    ++at;
                ++row;
            }
            while (n && pp266_sp(line266[n - 1]))
                --n;
            if (n && line266[n - 1] == '\\' && at < bytes)
            {
                --n;
                continue;
            }
            break;
        }
        line266[n] = 0;
        char *p = line266;
        while (pp266_sp(*p))
            ++p;
        if (!block && *p == '#')
        {
            if (!record266(f, first, p + 1))
                return 0;
        }
        else
            pp266_skipped_comment(p, &block);
    }
    return 1;
}
static include266 *fetch266(includes266 *c, const char *parent, const char *name)
{
    char path[256];
    if (!pp_resolve218(parent, name, path) || pp266_eq(path, c->root))
        return 0;
    for (include266 *f = c->files; f; f = f->next)
        if (pp266_eq(path, f->path))
        {
            f->seen = c->generation;
            return f;
        }
    if (c->count >= PP218_FILES - 1)
        return 0;
    include266 *f = do_alloc248(sizeof *f);
    if (!f)
        return 0;
    pp266_cp(f->path, path, sizeof f->path);
    f->seen = c->generation;
    unsigned char *data = 0;
    unsigned size = 0;
#ifdef APP160_ROLE
    unsigned cap = 0x7fffffffu;
#else
    unsigned cap = PP218_CAP;
#endif
    if (pp_read_path266((unsigned char)c->root[0], c->media, path, cap, &data, &size))
    {
        if (!collect266(f, data, size))
            f->used = 0;
        do_free248(data);
    }
    f->next = c->files;
    c->files = f;
    ++c->count;
    return f;
}
#endif
