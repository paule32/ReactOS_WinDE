/* A complete, immutable disk snapshot protects against stale writes.
 * Keep deleted records in place. DBF deletion is a marker, not a PACK. */
enum
{
    DATA_MAX242 = 262144,
    REC_MAX242 = 4000,
    MEMO_TEXT270 = 65535,
    DBT_MAX270 = 16 * 1024 * 1024,
    DBT_BLOCK270 = 512
};
typedef struct
{
    unsigned char *data;
    int size;
} Dbt270;
typedef struct
{
    Dbt270 memo, ix[2];
    unsigned char indexes[MAX_FIELDS];
    Field fields[MAX_FIELDS];
    int offset[MAX_FIELDS], count, hdr, stride, total, live, size, local;
    unsigned char bytes[DATA_MAX242];
} DbFile242;
static DbFile242 db242, schema242;
static unsigned char staged242[DATA_MAX242];
static struct
{
    char path[PATH241], title[48];
    int row, adding, dirty, field, top, rows;
    unsigned char data[REC_MAX242];
    int ordinal, order, *sequence;
} viewer;
static void bytes242(unsigned char *dst, const unsigned char *src, int n)
{
    for (int i = 0; i < n; i++)
        dst[i] = src[i];
}
static unsigned le242(const unsigned char *p)
{
    return p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 | (unsigned)p[3] << 24;
}
static int parse242(DbFile242 *d, int n)
{
    const unsigned char *b = d->bytes;
    if (n < 65 || n > DATA_MAX242 || b[14] || b[15] || b[28] > 1)
        return 0;
    int hdr = b[8] + 256 * b[9], stride = b[10] + 256 * b[11];
    unsigned total = le242(b + 4);
    if (hdr < 65 || hdr > n || hdr > DBF_BYTES - 1 || (hdr - 33) % 32 || b[hdr - 1] != 13 ||
        stride < 2 || stride > REC_MAX242 || total > (unsigned)(n - hdr) / stride)
        return 0;
    int end = hdr + total * stride;
    if (n != end && (n != end + 1 || b[end] != 26))
        return 0;
    d->hdr = hdr;
    d->stride = stride;
    d->count = (hdr - 33) / 32;
    d->total = total;
    d->size = n;
    d->live = 0;
    int off = 1;
    for (int i = 0; i < d->count; i++)
    {
        const unsigned char *p = b + 32 + 32 * i;
        Field *f = &d->fields[i];
        if (!p[0] || p[10] || p[31] > 1 || type_id(p[11]) < 0)
            return 0;
        copy(f->name, 11, (const char *)p);
        for (int j = 0; f->name[j]; j++)
        {
            if (f->name[j] >= 'a' && f->name[j] <= 'z')
                f->name[j] -= 32;
            if (!valid_char(f->name[j], !j))
                return 0;
        }
        for (int j = 0; j < i; j++)
            if (equal(f->name, d->fields[j].name))
                return 0;
        int t = p[11], w = p[16], dec = p[17];
        if (!w || w > 254 || ((t == 'F' || t == 'N') && w > 20) || (t == 'D' && w != 8) ||
            (t == 'L' && w != 1) || (t == 'M' && w != 10) ||
            (dec && ((t != 'F' && t != 'N') || dec > 15 || dec + 2 > w)))
            return 0;
        d->indexes[i] = p[31];
        f->type = t;
        f->width = w;
        f->dec = dec;
        d->offset[i] = off;
        off += w;
    }
    if (off != stride || b[0] != dbf_version270(d->fields, d->count))
        return 0;
    for (int i = 0; i < d->total; i++)
    {
        unsigned flag = b[hdr + i * stride];
        if (flag == ' ')
            d->live++;
        else if (flag != '*')
            return 0;
    }
    return 1;
}
#include "../dbasec/source266.h"
#include "memo270.h"
#include "index271.h"
#include "publish271.h"
static int read_db242(DbFile242 *d, const char *path)
{
    release_files271(d);
    int n = read_named241(2, path, d->bytes, DATA_MAX242, &d->local);
    if (!parse242(d, n))
    {
        status("Expected a complete Level 5 DBF (C/N/F/D/L/M, max 256 KiB).");
        return 0;
    }
    if ((d->local && !check_backups271(path)) ||
        (d->bytes[0] != 3 && !load_dbt270(d, path)) || !load_indexes271(d, path))
    {
        release_files271(d);
        return 0;
    }
    return 1;
}
static int date_ok242(const unsigned char *p)
{
    int v = 0;
    for (int i = 0; i < 8; i++)
    {
        if (p[i] < '0' || p[i] > '9')
            return 0;
        v = v * 10 + p[i] - 48;
    }
    int y = v / 10000, m = v / 100 % 100, day = v % 100;
    static const int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return y && m >= 1 && m <= 12 && day >= 1 &&
           day <= days[m] + (m == 2 && !(y % 4) && (y % 100 || !(y % 400)));
}
static int record_value242(const Field *f, unsigned char *dst, const unsigned char *src, int len)
{
    int w = f->width, t = f->type;
    if (t == 'M' || len > w)
        return 0;
    for (int i = 0; i < w; i++)
        dst[i] = ' ';
    if (!len)
    {
        if (t == 'L')
            dst[0] = '?';
        return 1;
    }
    if (t == 'C')
    {
        bytes242(dst, src, len);
        return 1;
    }
    if (t == 'D')
    {
        if (len != 8 || !date_ok242(src))
            return 0;
        bytes242(dst, src, len);
        return 1;
    }
    if (t == 'L')
    {
        int c = src[0];
        if (c >= 'a' && c <= 'z')
            c -= 32;
        if (c == 'Y')
            c = 'T';
        if (c == 'N')
            c = 'F';
        if (c != '?' && c != 'T' && c != 'F')
            return 0;
        dst[0] = c;
        return 1;
    }
    int dot = -1, num = 0;
    for (int i = 0; i < len; i++)
    {
        if (!i && (src[i] == '-' || src[i] == '+'))
            continue;
        if (src[i] >= '0' && src[i] <= '9')
        {
            num++;
            continue;
        }
        if (src[i] == '.' && dot < 0 && f->dec)
        {
            dot = i;
            continue;
        }
        return 0;
    }
    int places = dot < 0 ? 0 : len - dot - 1;
    if (!num || places > f->dec)
        return 0;
    int need = len + (dot < 0 && f->dec) + f->dec - places;
    if (need > w)
        return 0;
    bytes242(dst + w - need, src, len);
    if (dot < 0 && f->dec)
        dst[w - f->dec - 1] = '.';
    for (int i = w - f->dec + places; i < w; i++)
        dst[i] = '0';
    return 1;
}
static int seek242(int i, int dir)
{
    for (; i >= 0 && i < db242.total; i += dir)
        if (db242.bytes[db242.hdr + i * db242.stride] == ' ')
            return i;
    return -1;
}
static void select_record242(int row, int adding)
{
    discard_memos270();
    viewer.row = row;
    viewer.ordinal = 0;
    if (viewer.sequence && row >= 0)
    {
        for (int i = 0; i < db242.live; i++)
            if (viewer.sequence[i] == row)
                viewer.ordinal = i + 1;
    }
    else
        for (int i = 0; i <= row; i++)
            viewer.ordinal += db242.bytes[db242.hdr + i * db242.stride] == ' ';
    viewer.adding = adding;
    viewer.dirty = adding;
    viewer.field = viewer.top = 0;
    if (row >= 0)
        bytes242(viewer.data, db242.bytes + db242.hdr + row * db242.stride, db242.stride);
    else
        for (int i = 0; i < db242.stride; i++)
            viewer.data[i] = ' ';
    for (int i = 0; i < db242.count; i++)
    {

        if (adding && db242.fields[i].type == 'L')
            viewer.data[db242.offset[i]] = '?';
    }
}
enum
{
    WRITE_SCHEMA242 = 1,
    WRITE_RECORD242,
    WRITE_ADD242,
    WRITE_DELETE242
};
static char dbTarget246[PATH241];
static int newTable246;
static int link246(int, const char *);
static struct
{
    int phase, kind, size, offset, own, after;
    const char *path;
    DbFile242 *original;
    char tmp[PATH241];
    unsigned char check[REDE54_IO];
} save242;
static int schedule242(int kind, int n)
{
    if (n < 1 || n > DATA_MAX242 || save242.phase)
        return 0;
    save242.kind = kind;
    save242.path = kind == WRITE_SCHEMA242 ? opened241[2].path : viewer.path;
    save242.original = kind == WRITE_SCHEMA242 ? &schema242 : &db242;
    if (*dbTarget246)
        save242.path = dbTarget246;
    if (!valid241(2, save242.path))
    {
        status("Invalid DBF target path.");
        return 0;
    }
    copy(save242.tmp, PATH241, save242.path);
    copy(save242.tmp + (leaf241(save242.path) - save242.path), 12, "DB242   TMP");
    if (!prepare_dbt270(save242.original, save242.path,
                        kind == WRITE_RECORD242 || kind == WRITE_ADD242) ||
        !prepare_indexes271(save242.original, save242.path, kind == WRITE_SCHEMA242))
    {
        clear_pending271();
        return 0;
    }
    save242.size = n;
    save242.phase = 1;
    save242.own = save242.offset = save242.after = 0;
    status(staged242[0] == 0x8b ? "Saving DBF and DBT ..." : "Saving DBF ...");
    return 1;
}
static int stage_record242(int del)
{
    int add = viewer.adding && !del;
    if (!add && viewer.row < 0)
        return 0;
    int n = db242.size;
    if (add)
        n = db242.hdr + (db242.total + 1) * db242.stride + 1;
    if (n > DATA_MAX242)
    {
        status("Adding a record would exceed the 256 KiB limit.");
        return 0;
    }
    bytes242(staged242, db242.bytes, db242.size);
    int pos = db242.hdr + (add ? db242.total : viewer.row) * db242.stride;
    if (del)
        staged242[pos] = '*';
    else
        bytes242(staged242 + pos, viewer.data, db242.stride);
    if (add)
    {
        for (int i = 0; i < 4; i++)
            staged242[4 + i] = (unsigned)(db242.total + 1) >> (8 * i);
        staged242[n - 1] = 26;
    }
    unsigned date = RedeGetDate();
    if (!date)
    {
        status("Invalid system date.");
        return 0;
    }
    staged242[1] = 80 + (date >> 9);
    staged242[2] = (date >> 5) & 15;
    staged242[3] = date & 31;
    return schedule242(del ? WRITE_DELETE242 : add ? WRITE_ADD242 : WRITE_RECORD242, n);
}
/* At most one DBF data block per service slice. Keep the existing FAT write
 * barriers. Verify both the new stream and the original before publication. */
static int service_save242(void)
{
    DbFile242 *d = save242.original;
    int local = d->local && !*dbTarget246;
    int off = save242.offset, n = save242.size;
    const char *tmp = save242.tmp, *path = save242.path;
    switch (save242.phase)
    {
    case 1:
        if (fat_call(R54_MOUNT, "", 0, 0, 0) <= 0)
        {
            status("DBF not saved. A writable C: drive is required.");
            return -1;
        }
        break;
    case 2:
        if (fat_call(R54_OPEN, tmp, 0, 0, 0) >= 0)
        {
            status("DB242.TMP is in use. No files replaced.");
            return -1;
        }
        break;
    case 3:
        if (fat_call(R54_CREATE, tmp, 0, 0, 0))
            goto failed;
        save242.own = 1;
        break;
    case 4:
    {
        int len = limit(n - off, 1, REDE54_IO);
        if (fat_call(R54_EXTEND, tmp, off, staged242 + off, len))
            goto failed;
        if ((save242.offset += len) < n)
            return 0;
        save242.offset = 0;
        break;
    }
    case 5:
        if (fat_call(R54_OPEN, tmp, 0, 0, 0) != n)
            goto failed;
        break;
    case 6:
    case 8:
    {
        int old = save242.phase == 8;
        if (old && !local)
            break;
        int size = old ? d->size : n, len = limit(size - off, 1, REDE54_IO);
        if (fat_call(R54_READ, old ? path : tmp, off, save242.check, len))
            goto failed;
        for (int i = 0; i < len; i++)
            if (save242.check[i] != (old ? d->bytes : staged242)[off + i])
                goto failed;
        if ((save242.offset += len) < size)
            return 0;
        save242.offset = 0;
        break;
    }
    case 7:
    {
        int sz = fat_call(R54_OPEN, path, 0, 0, 0);
        if (local ? sz != d->size : sz >= 0)
            goto failed;
        break;
    }
    case 9:
        /* The DBF must never reference blocks which are not on disk yet. */
        if (!publish_files271(d, path, local))
            goto cancel;
        if (fat_call(local ? R54_REPLACE117 : R54_RENAME117, tmp, 0, (void *)path,
                     length(path) + 1))
        {
            status("DBF publication failed. Changes not saved.");
            rollback_files271();
            goto cancel;
        }
        commit_files271(d);
        save242.own = 0;
        bytes242(d->bytes, staged242, n);
        d->local = 1;
        if (!parse242(d, n))
        {
            status("Unexpected DBF layout. Reopen the table.");
            return -1;
        }
        bytes242(d->indexes, nextIndex271, d->count);
        return 1;
    default:
        return -1;
    }
    save242.phase++;
    return 0;
failed:
    status("DBF not saved. Check free space, permissions or external changes.");
cancel:
    if (save242.own)
        fat_call(R54_DELETE, tmp, 0, 0, 0);
    return -1;
}
