/* ISO 9660 / ECMA-119, Joliet UCS-2BE and read-only RRIP names, single extent.
 * No write path. Fail closed on unsupported or malformed directory records. */
#include "iso9660.h"
#ifdef REDE_DISKCACHE291
#include "disk_cache291.h"
#endif
static ul32 le(const ul8 *p)
{
    return (ul32)p[0] | (ul32)p[1] << 8 | (ul32)p[2] << 16 | (ul32)p[3] << 24;
}
static ul32 be(const ul8 *p)
{
    return (ul32)p[3] | (ul32)p[2] << 8 | (ul32)p[1] << 16 | (ul32)p[0] << 24;
}
static int both(const ul8 *p, ul32 *n)
{
    *n = le(p);
    return *n == be(p + 4);
}
static int one(const ul8 *p)
{
    return p[0] == 1 && !p[1] && !p[2] && p[3] == 1;
}
static int extent(iso_fs55 *f, const iso_node55 *n)
{
    return n->lba < f->blocks &&
           n->size / ISO_BLOCK + (n->size % ISO_BLOCK != 0) <= f->blocks - n->lba;
}
static int block(iso_fs55 *f, ul32 lba)
{
    if (f->capacity && lba >= f->capacity)
        return 0;
    if (f->cache_valid && f->cached_lba == lba)
        return 1;
    f->cache_valid = 0;
#ifdef REDE_DISKCACHE291
    /* D: is the mounted boot ISO, not hot-plug media. The mount object
       identifies this read-only device and is invalidated on every remount. */
    u32 device=(u32)(uintptr_t)f;
    if(!f->capacity || !dc291_get(DC291_BOOT_ISO,device,lba,1,ISO_BLOCK,f->buf)){
#endif
        if (f->read(f->ctx, lba, f->buf)){
#ifdef REDE_DISKCACHE291
            dc291_forget(DC291_BOOT_ISO,device);
#endif
            return 0;
        }
#ifdef REDE_DISKCACHE291
        if(f->capacity)dc291_put(DC291_BOOT_ISO,device,lba,1,ISO_BLOCK,f->buf);
    }
#endif
    f->cached_lba = lba;
    f->cache_valid = 1;
    return 1;
}
static ul32 iso_stamp354(const ul8 *p, int long_form)
{
    unsigned fields[6];
    if (long_form)
    {
        for (unsigned i = 0; i < 6; i++)
        {
            unsigned number = 0;
            for (unsigned j = 0; j < (i ? 2u : 4u); j++)
            {
                unsigned digit = *p++ - (unsigned)'0';
                if (digit > 9)
                    return 0;
                number = number * 10 + digit;
            }
            fields[i] = number;
        }
    }
    else
    {
        fields[0] = 1900u + p[0];
        for (unsigned i = 1; i < 6; i++)
            fields[i] = p[i];
    }
    static const ul8 days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    unsigned year=fields[0], month=fields[1], day=fields[2];
    if (year < 1980 || year > 2107 || month < 1 || month > 12 || day < 1 ||
        day > days[month-1] + (unsigned)(month==2 && !(year%4) && (year%100 || !(year%400))) ||
        fields[3] > 23 || fields[4] > 59 || fields[5] > 59)
        return 0;
    return ((year-1980)<<25) | (month<<21) | (day<<16) |
           (fields[3]<<11) | (fields[4]<<5) | (fields[5]/2);
}

static int record(iso_fs55 *f, const ul8 *p, ul32 avail, iso_node55 *n)
{
    if (avail < 34 || p[0] < 34 || p[0] > avail || !p[32] || 33u + p[32] + (!(p[32] & 1)) > p[0] ||
        p[1] || p[26] || p[27] || (p[25] & 0x80) || !one(p + 28) || !both(p + 2, &n->lba) ||
        !both(p + 10, &n->size))
        return 0;
    n->flags = p[25];
    n->stamp = iso_stamp354(p + 18, 0);
    return extent(f, n);
}
/* SUSP alternate names, bounded continuation chains, and directory relocation.
 * Special files/symlinks are deliberately not exposed as ordinary files.
 * Scratch space is per mount, avoiding recursive kernel-stack growth. */
static int rr_name(iso_fs55 *f, ul32 len, iso_node55 *node, char name[256], ul32 *used, int *rrid)
{
    ul32 child = 0;
    int more = 0, skip = 0;
    for (unsigned depth = 0; depth < 5; depth++)
    {
        const ul8 *p = f->susp;
        ul32 l = 0, o = 0, z = 0;
        while (len >= 4 && p[0])
        {
            ul32 n = p[2];
            if (n < 4 || n > len)
                return 0;
            if (p[0] == 'S' && p[1] == 'T')
            {
                if (n != 4 || p[3] != 1)
                    return 0;
                break;
            }
            if (p[0] == 'N' && p[1] == 'M')
            {
                if (p[3] != 1 || n < 5)
                    return 0;
                if (rrid && n == 5 && (p[4] == 2 || p[4] == 4))
                {
                    p += n;
                    len -= n;
                    continue;
                }
                if ((p[4] & ~1u) || (*used && !more) || n - 5 > 255 - *used)
                    return 0;
                for (ul32 i = 5; i < n; i++)
                {
                    if (!p[i] || p[i] == '/' || p[i] == '\\')
                        return 0;
                    name[(*used)++] = (char)p[i];
                }
                more = p[4] & 1;
            }
            else if (p[0] == 'C' && p[1] == 'E')
            {
                if (p[3] != 1 || z || n != 28 || !both(p + 4, &l) || !both(p + 12, &o) ||
                    !both(p + 20, &z) || l >= f->blocks || o >= ISO_BLOCK || !z ||
                    z > sizeof f->susp || (o + z + ISO_BLOCK - 1) / ISO_BLOCK > f->blocks - l)
                    return 0;
            }
            else if (p[0] == 'E' && p[1] == 'R')
            {
                if (n < 8 || p[3] != 1 || 8u + p[4] + p[5] + p[6] > n)
                    return 0;
                if (rrid && p[7] == 1)
                {
                    const char *ids[] = {"RRIP_1991A", "IEEE_P1282", "IEEE_1282"};
                    for (unsigned k = 0; k < 3; k++)
                    {
                        unsigned i = 0;
                        while (i < p[4] && ids[k][i] && ids[k][i] == (char)p[8 + i])
                            i++;
                        if (i == p[4] && !ids[k][i])
                            *rrid = 1;
                    }
                }
            }
            else if (p[0] == 'C' && p[1] == 'L')
            {
                if (p[3] != 1 || n != 12 || child || !both(p + 4, &child) || !child ||
                    child >= f->blocks)
                    return 0;
            }
            else if (p[0] == 'T' && p[1] == 'F' && n >= 5 && p[3] == 1 && (p[4] & 2))
            {
                int long_form = !!(p[4] & 128);
                unsigned bytes = long_form ? 17u : 7u;
                unsigned modified = 5u + ((p[4] & 1) ? bytes : 0u);
                if (n >= modified + bytes)
                {
                    ul32 stamp = iso_stamp354(p + modified, long_form);
                    if (stamp)
                        node->stamp = stamp;
                }
            }
            else if ((p[0] == 'S' && p[1] == 'L') || (p[0] == 'R' && p[1] == 'E') ||
                     (p[0] == 'S' && p[1] == 'F') || (p[0] == 'P' && p[1] == 'N'))
                skip = 1;
            else if (p[0] == 'P' && p[1] == 'X')
            {
                ul32 mode;
                if (p[3] != 1 || n < 36 || !both(p + 4, &mode))
                    return 0;
                if ((mode & 0170000u) != 0100000u && (mode & 0170000u) != 0040000u)
                    skip = 1;
            }
            p += n;
            len -= n;
        }
        if (!z)
        {
            if (more)
                return 0;
            if (skip)
                return 2;
            if (child)
            {
                iso_node55 r;
                if (!block(f, child) || !record(f, f->buf, ISO_BLOCK, &r) || !(r.flags & 2) ||
                    r.lba != child || f->buf[32] != 1 || f->buf[33] != 0)
                    return 0;
                if (node->stamp)
                    r.stamp = node->stamp;
                *node = r;
            }
            return 1;
        }
        len = z;
        ul32 pos = 0;
        while (pos < z)
        {
            ul32 k = ISO_BLOCK - o;
            if (k > z - pos)
                k = z - pos;
            if (!block(f, l++))
                return 0;
            for (ul32 a = 0; a < k; a++)
                f->susp[pos + a] = f->buf[o + a];
            pos += k;
            o = 0;
        }
    }
    return 0;
}
static int root_record(iso_fs55 *f, const ul8 *p, ul32 capacity, ul32 i, iso_node55 *n)
{
    ul32 blocks;
    if (!both(p + 80, &blocks) || blocks <= i || (capacity && blocks > capacity) || !one(p + 120) ||
        !one(p + 124) || p[128] != 0 || p[129] != 8 || p[130] != 8 || p[131] != 0)
        return 0;
    f->blocks = blocks;
    return record(f, p + 156, 34, n) && (n->flags & 2) && n->size && p[188] == 1 && p[189] == 0;
}
int iso_mount_capacity55(iso_fs55 *f, void *c, iso_sector55 read, ul32 capacity)
{
    if (!f)
        return 0;
#ifdef REDE_DISKCACHE291
    dc291_forget(DC291_BOOT_ISO,(u32)(uintptr_t)f);
#endif
    f->mounted = f->cache_valid = f->joliet = f->rock = f->skip = 0;
    f->read_batch295=0;
    if (!read)
        return 0;
    f->ctx = c;
    f->read = read;
    f->capacity = capacity;
    f->blocks = 0;
    int found = 0;
    ul32 primary_blocks = 0, jblocks = 0;
    iso_node55 jr = {0};
    unsigned level = 0;
    for (ul32 i = 16; i < 80; i++)
    {
        if ((found && i >= primary_blocks) || !block(f, i))
            return 0;
        const ul8 *p = f->buf;
        if (p[1] != 'C' || p[2] != 'D' || p[3] != '0' || p[4] != '0' || p[5] != '1' || p[6] != 1)
            return 0;
        if (p[0] == 255)
        {
            if (!found)
                return 0;
            f->blocks = primary_blocks;
            if (!block(f, f->root.lba))
                return 0;
            p = f->buf;
            iso_node55 self;
            if (!record(f, p, ISO_BLOCK, &self) || !(self.flags & 2) || self.lba != f->root.lba ||
                p[32] != 1 || p[33])
                return 0;
            for (unsigned at = 34; at <= 48; at += 14)
                if (p[0] >= at + 7 && p[at] == 'S' && p[at + 1] == 'P' && p[at + 2] == 7 &&
                    p[at + 3] == 1 && p[at + 4] == 0xbe && p[at + 5] == 0xef)
                {
                    f->skip = p[at + 6];
                    ul32 len = p[0] - at, used = 0;
                    int rrid = 0;
                    char nm[256];
                    for (ul32 j = 0; j < len; j++)
                        f->susp[j] = p[at + j];
                    if (!rr_name(f, len, &self, nm, &used, &rrid))
                        return 0;
                    f->rock = (ul8)rrid;
                    break;
                }
            if (!f->rock && level)
            {
                f->root = jr;
                f->blocks = jblocks;
                f->joliet = (ul8)level;
                if (!block(f, jr.lba) || !record(f, f->buf, ISO_BLOCK, &self) ||
                    !(self.flags & 2) || self.lba != jr.lba || f->buf[32] != 1 || f->buf[33])
                    return 0;
            }
            f->mounted = 1;
            return 1;
        }
        if (p[0] == 1 && !found)
        {
            if (!root_record(f, p, capacity, i, &f->root))
                return 0;
            primary_blocks = f->blocks;
            found = 1;
        }
        else if (p[0] == 2 && p[88] == 0x25 && p[89] == 0x2f)
        {
            unsigned l = p[90] == 0x40 ? 1 : p[90] == 0x43 ? 2 : p[90] == 0x45 ? 3 : 0;
            if (l > level)
            {
                if (!root_record(f, p, capacity, i, &jr))
                    return 0;
                jblocks = f->blocks;
                level = l;
            }
        }
    }
    return 0;
}
int iso_mount55(iso_fs55 *f, void *c, iso_sector55 read)
{
    return iso_mount_capacity55(f, c, read, 0);
}
static char upper(char c)
{
    return c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
}
int iso_next55(iso_fs55 *f, const iso_node55 *d, ul32 *pos, iso_node55 *n, char name[256])
{
    if (!f || !f->mounted || !d || !pos || !n || !name || !(d->flags & 2) || !extent(f, d) ||
        *pos > d->size)
        return -1;
    while (*pos < d->size)
    {
        ul32 sector = *pos / ISO_BLOCK, off = *pos % ISO_BLOCK, remain = d->size - *pos,
             avail = ISO_BLOCK - off;
        if (avail > remain)
            avail = remain;
        if (!block(f, d->lba + *pos / ISO_BLOCK))
            return -1;
        const ul8 *p = f->buf + off;
        if (!p[0])
        {
            *pos += avail;
            continue;
        } /* zero padding to next block */
        if (!record(f, p, avail, n))
            return -1;
        *pos += p[0];
        if (p[32] == 1 && p[33] < 2)
            continue; /* . and .. */
        ul32 j = 0;
        if (f->rock)
        {
            ul32 at = 33u + p[32] + (!(p[32] & 1)) + f->skip;
            if (at < p[0])
            {
                ul32 len = p[0] - at;
                for (ul32 i = 0; i < len; i++)
                    f->susp[i] = p[at + i];
                int rr = rr_name(f, len, n, name, &j, 0);
                if (!rr)
                    return -1;
                if (rr == 2)
                    continue;
                if (j)
                {
                    name[j] = 0;
                    return 1;
                }
                if (!block(f, d->lba + sector))
                    return -1;
            }
        }
        if (f->joliet)
        {
            if (p[32] & 1)
                return -1;
            ul32 limit = p[32], suffix = limit;
            while (suffix >= 2 && p[33 + suffix - 2] == 0 && p[33 + suffix - 1] >= '0' &&
                   p[33 + suffix - 1] <= '9')
                suffix -= 2;
            if (suffix < limit && suffix >= 2 && !p[33 + suffix - 2] && p[33 + suffix - 1] == ';')
                limit = suffix - 2;
            for (ul32 i = 0; i < limit; i += 2)
            {
                ul32 u = (ul32)p[33 + i] * 256 + p[34 + i];
                if (!u || u == '/' || u == '\\' || (u >= 0xd800 && u <= 0xdfff) || j > 252)
                    return -1;
                if (u < 128)
                    name[j++] = (char)u;
                else if (u < 2048)
                {
                    name[j++] = (char)(0xc0 | (u >> 6));
                    name[j++] = (char)(0x80 | (u & 63));
                }
                else
                {
                    name[j++] = (char)(0xe0 | (u >> 12));
                    name[j++] = (char)(0x80 | ((u >> 6) & 63));
                    name[j++] = (char)(0x80 | (u & 63));
                }
            }
        }
        else
            while (j < p[32] && p[33 + j] != ';')
            {
                if (!p[33 + j] || p[33 + j] == '/' || p[33 + j] == '\\')
                    return -1;
                name[j] = (char)p[33 + j];
                j++;
            }
        if (j && name[j - 1] == '.' && (!f->joliet || !(n->flags & 2)))
            j--;
        if (!j)
            return -1;
        name[j] = 0;
        return 1;
    }
    return 0;
}
int iso_lookup55(iso_fs55 *f, const char *path, iso_node55 *n)
{
    if (!f || !f->mounted || !path || !n || *path != '/')
        return 0;
    iso_node55 d = f->root;
    path++;
    while (*path)
    {
        char part[256], name[256];
        ul32 len = 0, pos = 0;
        while (*path && *path != '/')
        {
            if (len == 255)
                return 0;
            part[len++] = *path++;
        }
        if (!len || !(d.flags & 2))
            return 0;
        part[len] = 0;
        int r, match = 0;
        iso_node55 candidate = {0};
        while ((r = iso_next55(f, &d, &pos, n, name)) == 1)
        {
            ul32 i = 0;
            while (part[i] && name[i] == part[i])
                i++;
            if (!part[i] && !name[i])
            {
                candidate = *n;
                match = 1;
                break;
            }
            i = 0;
            while (part[i] && upper(name[i]) == upper(part[i]))
                i++;
            if (!part[i] && !name[i])
            {
                candidate = *n;
                match = match ? 2 : 1;
                if (!f->rock)
                    break;
            }
        }
        if (match != 1 || r < 0)
            return 0;
        d = candidate;
        if (*path == '/')
        {
            path++;
            if (!*path && !(d.flags & 2))
                return 0;
        }
    }
    *n = d;
    return 1;
}
int iso_read55(iso_fs55 *f, const iso_node55 *n, ul32 off, void *out, ul32 len)
{
    if (!f || !f->mounted || !n || (n->flags & 2) || off > n->size || len > n->size - off ||
        (!out && len) || !extent(f, n))
        return 0;
    ul8 *d = out;
    while (len)
    {
        ul32 at = off % ISO_BLOCK, k = ISO_BLOCK - at;
        if(!at && len>=2*ISO_BLOCK && f->read_batch295 && f->capacity){
            ul32 blocks=len/ISO_BLOCK,lba=n->lba+off/ISO_BLOCK;
            if(blocks>ISO_BATCH295)blocks=ISO_BATCH295;
            if(lba>=f->capacity || blocks>f->capacity-lba)return 0;
#ifdef REDE_DISKCACHE291
            u32 device=(u32)(uintptr_t)f;
            if(!dc291_get(DC291_BOOT_ISO,device,lba,blocks,ISO_BLOCK,d)){
#endif
                if(f->read_batch295(f->ctx,lba,d,blocks)){
                    f->cache_valid=0;
#ifdef REDE_DISKCACHE291
                    dc291_forget(DC291_BOOT_ISO,device);
#endif
                    return 0;
                }
#ifdef REDE_DISKCACHE291
                dc291_put(DC291_BOOT_ISO,device,lba,blocks,ISO_BLOCK,d);
            }
#endif
            k=blocks*ISO_BLOCK;d+=k;off+=k;len-=k;continue;
        }
        if (k > len)
            k = len;
        if (!block(f, n->lba + off / ISO_BLOCK))
            return 0;
        for (ul32 i = 0; i < k; i++)
            d[i] = f->buf[at + i];
        d += k;
        off += k;
        len -= k;
    }
    return 1;
}
/* Loader supplies packed 8.3 path components, convert to ISO identifiers. */
int iso_image_progress357(void *ctx,const char *path,const ul_backend *b,
                          ul8 **out,ul32 *size,void (*yield)(void))
{
    char p[256];
    ul32 j = 0;
    if (!out || !size)
        return 0;
    *out = 0;
    *size = 0;
    if (!path || !b || !b->alloc || !b->release)
        return 0;
    while (*path)
    {
        if (j > 242 || path[0] == ' ')
            return 0;
        p[j++] = '/';
        for (unsigned i = 0; i < 11; i++)
        {
            char c = path[i];
            if (!c || c == '/' || c == '\\' || c == '.' || c == ';')
                return 0;
            if (c == ' ')
                continue;
            if (i == 8)
                p[j++] = '.';
            p[j++] = c;
        }
        path += 11;
        if (*path)
        {
            if (*path++ != '/' || !*path)
                return 0;
        }
    }
    p[j] = 0;
    iso_node55 n;
    if (!iso_lookup55(ctx, p, &n) || (n.flags & 2) || !n.size || n.size > 1024u * 1024u)
        return 0;
    ul8 *m = b->alloc(b->ctx, n.size);
    if (!m)
        return 0;
    for (ul32 off=0; off<n.size;) {
        ul32 chunk=n.size-off;
        if (yield && chunk>32768u) chunk=32768u;
        if (!iso_read55(ctx,&n,off,m+off,chunk)) {
            b->release(b->ctx,m);
            return 0;
        }
        off+=chunk;
        if (yield) yield();
    }
    *out = m;
    *size = n.size;
    return 1;
}

int iso_image55(void *ctx,const char *path,const ul_backend *b,ul8 **out,ul32 *size)
{
    return iso_image_progress357(ctx,path,b,out,size,0);
}
