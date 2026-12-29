#include "native.h"
static u32 le(const u8 *p)
{
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24;
}
static u32 s16(const u8 *p)
{
    return p[0] | (u32)p[1] << 8;
}
static int valid(fat32 *f, u32 c)
{
    return c >= 2 && c - 2 < f->clusters;
}
/* Compare all sectors before mounting either copy. No writes on ambiguity. */
static int same_sector(const u8 *a, const u8 *b)
{
    for (u32 i = 0; i < 512; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
static int mirrors_ok(fat32 *f, u32 *lba)
{
    u8 a[512], b[512];
    if (f->nf < 2)
        return 1;
    for (u32 i = 0; i < f->spf; i++)
    {
        u32 l = f->fat + i;
        if (lba)
            *lba = l;
        if (f->read(f->ctx, l, a))
            return -1;
        if (lba)
            *lba = l + f->spf;
        if (f->read(f->ctx, l + f->spf, b))
            return -1;
        if (!same_sector(a, b))
            return 0;
    }
    return 1;
}
int fat_mount115(fat32 *f, void *ctx, sector_io r, sector_io w, u32 capacity, u32 *lba)
{
    u8 b[512];
    f->write = 0;
    if (lba)
        *lba = 0;
    if (!r || r(ctx, 0, b))
        return FAT_MOUNT_IO;
    if (b[510] != 85 || b[511] != 170 || s16(b + 11) != 512 || s16(b + 17) || s16(b + 22))
        return -1;
    u32 total = le(b + 32), res = s16(b + 14), spf = le(b + 36), nf = b[16], spc = b[13];
    if (!spc || spc > 128 || (spc & (spc - 1)) || !res || !spf || !nf || nf > 2 ||
        total > capacity || res >= total || spf > (total - res) / nf || s16(b + 40) & 128)
        return -1;
    u32 data = res + spf * nf, n = (total - data) / spc;
    if (n < 65525 || n >= 0xffffff5 || spf < ((n + 2 + 127) / 128))
        return -1;
    *f = (fat32){ctx, r, w, total, res, data, n, le(b + 44), spf, spc, nf};
    if (!valid(f, f->root))
    {
        f->write = 0;
        return FAT_MOUNT_ROOT;
    }
    int mirror = mirrors_ok(f, lba);
    if (mirror <= 0)
    {
        f->write = 0;
        return mirror < 0 ? FAT_MOUNT_MIRROR_IO : FAT_MOUNT_MIRROR;
    }
    if (lba)
        *lba = 0;
    return 0;
}
int fat_mount(fat32 *f, void *ctx, sector_io r, sector_io w, u32 capacity)
{
    int rc = fat_mount115(f, ctx, r, w, capacity, 0);
    return rc == FAT_MOUNT_MIRROR_IO ? FAT_MOUNT_MIRROR : rc == FAT_MOUNT_MIRROR ? rc : rc ? -1 : 0;
}
static int next(fat32 *f, u32 c, u32 *out)
{
    u8 b[512];
    if (!valid(f, c) || f->read(f->ctx, f->fat + c / 128, b))
        return -1;
    *out = le(b + (c % 128) * 4) & 0xfffffff;
    return 0;
}
/* Private to one read-only walk. Never reused after a FAT update. */
typedef struct { u32 lba; u8 bytes[512]; } chain253;
static int link253(fat32 *v, chain253 *cache, u32 c, u32 *out)
{
    if (!valid(v, c))
        return -1;
    u32 lba = v->fat + c / 128;
    if (cache->lba != lba)
    {
        if (v->read(v->ctx, lba, cache->bytes))
            return -1;
        cache->lba = lba;
    }
    *out = le(cache->bytes + (c % 128) * 4) & 0xfffffff;
    return 0;
}
/* Expose only sectors covered by the file, never assume adjacent clusters.
   The visitor consumes only the logical bytes in the last sector. */
int fat_visit253(fatfile *f, fat_init250 visit, void *ctx)
{
    fat32 *v = f->fs;
    chain253 cache;
    cache.lba = ~0u;
    u32 c = f->first, left = f->size / 512 + !!(f->size % 512);
    u32 hops = 0;
    while (left)
    {
        if (!valid(v, c) || c == v->root || hops++ >= v->clusters || !v->spc)
            return -1;
        u32 lba = v->data + (c - 2) * v->spc;
        u32 n = left < v->spc ? left : v->spc;
        left -= n;
        /* Combine only verified consecutive links, with a bounded extent.
           A fragment boundary is retained for the next iteration. */
        while (left)
        {
            u32 successor;
            if (link253(v, &cache, c, &successor))
                return -1;
            if (successor != c + 1 || n >= 128 || !valid(v, successor) || successor == v->root)
            {
                c = successor;
                break;
            }
            if (hops++ >= v->clusters)
                return -1;
            c = successor;
            u32 take = left < v->spc ? left : v->spc;
            n += take;
            left -= take;
        }
        if (visit(ctx, lba, n))
            return -1;
    }
    return 0;
}
static int lookup(fat32 *f, u32 c, const char *name, u8 *entry, u32 *lba, u32 *off)
{
    u8 b[512];
    for (u32 hops = 0; valid(f, c) && hops < f->clusters; hops++)
    {
        for (u32 s = 0; s < f->spc; s++)
        {
            u32 l = f->data + (c - 2) * f->spc + s;
            if (f->read(f->ctx, l, b))
                return -1;
            for (u32 i = 0; i < 512; i += 32)
            {
                if (!b[i])
                    return -1;
                if (b[i] == 229 || (b[i + 11] & 8))
                    continue;
                u32 j = 0;
                while (j < 11 && b[i + j] == (u8)name[j])
                    j++;
                if (j == 11)
                {
                    for (j = 0; j < 32; j++)
                        entry[j] = b[i + j];
                    *lba = l;
                    *off = i;
                    return 0;
                }
            }
        }
        if (next(f, c, &c))
            return -1;
    }
    return -1;
}
/* Path consists of consecutive 11-byte uppercase padded short names separated by '/'. */
int fat_open(fat32 *f, const char *path, fatfile *out)
{
    u8 e[32];
    u32 c = f->root, l, o;
    for (;;)
    {
        for (u32 i = 0; i < 11; i++)
            if (!path[i] || path[i] == '/')
                return -1;
        if (lookup(f, c, path, e, &l, &o))
            return -1;
        c = ((s16(e + 20) << 16) | s16(e + 26)) & 0xfffffff;
        path += 11;
        if (!*path)
        {
            if (e[11] & 16)
                return -1;
            u32 size = le(e + 28);
            if (size && !valid(f, c))
                return -1;
            *out = (fatfile){f, c, size, 0, l, o, 0, 0};
            return 0;
        }
        if (*path++ != '/' || !(e[11] & 16) || !valid(f, c))
            return -1;
    }
}
/* Snapshot a regular file chain for kernel-owned paging. An exact chain
 * length and EOC reject cycles, truncated chains and unexpected tails. */
int fat_chain_map144(fatfile *f, u32 *map, u32 count)
{
    if (!f || !f->fs || !f->fs->spc || !map || !count)
        return -1;
    fat32 *v = f->fs;
    u32 cb = v->spc * 512, c = f->first;
    if (count != f->size / cb + (f->size % cb != 0) || count > v->clusters)
        return -1;
    chain253 cache;
    cache.lba = ~0u;
    for (u32 i = 0; i < count; i++)
    {
        u32 n;
        if (!valid(v, c) || c == v->root || link253(v, &cache, c, &n))
            return -1;
        map[i] = c;
        if (i + 1 == count)
            return n >= 0xffffff8 ? 0 : -1;
        c = n;
    }
    return -1;
}
int fat_seek(fatfile *f, u32 p)
{
    if (p > f->size)
        return -1;
    f->pos = p;
    return 0;
}
/* Keep a per-handle forward cursor so sequential large-file reads are linear. */
static int transfer(fatfile *f, void *buf, u32 len, u32 *done, int wr)
{
    u8 b[512], *p = buf;
    fat32 *v = f->fs;
    u32 cb = v->spc * 512, c = f->first, idx = f->pos / cb, from = 0;
    *done = 0;
    if (f->pos > f->size || (wr && !v->write))
        return -1;
    if (len > f->size - f->pos)
        len = f->size - f->pos;
    if (!len)
        return 0;
    if (idx >= v->clusters)
        return -1;
    if (valid(v, f->cursor_cluster) && f->cursor_index <= idx)
    {
        c = f->cursor_cluster;
        from = f->cursor_index;
    }
    chain253 cache;
    cache.lba = ~0u;
    for (u32 i = from; i < idx; i++)
        if (link253(v, &cache, c, &c))
            return -1;
    while (len)
    {
        if (!valid(v, c) || idx >= v->clusters)
            return -1;
        f->cursor_cluster = c;
        f->cursor_index = idx;
        u32 in = f->pos % cb, l = v->data + (c - 2) * v->spc + in / 512, o = in % 512, n = 512 - o;
        if (n > len)
            n = len;
#if defined(REDE_KMOD91) && defined(REDE_TEXTUI_MODULE) && defined(REDE_FREESTANDING)
        /* Only the supervisor owns both the ATA and FAT drivers. Other FAT
           modules and removable media retain the generic sector callbacks. */
        if (!o && len >= 1024 && (wr ? v->write == ata_pio_write : v->read == ata_pio_read))
        {
            u32 want = len / 512;
            if (want > ATA_BATCH295) want = ATA_BATCH295;
            u32 sectors = (cb - in) / 512;
            if (sectors > want) sectors = want;
            u32 end = c, endidx = idx;
            /* Only cross a cluster boundary after verifying its actual FAT link.
               Track the last cluster touched, including a partial final cluster. */
            while (sectors < want && endidx + 1 < v->clusters)
            {
                u32 successor;
                if (link253(v, &cache, end, &successor)) return -1;
                if (successor != end + 1 || !valid(v, successor) || successor == v->root) break;
                end = successor; endidx++;
                u32 take = want - sectors;
                if (take > v->spc) take = v->spc;
                sectors += take;
            }
            if (sectors > 1)
            {
                n = sectors * 512;
                if (ata_batch253(v->ctx, l, p, sectors, wr ? ATA_COMMIT253 : ATA_READ253))
                    return -1;
                c = end; idx = endidx;
                f->cursor_cluster = c; f->cursor_index = idx;
                goto advanced290;
            }
        }
#endif
        if (o == 0 && n == 512)
        {
            if ((wr ? v->write : v->read)(v->ctx, l, p))
                return -1;
        }
        else
        {
            if (v->read(v->ctx, l, b))
                return -1;
            if (wr)
            {
                for (u32 i = 0; i < n; i++)
                    b[o + i] = p[i];
                if (v->write(v->ctx, l, b))
                    return -1;
            }
            else
                for (u32 i = 0; i < n; i++)
                    p[i] = b[o + i];
        }
#if defined(REDE_KMOD91) && defined(REDE_TEXTUI_MODULE) && defined(REDE_FREESTANDING)
    advanced290:
#endif
        p += n;
        len -= n;
        f->pos += n;
        *done += n;
        if (len && f->pos % cb == 0)
        {
            idx++;
            if (link253(v, &cache, c, &c))
                return -1;
        }
    }
    return 0;
}
int fat_read(fatfile *f, void *b, u32 n, u32 *d)
{
    return transfer(f, b, n, d, 0);
}
int fat_write(fatfile *f, const void *b, u32 n, u32 *d)
{
    return transfer(f, (void *)b, n, d, 1);
}
static void put32(u8 *p, u32 v)
{
    for (u32 i = 0; i < 4; i++)
        p[i] = (u8)(v >> (i * 8));
}
/* Read and compare both copies before writing either. A failed mirrored
   transaction has ambiguous durability: disable ALL writes until remount.
   Never guess which sector reached the disk, and never retry allocation
   from one potentially stale copy. Offline repair is intentionally separate. */
static int mirror_match(fat32 *f, u32 l, const u8 *a)
{
    u8 b[512];
    if (f->nf < 2)
        return 0;
    int rc = f->read(f->ctx, l + f->spf, b) ? FAT_SEEDED_FAT_READ :
             same_sector(a, b) ? 0 : FAT_SEEDED_FAT_MIRROR;
    if (rc)
        f->write = 0;
    return rc;
}
static int mirror_read253(fat32 *f, u32 l, u8 *a)
{
    if (!f->write || f->read(f->ctx, l, a))
    {
        f->write = 0;
        return FAT_SEEDED_FAT_READ;
    }
    return mirror_match(f, l, a);
}
static int mirror_write253(fat32 *f, u32 l, u8 *a)
{
    if (!f->write || f->write(f->ctx, l, a) || (f->nf == 2 && f->write(f->ctx, l + f->spf, a)))
    {
        f->write = 0;
        return FAT_SEEDED_FAT_WRITE;
    }
    return 0;
}
static int setnext(fat32 *f, u32 c, u32 v)
{
    u8 a[512];
    u32 l = f->fat + c / 128, o = c % 128 * 4;
    if (!valid(f, c))
        return -1;
    int rc = mirror_read253(f, l, a);
    if (rc)
        return rc;
    put32(a + o, (le(a + o) & 0xf0000000) | (v & 0xfffffff));
    return mirror_write253(f, l, a);
}
/* Scan from a hint; allocation reserves FAT before exposing the cluster. */
static int alloc_from(fat32 *f, u32 hint, u32 *out)
{
    u8 b[512] = {0};
    u32 v, c = valid(f, hint) ? hint : 2;
    if (!f->write)
        return -1;
    chain253 cache;
    cache.lba = ~0u;
    for (u32 i = 0; i < f->clusters; i++)
    {
        if (link253(f, &cache, c, &v))
            return -1;
        if (!v)
        {
            if (setnext(f, c, 0xfffffff))
                return -1;
            for (u32 s = 0; s < f->spc; s++)
                if (f->write(f->ctx, f->data + (c - 2) * f->spc + s, b))
                {
                    setnext(f, c, 0);
                    return -1;
                }
            *out = c;
            return 0;
        }
        if (!valid(f, ++c))
            c = 2;
    }
    return FAT_SEEDED_FULL;
}
/* Allocate a contiguous run in a single FAT sector. Keep mirror verification
 * and zero every sector before linking the run to a visible file. */
static int alloc_run179(fat32 *f, u32 hint, u32 limit, u32 *first, u32 *last, u32 *count,
                        fat_init250 init, void *ctx, u32 predecessor, int *joined)
{
    u8 a[512], z[512] = {0};
    u32 c = valid(f, hint) ? hint : 2, scanned = 0;
    if (!f->write || !limit)
        return -1;
    while (scanned < f->clusters)
    {
        u32 l = f->fat + c / 128, idx = c % 128, n = 128 - idx;
        if (n > f->clusters - (c - 2))
            n = f->clusters - (c - 2);
        if (n > f->clusters - scanned)
            n = f->clusters - scanned;
        if (f->read(f->ctx, l, a))
            return FAT_SEEDED_FAT_READ;
        int rc = mirror_match(f, l, a);
        if (rc)
            return rc;
        u32 i = 0;
        while (i < n && (le(a + (idx + i) * 4) & 0xfffffff))
            i++;
        if (i == n)
        {
            scanned += n;
            c += n;
            if (!valid(f, c))
                c = 2;
            continue;
        }
        u32 run = 1;
        while (i + run < n && run < limit && !(le(a + (idx + i + run) * 4) & 0xfffffff))
            run++;
        u32 begin = c + i;
        /* Only the allocator chooses the extent. It stays unreachable
           until the complete contents, including slack, are durable. */
        u32 lba = f->data + (begin - 2) * f->spc;
        if (init)
        {
            if (init(ctx, lba, run * f->spc))
                return -1;
        }
        else
        {
#if defined(REDE_KMOD91) && defined(REDE_TEXTUI_MODULE) && defined(REDE_FREESTANDING)
            if (f->write == ata_pio_write)
            {
                /* Unlinked extent: one durability barrier before publication. */
                if (ata_zero295(f->ctx, lba, run * f->spc)) return -1;
            }
            else
#endif
            for (u32 k = 0; k < run * f->spc; k++)
                if (f->write(f->ctx, lba + k, z)) return -1;
        }
        for (u32 j = 0; j < run; j++)
        {
            u8 *p = a + (idx + i + j) * 4;
            put32(p, (le(p) & 0xf0000000) | (j + 1 == run ? 0xfffffff : begin + j + 1));
        }
        /* For a complete append in the same FAT sector, publish the old
           tail link together with the new extent. Data is already durable.
           Never do this for a partial allocation that may need rollback. */
        if (predecessor && run == limit && predecessor / 128 == begin / 128)
        {
            u8 *p = a + (predecessor % 128) * 4;
            if ((le(p) & 0xfffffff) < 0xffffff8) goto fail;
            put32(p, (le(p) & 0xf0000000) | begin);
            *joined = 1;
        }
        rc = mirror_write253(f, l, a);
        if (rc)
            return rc;
        *first = begin;
        *last = begin + run - 1;
        *count = run;
        return 0;
    }
    return FAT_SEEDED_FULL;
fail:
    f->write = 0;
    return -1;
}
int fat_alloc_cluster(fat32 *f, u32 *out)
{
    return alloc_from(f, 2, out) ? -1 : 0;
}
/* Retired chains are already detached. Clear the visited links in one
   verified sector pair before moving to the next sector. No write-back
   cache survives this call. Unrelated entries and reserved bits are kept. */
static int free_chain(fat32 *f, u32 c)
{
    u8 a[512];
    u32 hops = 0;
    while (c)
    {
        u32 l = f->fat + c / 128;
        if (!valid(f, c) || mirror_read253(f, l, a))
            return -1;
        do
        {
            if (c == f->root || hops++ >= f->clusters)
                return -1;
            u8 *p = a + c % 128 * 4;
            u32 entry = le(p);
            c = entry & 0xfffffff;
            if (c < 0xffffff8 && !valid(f, c))
                return -1;
            put32(p, entry & 0xf0000000);
        } while (c < 0xffffff8 && f->fat + c / 128 == l);
        if (mirror_write253(f, l, a))
            return -1;
        if (c >= 0xffffff8)
            return 0;
    }
    return 0;
}
static int name_ok(const char *p)
{
    if (!p || p[0] == ' ')
        return 0;
    for (u32 i = 0; i < 11; i++)
    {
        u8 c = p[i];
        if (!c ||
            !((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '_' || c == '-'))
            return 0;
    }
    return p[11] == 0 || p[11] == '/';
}
static u32 entry_cluster(const u8 *e)
{
    return ((s16(e + 20) << 16) | s16(e + 26)) & 0xfffffff;
}
static void set_cluster(u8 *e, u32 c)
{
    e[20] = (u8)(c >> 16);
    e[21] = (u8)(c >> 24);
    e[26] = (u8)c;
    e[27] = (u8)(c >> 8);
}
/* Resolve short padded 8.3 components, no traversal via dot entries. */
static int parent(fat32 *f, const char *path, u32 *dir, const char **name)
{
    u8 e[32];
    u32 l, o, c = f->root;
    for (u32 depth = 0; depth < 64; depth++)
    {
        if (!name_ok(path))
            return -1;
        if (!path[11])
        {
            *dir = c;
            *name = path;
            return 0;
        }
        if (lookup(f, c, path, e, &l, &o) || !(e[11] & 16))
            return -1;
        c = entry_cluster(e);
        if (!valid(f, c))
            return -1;
        path += 12;
    }
    return -1;
}
/* Locate free slot only after checking for duplicates and I/O errors. */
static int slot(fat32 *f, u32 c, const char *name, u32 *lba, u32 *off)
{
    u8 b[512];
    u32 fl = 0, fo = 0;
    int found = 0;
    for (u32 hops = 0; valid(f, c) && hops < f->clusters; hops++)
    {
        for (u32 s = 0; s < f->spc; s++)
        {
            u32 l = f->data + (c - 2) * f->spc + s;
            if (f->read(f->ctx, l, b))
                return -1;
            for (u32 o = 0; o < 512; o += 32)
            {
                if (!b[o] || b[o] == 229)
                {
                    if (!found)
                    {
                        fl = l;
                        fo = o;
                        found = 1;
                    }
                    if (!b[o])
                    {
                        *lba = fl;
                        *off = fo;
                        return 0;
                    }
                    continue;
                }
                u32 i = 0;
                while (i < 11 && b[o + i] == (u8)name[i])
                    i++;
                if (i == 11 && b[o + 11] != 15)
                    return -1;
            }
        }
        u32 n;
        if (next(f, c, &n))
            return -1;
        if (n >= 0xffffff8)
        {
            if (found)
            {
                *lba = fl;
                *off = fo;
                return 0;
            }
            int rc = alloc_from(f, c + 1, &n);
            if (rc)
                return rc;
            if (setnext(f, c, n))
                return -1;
            *lba = f->data + (n - 2) * f->spc;
            *off = 0;
            return 0;
        }
        c = n;
    }
    return -1;
}
#if defined(REDE_TEXTUI_MODULE) || defined(REDE_DOS_HOST)
static u16 dos_entry_date, dos_entry_time296;
void fat_dos_time296(u16 time) { dos_entry_time296 = time; }
void fat_dos_date(u16 date)
{
    dos_entry_date = date;
    dos_entry_time296 = 0;
}
/* Touch only modification metadata, never creation time or FAT chains. */
int fat_touch296(fatfile *f)
{
    u8 b[512];fat32 *v=f->fs;
    if(!v->write||f->dir_off>480||v->read(v->ctx,f->dir_lba,b))return -1;
    u8 *p=b+f->dir_off;
    if(!p[0]||p[0]==229||(p[11]&17)||entry_cluster(p)!=f->first||le(p+28)!=f->size)return -1;
    if(s16(p+22)==dos_entry_time296&&s16(p+24)==dos_entry_date)return 0;
    p[22]=(u8)dos_entry_time296;p[23]=(u8)(dos_entry_time296>>8);
    p[24]=(u8)dos_entry_date;p[25]=(u8)(dos_entry_date>>8);
    if(v->write(v->ctx,f->dir_lba,b)){v->write=0;return -1;}return 0;
}
static void stamp_entry(u8 *p)
{
    p[14] = p[22] = (u8)dos_entry_time296;
    p[15] = p[23] = (u8)(dos_entry_time296 >> 8);
    p[16] = p[18] = p[24] = (u8)dos_entry_date;
    p[17] = p[19] = p[25] = (u8)(dos_entry_date >> 8);
}
#endif
static int prepare_entry(fat32 *f, u8 *b, u32 l, u32 o, const char *name,
                         u8 attr, u32 first, u32 size)
{
    if (f->read(f->ctx, l, b) || (b[o] && b[o] != 229))
        return -1;
    int end = !b[o];
    for (u32 i = 0; i < 32; i++)
        b[o + i] = 0;
    for (u32 i = 0; i < 11; i++)
        b[o + i] = (u8)name[i];
    b[o + 11] = attr;
#if defined(REDE_TEXTUI_MODULE) || defined(REDE_DOS_HOST)
    stamp_entry(b + o);
    if (attr & 16)
        b[o + 11] |= 32;
#endif
    set_cluster(b + o, first);
    put32(b + o + 28, size);
    if (end && o < 480)
        b[o + 32] = 0;
    return 0;
}
static int write_entry(fat32 *f, u32 l, u32 o, const char *name, u8 attr, u32 first)
{
    u8 b[512];
    return prepare_entry(f, b, l, o, name, attr, first, 0) ? -1 : f->write(f->ctx, l, b);
}
int fat_create(fat32 *f, const char *path, fatfile *out)
{
    u32 dir, l, o;
    const char *name;
    if (!f->write || parent(f, path, &dir, &name) || slot(f, dir, name, &l, &o) ||
        write_entry(f, l, o, name, 32, 0))
        return -1;
    *out = (fatfile){f, 0, 0, 0, l, o, 0, 0};
    return 0;
}
int fat_mkdir(fat32 *f, const char *path)
{
    u32 dir, l, o, c;
    const char *name;
    u8 b[512] = {0};
    if (!f->write || parent(f, path, &dir, &name) || slot(f, dir, name, &l, &o) ||
        fat_alloc_cluster(f, &c))
        return -1;
    for (u32 i = 0; i < 11; i++)
    {
        b[i] = ' ';
        b[32 + i] = ' ';
    }
    b[0] = '.';
    b[32] = '.';
    b[33] = '.';
    b[11] = 16;
    b[43] = 16;
    set_cluster(b, c);
    set_cluster(b + 32, dir == f->root ? 0 : dir);
    if (f->write(f->ctx, f->data + (c - 2) * f->spc, b))
    {
        free_chain(f, c);
        return -1;
    }
    return write_entry(f, l, o, name, 16, c);
}
static int remove_entry(fat32 *f, const char *path, int directory)
{
    u8 e[32], b[512];
    u32 dir, l, o, c;
    const char *name;
    if (!f->write || parent(f, path, &dir, &name) || lookup(f, dir, name, e, &l, &o) ||
        !!(e[11] & 16) != directory || (e[11] & 1))
        return -1;
    c = entry_cluster(e);
    if (directory)
    {
        u32 cur = c;
        int empty = 0;
        for (u32 hops = 0; valid(f, cur) && hops < f->clusters && !empty; hops++)
        {
            for (u32 s = 0; s < f->spc && !empty; s++)
            {
                if (f->read(f->ctx, f->data + (cur - 2) * f->spc + s, b))
                    return -1;
                for (u32 i = 0; i < 512; i += 32)
                {
                    if (!b[i])
                    {
                        empty = 1;
                        break;
                    }
                    if (b[i] == 229 || (b[i] == '.' && (b[i + 1] == ' ' || b[i + 1] == '.')))
                        continue;
                    return -1;
                }
            }
            if (!empty)
            {
                if (next(f, cur, &cur))
                    return -1;
                if (cur >= 0xffffff8)
                    empty = 1;
            }
        }
        if (!empty)
            return -1;
    }
    if (f->read(f->ctx, l, b))
        return -1;
    b[o] = 229;
    if (f->write(f->ctx, l, b))
        return -1;
    return free_chain(f, c);
}
int fat_delete(fat32 *f, const char *p)
{
    return remove_entry(f, p, 0);
}
int fat_rmdir(fat32 *f, const char *p)
{
    return remove_entry(f, p, 1);
}
static int commit_size(fatfile *f, u32 first, u32 size)
{
    u8 b[512];
    fat32 *v = f->fs;
    if (v->read(v->ctx, f->dir_lba, b))
        return -1;
    u8 *p = b + f->dir_off;
    if (!p[0] || p[0] == 229 || (p[11] & 17) || entry_cluster(p) != f->first ||
        le(p + 28) != f->size)
        return -1;
    set_cluster(p, first);
    put32(p + 28, size);
    if (v->write(v->ctx, f->dir_lba, b))
        return -1;
    f->first = first;
    f->size = size;
    f->cursor_cluster = 0;
    return 0;
}
typedef struct
{
    fat32 *fs;
    const u8 *data;
    u32 left;
} fat_append_input;

/* Initialize unreachable sectors with the upload itself. Only the slack
 * past EOF needs zeros. The entire extent is durable before FAT publication. */
static int append_extent(void *ctx, u32 lba, u32 sectors)
{
    fat_append_input *in = ctx;
    u8 tail[512] = {0};
    while (sectors && in->left >= 512)
    {
        u32 count = 1;
#if defined(REDE_KMOD91) && defined(REDE_TEXTUI_MODULE) && defined(REDE_FREESTANDING)
        if (in->fs->write == ata_pio_write)
        {
            count = in->left / 512;
            if (count > sectors) count = sectors;
            if (count > ATA_BATCH295) count = ATA_BATCH295;
            if (ata_batch253(in->fs->ctx, lba, (void *)in->data, count,
                             count == sectors ? ATA_COMMIT253 : ATA_STAGE253))
                return -1;
        }
        else
#endif
        if (in->fs->write(in->fs->ctx, lba, (void *)in->data))
            return -1;
        in->data += count * 512;
        in->left -= count * 512;
        lba += count;
        sectors -= count;
    }
    if (sectors && in->left)
    {
        for (u32 i = 0; i < in->left; i++) tail[i] = in->data[i];
        if (in->fs->write(in->fs->ctx, lba, tail)) return -1;
        in->data += in->left;
        in->left = 0;
        lba++;
        sectors--;
        for (u32 i = 0; i < sizeof tail; i++) tail[i] = 0;
    }
#if defined(REDE_KMOD91) && defined(REDE_TEXTUI_MODULE) && defined(REDE_FREESTANDING)
    if (sectors && in->fs->write == ata_pio_write)
        return ata_zero295(in->fs->ctx, lba, sectors);
#endif
    while (sectors--)
        if (in->fs->write(in->fs->ctx, lba++, tail)) return -1;
    return 0;
}

/* Build one detached chain. Append may publish the old tail together with a
 * single complete run when both links share one FAT sector. */
static int allocate_extents250(fat32 *v, u32 last, u32 need, fat_init250 init, void *ctx,
                               int append, u32 *head, int *joined)
{
    u32 tail = 0;
    *head = 0;
    *joined = 0;
    while (need)
    {
        u32 first, end, run;
        int rc = alloc_run179(v, tail ? tail + 1 : last + 1, need, &first, &end, &run,
                              init, ctx, append && !*head ? last : 0, joined);
        if (rc)
        {
            (void)free_chain(v, *head);
            return rc;
        }
        if (tail)
        {
            rc = setnext(v, tail, first);
            if (rc)
                return rc;
        }
        else
            *head = first;
        tail = end;
        need -= run;
    }
    return 0;
}

/* Append a separately allocated chain. Commit the directory size last.
   After an ambiguous media failure, prefer leaked allocation to cross-links. */
static int grow250(fatfile *f, u32 size, fat_init250 init, void *ctx, const u8 *append)
{
    fat32 *v = f->fs;
    u32 cb = v->spc * 512, need = size / cb + (size % cb != 0), c = f->first, last = 0, count = 0,
        n, head;
    u8 zero[512] = {0};
    if (size < f->size || !v->write || need > v->clusters)
        return -1;
    if (size == f->size)
        return 0;
    chain253 cache;
    cache.lba = ~0u;
    while (c)
    {
        if (!valid(v, c) || count++ >= v->clusters || link253(v, &cache, c, &n))
            return -1;
        last = c;
        if (n >= 0xffffff8)
            break;
        c = n;
        if (!c)
            return -1;
    }
    u32 old = f->size, pos = f->pos;
    fat_append_input input = {v, append, size - old};
    if (append && count < old / cb + (old % cb != 0))
        return -1;
    u32 existing = count > 0xffffffffu / cb ? 0xffffffffu : count * cb;
    if (existing > size)
        existing = size;
    if (existing > old)
    {
        fatfile z = *f;
        z.size = existing;
        z.pos = old;
        if (append)
        {
            u32 bytes = existing - old, done;
            if (fat_write(&z, append, bytes, &done) || done != bytes)
                return -1;
            input.data += bytes;
            input.left -= bytes;
        }
        else
        {
            while (z.pos < existing)
            {
                u32 bytes = existing - z.pos, done;
                if (bytes > 512)
                    bytes = 512;
                if (fat_write(&z, zero, bytes, &done) || done != bytes)
                    return -1;
            }
        }
    }
    if (append)
    {
        init = append_extent;
        ctx = &input;
    }
    int joined;
    if (allocate_extents250(v, last, count < need ? need - count : 0,
                            init, ctx, !!append, &head, &joined))
        return -1;
    if (head && last && !joined && setnext(v, last, head))
        return -1;
    if (commit_size(f, f->first ? f->first : head, size))
        return -1;
    f->pos = pos;
    return 0;
}
int fat_grow(fatfile *f, u32 size)
{
    return grow250(f, size, 0, 0, 0);
}
int fat_seed250(fatfile *f, u32 size, fat_init250 init, void *ctx)
{
    if (!init || f->first || f->size || !size)
        return -1;
    return grow250(f, size, init, ctx, 0);
}
int fat_create_seeded(fat32 *f, const char *path, u32 size, fat_init250 init, void *ctx)
{
    u32 dir, lba, off, first;
    const char *name;
    if (!f->write || !init || !size || parent(f, path, &dir, &name))
        return FAT_SEEDED_SLOT;
    u32 cb = f->spc * 512, need = size / cb + (size % cb != 0);
    if (need > f->clusters)
        return FAT_SEEDED_FULL;
    int rc = slot(f, dir, name, &lba, &off);
    if (rc)
        return rc == FAT_SEEDED_FULL ? rc : FAT_SEEDED_SLOT;
    int joined;
    rc = allocate_extents250(f, 0, need, init, ctx, 0, &first, &joined);
    if (rc)
        return rc;
    u8 b[512];
    if (prepare_entry(f, b, lba, off, name, 32, first, size))
    {
        (void)free_chain(f, first);
        return FAT_SEEDED_PUBLISH;
    }
    if (f->write(f->ctx, lba, b))
    {
        /* The entry may have reached disk even if the write reported a
           failure. Keep the chain allocated and stop writes until remount. */
        f->write = 0;
        return FAT_SEEDED_PUBLISH;
    }
    return 0;
}
int fat_truncate(fatfile *f, u32 size)
{
    fat32 *v = f->fs;
    if (size >= f->size)
        return fat_grow(f, size);
    if (!v->write)
        return -1;
    u32 cb = v->spc * 512, need = size / cb + (size % cb != 0), last = f->first, tail = f->first;
    if (need)
    {
        for (u32 i = 1; i < need; i++)
            if (next(v, last, &last) || !valid(v, last))
                return -1;
        if (next(v, last, &tail) || (!valid(v, tail) && tail < 0xffffff8))
            return -1;
    }
    if (commit_size(f, need ? f->first : 0, size))
        return -1;
    if (f->pos > size)
        f->pos = size;
    if (need && tail < 0xffffff8 && setnext(v, last, 0xfffffff))
        return -1;
    return tail >= 0xffffff8 ? 0 : free_chain(v, tail);
}
int fat_write_extend(fatfile *f, const void *b, u32 n, u32 *done)
{
    *done = 0;
    if ((n && !b) || n > 0xffffffffu - f->pos)
        return -1;
    if (n && f->pos == f->size)
    {
        if (grow250(f, f->pos + n, 0, 0, b))
            return -1;
        f->pos += n;
        *done = n;
        return 0;
    }
    if (f->pos + n > f->size && fat_grow(f, f->pos + n))
        return -1;
    return fat_write(f, b, n, done);
}
/* Original ordinal API for the graphical/native callers remains unchanged. */
int fat_enum(fat32 *f, const char *path, u32 *cursor, char name[12], u8 *attr)
{
    u32 c = f->root, l, o;
    u8 e[32], b[512];
    if (*path)
    {
        for (;;)
        {
            if (!name_ok(path) || lookup(f, c, path, e, &l, &o) || !(e[11] & 16))
                return -1;
            c = entry_cluster(e);
            if (!path[11])
                break;
            path += 12;
        }
    }
    u32 per = f->spc * 16, skip = *cursor / per;
    for (u32 i = 0; i < skip; i++)
    {
        if (i >= f->clusters || next(f, c, &c))
            return -1;
        if (c >= 0xffffff8)
            return 0;
    }
    for (u32 h = skip; h < f->clusters && valid(f, c); h++)
    {
        for (u32 j = *cursor % per, start = j; j < per; j++)
        {
            if (j == start || j % 16 == 0)
            {
                if (f->read(f->ctx, f->data + (c - 2) * f->spc + j / 16, b))
                    return -1;
            }
            u8 *p = b + (j % 16) * 32;
            if (!p[0])
                return 0;
            (*cursor)++;
            if (p[0] == 229 || p[0] == '.' || (p[11] & 8))
                continue;
            for (u32 k = 0; k < 11; k++)
                name[k] = p[k];
            name[11] = 0;
            *attr = p[11];
            return 1;
        }
        if (next(f, c, &c))
            return -1;
        if (c >= 0xffffff8)
            return 0;
    }
    return -1;
}
/* Distinguish an absent short name from a damaged/unreadable directory.
 * Renaming must never overwrite a duplicate after a failed lookup. */
static int find117(fat32 *f, u32 c, const char *name, u8 *entry, u32 *lba, u32 *off)
{
    u8 b[512];
    for (u32 hops = 0; valid(f, c) && hops < f->clusters; hops++)
    {
        for (u32 s = 0; s < f->spc; s++)
        {
            u32 l = f->data + (c - 2) * f->spc + s;
            if (f->read(f->ctx, l, b))
                return -1;
            for (u32 o = 0; o < 512; o += 32)
            {
                if (!b[o])
                    return 0;
                if (b[o] == 229 || b[o + 11] == 15)
                    continue;
                u32 j = 0;
                while (j < 11 && b[o + j] == (u8)name[j])
                    j++;
                if (j == 11)
                {
                    for (j = 0; j < 32; j++)
                        entry[j] = b[o + j];
                    *lba = l;
                    *off = o;
                    return 1;
                }
            }
        }
        if (next(f, c, &c))
            return -1;
        if (c >= 0xffffff8)
            return 0;
    }
    return -1;
}
int fat_probe(fat32 *f, const char *path, u8 *attr, fatfile *file)
{
    u32 cluster=f->root, lba, off;
    u8 entry[32];
    for (unsigned depth=0;depth<64;++depth) {
        if (!name_ok(path)) return -1;
        int found=find117(f,cluster,path,entry,&lba,&off);
        if (found!=1) return found;
        u32 first=entry_cluster(entry);
        if (!path[11]) {
            if (file && !(entry[11]&24)) {
                u32 size=le(entry+28);
                if (size && (!valid(f,first) || first==f->root)) return -1;
                *file=(fatfile){f,first,size,0,lba,off,0,0};
            }
            if (attr) *attr=entry[11];
            return 1;
        }
        if (!(entry[11]&16) || (entry[11]&8) || !valid(f,first) || first==f->root) return -1;
        cluster=first;
        path+=12;
    }
    return -1;
}

static int tail117(fat32 *f, u32 c, u32 *last)
{
    chain253 cache;
    cache.lba = ~0u;
    *last = 0;
    if (!c)
        return 0;
    for (u32 i = 0; i < f->clusters && valid(f, c); i++)
    {
        u32 n;
        if (c == f->root || link253(f, &cache, c, &n))
            return -1;
        if (n >= 0xffffff8)
        {
            *last = c;
            return 0;
        }
        c = n;
    }
    return -1;
}
int fat_replace_seeded(fatfile *file, fat_init250 init, void *seed_ctx,
                       fat_edit_seeded edit, void *edit_ctx)
{
    fat32 *f = file->fs;
    u32 old = file->first, lba = file->dir_lba, offset = file->dir_off, last;
    u8 sector[512], original[32];
    if (!f->write || !init || !edit || !old || !file->size || offset > 480 || offset % 32 ||
        f->read(f->ctx, lba, sector) || tail117(f, old, &last))
        return FAT_SEEDED_SLOT;
    u8 *entry = sector + offset;
    if (!entry[0] || entry[0] == 229 || (entry[11] & 25) ||
        entry_cluster(entry) != old || le(entry + 28) != file->size)
        return FAT_SEEDED_SLOT;
    for (unsigned i = 0; i < sizeof original; ++i)
        original[i] = entry[i];

    u32 cb = f->spc * 512, need = file->size / cb + (file->size % cb != 0), first;
    if (need > f->clusters)
        return FAT_SEEDED_FULL;
    int joined;
    int rc = allocate_extents250(f, 0, need, init, seed_ctx, 0, &first, &joined);
    if (rc)
        return rc;
    fatfile staged = { .fs=f, .first=first, .size=file->size };
    rc = edit(&staged, edit_ctx);
    if (!rc)
    {
        if (f->read(f->ctx, lba, sector))
            rc = FAT_SEEDED_SLOT;
        else
            for (unsigned i = 0; i < sizeof original; ++i)
                if (entry[i] != original[i])
                {
                    rc = FAT_SEEDED_SLOT;
                    break;
                }
    }
    if (rc)
    {
        if (free_chain(f, first))
            f->write = 0;
        return rc;
    }

    /* Preserve the original name and update the data and modification metadata. */
    set_cluster(entry, first);
    entry[11] |= 32;
#if defined(REDE_TEXTUI_MODULE) || defined(REDE_DOS_HOST)
    entry[22] = (u8)dos_entry_time296;
    entry[23] = (u8)(dos_entry_time296 >> 8);
    entry[24] = (u8)dos_entry_date;
    entry[25] = (u8)(dos_entry_date >> 8);
#endif
    if (f->write(f->ctx, lba, sector))
    {
        /* Either chain may now be live. Keep both until the disk is checked. */
        f->write = 0;
        return FAT_SEEDED_PUBLISH;
    }
    file->first = first;
    file->cursor_cluster = file->cursor_index = 0;
    if (free_chain(f, old))
    {
        f->write = 0;
        return FAT_SEEDED_RECLAIM;
    }
    return 0;
}

static int replace_entry117(fat32 *f,const u8 *a,u32 l,u32 o,
                            const u8 *z,u32 dl,u32 doff)
{
    u32 first,old,last1,last2;
    u8 b[512],db[512];
    if ((z[11]&25) || (l==dl && o==doff)) return -1;
    first = entry_cluster(a);
    old = entry_cluster(z);
    if ((le(a + 28) && !first) || (le(z + 28) && !old) || tail117(f, first, &last1) ||
        tail117(f, old, &last2) || (last1 && last1 == last2))
        return -1;
    if (f->read(f->ctx, l, b) || (l != dl && f->read(f->ctx, dl, db)))
        return -1;
    u8 *target = (l == dl ? b : db) + doff;
    set_cluster(target, first);
    put32(target + 28, le(a + 28));
    target[11] |= 32;
    for (u32 j = 22; j < 26; j++)
        target[j] = a[j];
    b[o] = 229;
    if (f->write(f->ctx, l, b) || (l != dl && f->write(f->ctx, dl, db)) || free_chain(f, old))
    {
        f->write = 0;
        return -1;
    }
    return 0;
}
/* Same-directory short-file rename/replace. A replacement keeps the old
 * file intact until the upload has ended. If the two entries occupy
 * different sectors, detach the temporary entry before publishing its
 * chain at the target. An interruption can leak clusters but must never
 * create two live entries for the same chain. Ambiguous writes lock FAT. */
int fat_rename117(fat32 *f, const char *from, const char *to, int replace)
{
    u32 dir, dst, l, o, dl = 0, doff = 0;
    const char *n, *dn;
    u8 a[32], z[32], b[512];
    if (!f->write || parent(f, from, &dir, &n) || parent(f, to, &dst, &dn) || dir != dst ||
        find117(f, dir, n, a, &l, &o) != 1 || (a[11] & 25))
        return -1;
    int found = find117(f, dir, dn, z, &dl, &doff);
    if (found < 0)
        return -1;
    if (!replace)
    {
        if (found || f->read(f->ctx, l, b))
            return -1;
        for (u32 j = 0; j < 11; j++)
        {
            b[o + j] = (u8)dn[j];
        }
        if (f->write(f->ctx, l, b))
        {
            f->write = 0;
            return -1;
        }
        return 0;
    }
    if (found != 1)
        return -1;
    return replace_entry117(f,a,l,o,z,dl,doff);
}

#if defined(REDE_TEXTUI_MODULE) || defined(REDE_DOS_HOST)
#include "fat_docx369.inc"

int fat_remove_dir130(fat32 *f, const char *p)
{
    return fat_rmdir(f, p);
}
int fat_rename_dir130(fat32 *f, const char *from, const char *to)
{
    u32 dir, dst, l, o;
    const char *n, *dn;
    u8 a[32], z[32], b[512];
    if (!f->write || parent(f, from, &dir, &n) || parent(f, to, &dst, &dn) || dir != dst ||
        find117(f, dir, n, a, &l, &o) != 1 || !(a[11] & 16) || (a[11] & 9) ||
        !valid(f, entry_cluster(a)) || entry_cluster(a) == f->root)
        return -1;
    u32 dl, doff;
    if (find117(f, dir, dn, z, &dl, &doff) != 0 || f->read(f->ctx, l, b))
        return -1;
    for (u32 j = 0; j < 11; j++)
    {
        b[o + j] = (u8)dn[j];
    }
    if (f->write(f->ctx, l, b))
    {
        f->write = 0;
        return -1;
    }
    return 0;
}
static int directory_cluster(fat32 *f, const char *path, u32 *out)
{
    u32 c = f->root, l, o;
    u8 e[32];
    while (*path)
    {
        if (!name_ok(path) || lookup(f, c, path, e, &l, &o) || !(e[11] & 16))
            return -1;
        c = entry_cluster(e);
        if (!valid(f, c))
            return -1;
        path += 11;
        if (*path)
            path++;
    }
    *out = c;
    return 0;
}
int fat_dos_directory(fat32 *f, const char *path)
{
    u32 c;
    return directory_cluster(f, path, &c);
}
/* Single forward traversal: each directory sector is read only once.
 * Brent cycle detection prevents a corrupt chain from repeating indefinitely. */
static int fat_list_common130(fat32 *f, const char *path, fat_dos_visit visit,
                              fat_visit130 extended, void *ctx)
{
    u32 c, anchor, power = 1, span = 0;
    u8 b[512];
    if (directory_cluster(f, path, &c))
        return -1;
    anchor = c;
    for (u32 hops = 0; hops < f->clusters && valid(f, c); hops++)
    {
        for (u32 s = 0; s < f->spc; s++)
        {
            if (f->read(f->ctx, f->data + (c - 2) * f->spc + s, b))
                return -1;
            for (u32 i = 0; i < 512; i += 32)
            {
                u8 *p = b + i;
                if (!p[0])
                    return 0;
                if (p[0] == 229 || p[0] == '.' || (p[11] & 8))
                    continue;
                if (extended)
                    extended(ctx, (const char *)p, p[11], (u16)s16(p + 16), (u16)s16(p + 24),
                             le(p + 28));
                else
                    visit(ctx, (const char *)p, p[11], (u16)s16(p + 24), le(p + 28));
            }
        }
        if (next(f, c, &c))
            return -1;
        if (c >= 0xffffff8)
            return 0;
        if (c == anchor)
            return -1;
        if (++span == power)
        {
            anchor = c;
            power *= 2;
            span = 0;
        }
    }
    return -1;
}
int fat_dos_list(fat32 *f, const char *p, fat_dos_visit v, void *c)
{
    return fat_list_common130(f, p, v, 0, c);
}
int fat_list130(fat32 *f, const char *p, fat_visit130 v, void *c)
{
    return fat_list_common130(f, p, 0, v, c);
}
/* FSInfo can be stale or unknown. Count only real data-cluster FAT entries,
 * excluding reserved entries, padding, bad and allocated clusters. */
int fat_free_clusters(fat32 *f, u32 *out)
{
    u8 b[512];
    u32 count = 0, end = f->clusters + 2;
    for (u32 c = 2; c < end;)
    {
        if (f->read(f->ctx, f->fat + c / 128, b))
            return -1;
        do
        {
            if (!(le(b + (c % 128) * 4) & 0xfffffff))
                count++;
            c++;
        } while (c < end && c % 128);
    }
    *out = count;
    return 0;
}
/* Read-only allocation-table and root-chain check. Not a complete fsck:
 * cross-links, orphan chains, and directory entries are not repaired. */
int fat_check115(fat32 *f, u32 *free, u32 *where)
{
    u8 b[512];
    u32 end = f->clusters + 2, c = 2, count = 0;
    *free = 0;
    *where = 0;
    while (c < end)
    {
        u32 l = f->fat + c / 128;
        *where = l;
        if (f->read(f->ctx, l, b))
            return FAT_MOUNT_IO;
        do
        {
            u32 v = le(b + (c % 128) * 4) & 0xfffffff;
            if (!v)
                count++;
            else if (v < 0xffffff7 && !valid(f, v))
            {
                *where = c;
                return -1;
            }
            c++;
        } while (c < end && c % 128);
    }
    /* Brent cycle detection with bounded traversal and no dynamic storage. */
    u32 anchor = f->root, power = 1, span = 0;
    c = anchor;
    for (u32 hops = 0; hops < f->clusters; hops++)
    {
        u32 n;
        if (!valid(f, c))
        {
            *where = c;
            return FAT_MOUNT_ROOT;
        }
        for (u32 i = 0; i < f->spc; i++)
        {
            *where = f->data + (c - 2) * f->spc + i;
            if (f->read(f->ctx, *where, b))
                return FAT_MOUNT_IO;
        }
        *where = f->fat + c / 128;
        if (next(f, c, &n))
            return FAT_MOUNT_IO;
        if (n >= 0xffffff8)
        {
            *free = count;
            *where = 0;
            return 0;
        }
        if (!valid(f, n) || n == anchor)
        {
            *where = n;
            return FAT_MOUNT_ROOT;
        }
        if (++span == power)
        {
            anchor = n;
            power *= 2;
            span = 0;
        }
        c = n;
    }
    *where = c;
    return FAT_MOUNT_ROOT;
}
/* Query or modify the four ordinary DOS attribute bits, preserving directory
 * and volume-label bits. Never writes without a mounted writable volume. */
int fat_dos_attr(fat32 *f, const char *path, u8 set, u8 clear, u8 *out)
{
    u8 e[32], b[512];
    u32 dir, l, o;
    const char *name;
    if (parent(f, path, &dir, &name) || lookup(f, dir, name, e, &l, &o))
        return -1;
    *out = e[11];
    if (!(set | clear))
        return 0;
    if (!f->write || f->read(f->ctx, l, b))
        return -1;
    b[o + 11] = (u8)((b[o + 11] | (set & 0x27)) & ~(clear & 0x27));
    *out = b[o + 11];
    if (f->write(f->ctx, l, b))
    {
        f->write = 0;
        return -1;
    }
    return 0;
}
/* Read an entry without opening its data chain. FAT has no parent entry for
 * the volume root, so its modification time is unknown. */
int fat_metadata354(fat32 *f, const char *path, u32 *stamp, u32 *size, u8 *attr)
{
    if (!*path)
    {
        *stamp = *size = 0;
        *attr = 16;
        return valid(f, f->root) ? 0 : -1;
    }
    u8 e[32];
    u32 dir, l, o;
    const char *name;
    if (parent(f, path, &dir, &name) || lookup(f, dir, name, e, &l, &o))
        return -1;
    *attr = e[11];
    *stamp = ((u32)s16(e + 24) << 16) | s16(e + 22);
    *size = e[11] & 16 ? 0 : le(e + 28);
    return 0;
}
/* Compiled program caches still accept regular files only. */
int fat_stat296(fat32 *f, const char *path, u32 *stamp, u32 *size)
{
    u32 value, bytes;
    u8 attr;
    if (fat_metadata354(f, path, &value, &bytes, &attr) || (attr & 16))
        return -1;
    *stamp = value;
    *size = bytes;
    return 0;
}
/* Read or preserve the FAT modification date without changing other metadata. */
int fat_date193(fat32 *f, const char *path, int set, u16 date, u16 *out)
{
    u8 e[32], b[512];
    u32 dir, l, o;
    const char *name;
    if (parent(f,path,&dir,&name) || lookup(f,dir,name,e,&l,&o)) return -1;
    *out=(u16)s16(e+(set==2?22:24));
    if (!set || set==2) return 0;
    if (!f->write || (e[11]&1) || f->read(f->ctx,l,b)) return -1;
    b[o+22]=b[o+23]=0; /* date-only preservation: exact time unknown */
    b[o+24]=(u8)date; b[o+25]=(u8)(date>>8);
    if (f->write(f->ctx,l,b)) { f->write=0; return -1; }
    *out=date; return 0;
}
#endif
