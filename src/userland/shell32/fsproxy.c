/* Compatibility adapter for the existing application logic. No FAT, ATA,
 * VGA, CMOS or kernel pointers live here. Every file operation is a DLL call. */
#include "fsproxy.h"
static int marker(void *c, u32 l, void *p)
{
    (void)c;
    (void)l;
    (void)p;
    return -1;
}
static int pathcopy(char *d, const char *s)
{
    for (unsigned i = 0; i < 256; i++)
    {
        d[i] = s[i];
        if (!s[i])
            return 1;
    }
    return 0;
}
static int request(rede_request54 *r, u32 op, const char *p)
{
    *r = (rede_request54){0};
    r->version = REDE54_ABI;
    r->op = op;
    return !p || pathcopy(r->path, p);
}
static int volume_path69(rede_request54 *r, const fat32 *fs)
{
    uintptr_t drive = fs ? (uintptr_t)fs->ctx : 0;
    if (!drive)
        return 1;
    if (drive < 'E' || drive > 'Z')
        return 0;
    unsigned n = 0;
    while (n < 254 && r->path[n])
        n++;
    if (n >= 254)
        return 0;
    do
    {
        r->path[n + 2] = r->path[n];
    } while (n--);
    r->path[0] = (char)drive;
    r->path[1] = ':';
    if (r->op != R54_MOUNT)
    {
        if (!fs->fat || fs->fat > 65535u)
            return 0;
        r->flags |= fs->fat << REDE69_GENERATION_SHIFT;
    }
    return 1;
}
static int call(rede_request54 *r, fat32 *fs)
{
    if (!volume_path69(r, fs))
        return -1;
    u32 rc = RedeFsCall(r);
    if (fs && !r->writable)
        fs->write = 0;
    return rc == 0 ? 0 : -1;
}
static u32 mount_error115;
u32 shell_mount_error115(void)
{
    return mount_error115;
}
int shell_diskinfo115(rede_request54 *r, int check)
{
    request(r, check == 2 ? R54_DMAINFO115 : check ? R54_CHECK115 : R54_DISKINFO115, 0);
    r->result = 0xffffffffu;
    int rc = RedeFsCall(r) ? -1 : 0;
    if (rc && !r->result)
        r->result = 0xffffffffu;
    return rc;
}
static int mount290(fat32 *fs, u32 *capacity, char drive, int reuse)
{
    rede_request54 r;
    request(&r, R54_MOUNT, 0);
    if (drive != 'C' && (drive < 'E' || drive > 'Z'))
        return -1;
    fs->ctx = drive == 'C' ? 0 : (void *)(uintptr_t)drive;
    if (!volume_path69(&r, fs))
        return -1;
    r.result = 0xffffffffu;
    if (drive == 'C' && reuse)
        r.flags = REDE290_MOUNT_REUSE;
    u32 rc = RedeFsCall(&r);
    if (drive == 'C')
        mount_error115 = rc ? (r.result ? r.result : 0xffffffffu) : 0;
    if (!rc && drive != 'C' && !(r.flags >> REDE69_GENERATION_SHIFT))
        rc = REDE54_ERR;
    fs->fat = rc ? 0 : r.flags >> REDE69_GENERATION_SHIFT;
    *capacity = rc ? 0 : r.capacity;
    fs->spc = rc ? 0 : (u8)r.spc;
    fs->write = !rc && r.writable ? marker : 0;
    return rc == 0 ? 0 : -1;
}
int shell_mount_drive69(fat32 *fs, u32 *capacity, char drive)
{
    return mount290(fs, capacity, drive, 0);
}
int shell_mount54(fat32 *fs, u32 *capacity)
{
    return mount290(fs, capacity, 'C', 1);
}
int shell_eject69(fat32 *fs)
{
    rede_request54 r;
    request(&r, R54_USB_EJECT69, 0);
    if (!fs || !fs->ctx || call(&r, fs))
        return -1;
    fs->fat = 0;
    fs->write = 0;
    return 0;
}
int shell_format54(u32 op, u32 *capacity)
{
    rede_request54 r;
    request(&r, op, 0);
    u32 rc = RedeFsCall(&r);
    if (capacity)
        *capacity = r.capacity;
    return rc == 0 ? 0 : -1;
}
static int openfile(fat32 *fs, const char *p, fatfile *f, u32 op)
{
    rede_request54 r;
    if (!request(&r, op, p) || call(&r, fs))
        return -1;
    *f = (fatfile){0};
    f->fs = fs;
    f->size = r.size;
    f->user_generation = fs->fat;
    return pathcopy(f->user_path, p) ? 0 : -1;
}
int fat_open(fat32 *fs, const char *p, fatfile *f)
{
    return openfile(fs, p, f, R54_OPEN);
}
int fat_create(fat32 *fs, const char *p, fatfile *f)
{
    if (!fs->write)
        return -1;
    return openfile(fs, p, f, R54_CREATE);
}
int fat_seek(fatfile *f, u32 pos)
{
    if (pos > f->size)
        return -1;
    f->pos = pos;
    return 0;
}
static int transfer(fatfile *f, void *b, u32 n, u32 *done, u32 op)
{
    *done = 0;
    if (!f->fs || f->user_generation != f->fs->fat || (op != R54_READ && !f->fs->write))
        return -1;
    if (n && !b)
        return -1;
    while (n)
    {
        rede_request54 r;
        u32 chunk = n > REDE54_IO ? REDE54_IO : n;
        if (!request(&r, op, f->user_path))
            return -1;
        r.offset = f->pos;
        r.length = chunk;
        r.buffer = (u32)(uintptr_t)((u8 *)b + *done);
        if (!volume_path69(&r, f->fs))
            return -1;
        u32 rc = op == R54_READ ? RedeReadFile(&r) : RedeWriteFile(&r);
        if (!r.writable)
            f->fs->write = 0;
        if (rc || r.result > chunk || r.result > 0xffffffffu - f->pos)
            return -1;
        f->size = r.size;
        f->pos += r.result;
        *done += r.result;
        n -= r.result;
        if (r.result < chunk)
            return op == R54_READ ? 0 : -1;
    }
    return 0;
}
int fat_read(fatfile *f, void *b, u32 n, u32 *d)
{
    return transfer(f, b, n, d, R54_READ);
}
int fat_write(fatfile *f, const void *b, u32 n, u32 *d)
{
    return transfer(f, (void *)b, n, d, R54_WRITE);
}
int fat_write_extend(fatfile *f, const void *b, u32 n, u32 *d)
{
    return transfer(f, (void *)b, n, d, R54_EXTEND);
}
int fat_truncate(fatfile *f, u32 n)
{
    rede_request54 r;
    if (!f->fs || f->user_generation != f->fs->fat || !f->fs->write ||
        !request(&r, R54_TRUNCATE, f->user_path))
        return -1;
    r.length = n;
    if (call(&r, f->fs))
        return -1;
    f->size = r.size;
    if (f->pos > f->size)
        f->pos = f->size;
    return 0;
}
static int simple(fat32 *fs, const char *p, u32 op)
{
    rede_request54 r;
    if (op != R54_DIR && !fs->write)
        return -1;
    return !request(&r, op, p) || call(&r, fs) ? -1 : 0;
}
int fat_mkdir(fat32 *f, const char *p)
{
    return simple(f, p, R54_MKDIR);
}
int fat_rmdir(fat32 *f, const char *p)
{
    return simple(f, p, R54_RMDIR);
}
int fat_delete(fat32 *f, const char *p)
{
    return simple(f, p, R54_DELETE);
}
int fat_dos_directory(fat32 *f, const char *p)
{
    return simple(f, p, R54_DIR);
}
int fat_metadata354(fat32 *f, const char *p, u32 *stamp, u32 *size, u8 *attr)
{
    rede_request54 r;
    if (!request(&r, R54_DATE193, p))
        return -1;
    r.offset = REDE54_METADATA354;
    if (call(&r, f))
        return -1;
    *stamp = r.result;
    *size = r.size;
    *attr = (u8)r.attr;
    return 0;
}
void fat_dos_date(u16 date)
{
    (void)date; /* Kernel supplies RTC date on create. */
}
int fat_free_clusters(fat32 *f, u32 *out)
{
    rede_request54 r;
    request(&r, R54_FREE, 0);
    if (call(&r, f))
        return -1;
    *out = r.result;
    return 0;
}
int fat_dos_attr(fat32 *f, const char *p, u8 set, u8 clear, u8 *out)
{
    rede_request54 r;
    if ((set || clear) && !f->write)
        return -1;
    if (!request(&r, R54_ATTR, p))
        return -1;
    r.flags = set | ((u32)clear << 8);
    if (call(&r, f))
        return -1;
    *out = (u8)r.attr;
    return 0;
}
int fat_dos_list(fat32 *f, const char *p, fat_dos_visit visit, void *ctx)
{
    rede_dirent54 entries[REDE54_LIST];
    u32 offset = 0;
    for (;;)
    {
        rede_request54 r;
        if (!request(&r, R54_LIST, p))
            return -1;
        r.offset = offset;
        r.length = REDE54_LIST;
        r.buffer = (u32)(uintptr_t)entries;
        if (call(&r, f) || r.result > REDE54_LIST)
            return -1;
        for (u32 i = 0; i < r.result; i++)
            visit(ctx, entries[i].name, entries[i].attr, entries[i].date, entries[i].size);
        if (r.result < REDE54_LIST)
            return 0;
        if (offset > 0xffffffffu - r.result)
            return -1;
        offset += r.result;
    }
}

int fat_list130(fat32 *f, const char *p, fat_visit130 visit, void *ctx)
{
    rede_dirent130 entries[REDE54_LIST];
    u32 offset = 0;
    for (;;)
    {
        rede_request54 r;
        if (!request(&r, R54_LIST130, p))
            return -1;
        r.offset = offset;
        r.length = REDE54_LIST;
        r.buffer = (u32)(uintptr_t)entries;
        if (call(&r, f) || r.result > REDE54_LIST)
            return -1;
        for (u32 i = 0; i < r.result; i++)
            visit(ctx, entries[i].base.name, entries[i].base.attr, entries[i].created,
                  entries[i].base.date, entries[i].base.size);
        if (r.result < REDE54_LIST)
            return 0;
        if (offset > 0xffffffffu - r.result)
            return -1;
        offset += r.result;
    }
}
int fat_rename_dir130(fat32 *f, const char *from, const char *to)
{
    rede_request54 r;
    u32 n = 0;
    while (n < 256 && to[n])
        n++;
    if (n == 256 || !f->write || !request(&r, R54_RENAME_DIR130, from))
        return -1;
    r.buffer = (u32)(uintptr_t)to;
    r.length = n + 1;
    return call(&r, f);
}

int fat_remove_dir130(fat32 *f, const char *p)
{
    return simple(f, p, R54_REMOVE_DIR130);
}

int fat_rename117(fat32 *f, const char *from, const char *to, int replace)
{
    rede_request54 r;
    u32 n = 0;
    while (n < 256 && to[n])
        n++;
    if (n == 256 || !f->write || !request(&r, replace ? R54_REPLACE117 : R54_RENAME117, from))
        return -1;
    r.buffer = (u32)(uintptr_t)to;
    r.length = n + 1;
    return call(&r, f);
}
