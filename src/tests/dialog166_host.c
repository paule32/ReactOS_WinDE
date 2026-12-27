/* Exercise the exact graphical PE document code with a fake heap and file
 * service. This does not execute the PE in Ring 3 or the real ATA driver. */
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define REDE_LEGACY_FILE_PICKER_TEST
#include "../userland/win32/editor159.c"
static int deny_alloc, deny_write, exists, deny_mount;
static unsigned mounts, lists, iso_calls;
static unsigned char disk[131072];
static u32 disk_len, write_calls;
void *GetProcessHeap(void)
{
    return (void *)1;
}
void *HeapAlloc(void *h, u32 flags, u32 n)
{
    (void)h;
    (void)flags;
    return deny_alloc ? 0 : malloc(n);
}
void *HeapReAlloc(void *h, u32 flags, void *p, u32 n)
{
    (void)h;
    (void)flags;
    return deny_alloc ? 0 : realloc(p, n);
}
int HeapFree(void *h, u32 flags, void *p)
{
    (void)h;
    (void)flags;
    free(p);
    return 1;
}
static char *clip;
static u32 clip_n;
u32 RedeClipboardSize(void)
{
    return clip_n;
}
int RedeClipboardSet(const void *p, u32 n)
{
    free(clip);
    clip = malloc(n);
    if (!clip)
        return 0;
    memcpy(clip, p, n);
    clip_n = n;
    return 1;
}
int RedeClipboardGet(void *p, u32 n)
{
    if (n != clip_n)
        return 0;
    memcpy(p, clip, n);
    return 1;
}
static int marker(void *c, u32 l, void *p)
{
    (void)c;
    (void)l;
    (void)p;
    return 0;
}
u32 shell_mount_error115(void) { return D115_PROBE; }
int shell_mount54(fat32 *f, u32 *c)
{
    mounts++;
    if (deny_mount) return -1;
    f->write = marker;
    f->fat = 0;
    *c = 0;
    return 0;
}
int shell_mount_drive69(fat32 *f, u32 *c, char d)
{
    if (d != 'E')
        return -1;
    mounts++;
    f->write = marker;
    f->fat = 7;
    *c = 0;
    return 0;
}
u32 RedeCdStat(rede_cd56 *r)
{
    if (!strcmp(r->path, "D:/"))
    {
        r->attr = 16;
        return 0;
    }
    if (!strcmp(r->path, "D:/README.TXT"))
    {
        r->attr = 0;
        r->size = 5;
        return 0;
    }
    return REDE54_ERR;
}
u32 RedeCdRead(rede_cd56 *r)
{
    assert(!strcmp(r->path, "D:/README.TXT") && r->length == 5);
    memcpy((void *)(uintptr_t)r->buffer, "Hello", 5);
    r->result = 5;
    return 0;
}
u32 RedeCdNext(rede_cd56 *r)
{
    iso_calls++;
    assert(!strcmp(r->path, "D:/"));
    if (!r->offset)
    {
        r->offset = 42;
        r->attr = 0;
        r->result = 1;
        strcpy(r->name, "README.TXT");
    }
    else
        r->result = 0;
    return 0;
}
u32 RedeFsCall(rede_request54 *r)
{
    assert(r->op == R54_LIST);
    lists++;
    r->result = 0;
    if (r->path[0] == 'E' && r->path[1] == ':')
    {
        assert(r->flags == (7u << REDE69_GENERATION_SHIFT));
        return 0;
    }
    if (r->path[0] || r->offset)
        return 0;
    rede_dirent54 *ent = (void *)(((uintptr_t)r & ~(uintptr_t)0xffffffffu) | r->buffer);
    r->result = 23;
    memset(ent, 0, sizeof(*ent) * 23);
    for (unsigned i = 0; i < 3; i++)
    {
        snprintf(ent[i].name, 12, "DIR%05u   ", i);
        ent[i].attr = 16;
    }
    for (unsigned i = 0; i < 20; i++)
        snprintf(ent[3 + i].name, 12, "FILE%04uTXT", i);
    return 0;
}
int fat_open(fat32 *f, const char *p, fatfile *d)
{
    if (!exists || strcmp(p, "NOTE    TXT"))
        return -1;
    *d = (fatfile){0};
    d->fs = f;
    d->size = disk_len;
    return 0;
}
int fat_create(fat32 *f, const char *p, fatfile *d)
{
    if (strcmp(p, "NOTE    TXT"))
        return -1;
    exists = 1;
    disk_len = 0;
    return fat_open(f, p, d);
}
int fat_read(fatfile *f, void *b, u32 n, u32 *got)
{
    if (n > disk_len - f->pos)
        n = disk_len - f->pos;
    memcpy(b, disk + f->pos, n);
    f->pos += n;
    *got = n;
    return 0;
}
int fat_write_extend(fatfile *f, const void *b, u32 n, u32 *got)
{
    if (deny_write || n > sizeof disk - f->pos)
        return -1;
    memcpy(disk + f->pos, b, n);
    f->pos += n;
    if (f->pos > disk_len)
        disk_len = f->pos;
    f->size = disk_len;
    *got = n;
    write_calls++;
    return 0;
}
int fat_truncate(fatfile *f, u32 n)
{
    if (deny_write || n > disk_len)
        return -1;
    disk_len = f->size = n;
    return 0;
}
static editor159_wire w = {.version = ED159_ABI};
static void req(unsigned op, unsigned a, unsigned b)
{
    w.op = op;
    w.a = a;
    w.b = b;
    assert(!graph_editor_entry(&w));
}
int main(void)
{
    req(0, 0, 0);
    unsigned initial_mounts=mounts;
    req(3, 2, 0);
    /* One C: mount for listing plus one successful E: probe, not a
     * redundant C: mount before opening the dialog. */
    assert(mounts==initial_mounts+2);
    assert(w.view.mode == 1);
    assert(w.drives == ((1u << 2) | (1u << 3) | (1u << 4)));
    assert(w.dir_total == 3 && w.file_total == 20);
    req(11, 8, 0);
    assert(w.dialog_rows == 8);
    req(10, 5, 1);
    assert(w.view.fp == 5 && !strcmp(w.dialog_files[0], "FILE0005.TXT"));
    unsigned m = mounts, l = lists;
    req(2, 'A', 0);
    req(2, 'B', 0);
    req(2, 8, 0);
    assert(!strcmp(w.dialog_name, "A"));
    req(10, 99, 1);
    assert(w.view.fp == 12);
    assert(mounts == m && lists == l);
    req(4, 100, 0);
    assert(!strcmp(w.view.dir, "DIR00000"));
    req(4, 4, 0);
    assert(!w.view.dir[0]);
    req(4, 5, 0);
    assert(!strcmp(w.view.dir, "DIR00000"));
    req(4, 203, 0);
    assert(w.drive == 'D' && w.file_total == 1 && iso_calls == 2);
    u32 all_drives=w.drives;
    assert((all_drives&12u)==12u);
    req(4,202,0); assert(w.drive=='C' && w.drives==all_drives);
    req(4,203,0); assert(w.drive=='D' && w.drives==all_drives);
    req(4, 130, 0);
    assert(!strcmp(w.dialog_name, "README.TXT"));
    req(4, 1, 0);
    assert(!w.view.mode && document.len == 5 && !strcmp(document.data, "Hello"));
    deny_mount=1;
    m=mounts;
    req(3, 4, 0);
    assert(mounts==m+1); /* E: discovery only, no C: mount for D:. */
    assert(w.view.mode == 2 && w.drive == 'D' && w.drives==all_drives);
    req(4,202,0); assert(w.drive=='C' && w.drives==all_drives && strstr(w.view.status,"ATA IDENTIFY failed"));
    deny_mount=0;
    req(4,203,0); assert(w.drive=='D' && w.drives==all_drives);
    puts("Stage 195: C/D round trips and C mount failure in Save As OK");
    req(4, 130, 0);
    req(4, 1, 0);
    assert(w.view.mode == 2 && strstr(w.view.status, "read-only"));
    req(4, 204, 0);
    assert(w.drive == 'E');
    req(4, 3, 0);
    assert(!w.view.mode);
    req(0, 0, 0);
    puts(
        "dialog166: drive discovery, cached typing and scroll, back/forward, ISO load and USB routing OK");
    return 0;
}
