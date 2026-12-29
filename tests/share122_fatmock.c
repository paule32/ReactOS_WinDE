/* Actual FAT32 implementation behind a host-only mock KERNEL32 ABI.
 * Namespace the driver to coexist with the shell proxy in the UI test. */
#define REDE_DOS_HOST 1
#define fat_mount115 mock_fat_mount115
#define fat_mount mock_fat_mount
#define fat_open mock_fat_open
#define fat_probe mock_fat_probe
#define fat_create_seeded mock_fat_create_seeded
#define fat_replace_seeded mock_fat_replace_seeded
#define fat_chain_map144 mock_fat_chain_map144
#define fat_seek mock_fat_seek
#define fat_read mock_fat_read
#define fat_write mock_fat_write
#define fat_alloc_cluster mock_fat_alloc_cluster
#define fat_dos_date mock_fat_dos_date
#define fat_dos_time296 mock_fat_dos_time296
#define fat_touch296 mock_fat_touch296
#define fat_stat296 mock_fat_stat296
#define fat_metadata354 mock_fat_metadata354
#define fat_list_docx369 mock_fat_list_docx369
#define fat_open_docx369 mock_fat_open_docx369
#define fat_publish_docx369 mock_fat_publish_docx369
#define fat_create mock_fat_create
#define fat_mkdir mock_fat_mkdir
#define fat_delete mock_fat_delete
#define fat_rmdir mock_fat_rmdir
#define fat_grow mock_fat_grow
#define fat_truncate mock_fat_truncate
#define fat_write_extend mock_fat_write_extend
#define fat_enum mock_fat_enum
#define fat_rename117 mock_fat_rename117
#define fat_dos_directory mock_fat_dos_directory
#define fat_dos_list mock_fat_dos_list
#define fat_free_clusters mock_fat_free_clusters
#define fat_check115 mock_fat_check115
#define fat_dos_attr mock_fat_dos_attr
#define fat_list130 mock_fat_list130
#define fat_rename_dir130 mock_fat_rename_dir130
#define fat_remove_dir130 mock_fat_remove_dir130
#include "../src/native/fat32.c"
#include "../src/userland/shell32/abi.h"
#include "../src/userland/shell32/display213.h"
#include <assert.h>
#include <string.h>

#ifndef SECTORS122
#define SECTORS122 2048u
#endif
#define FAT_SECTORS122 (SECTORS122/128u)
#define DATA_START122 (1u+2u*FAT_SECTORS122)
static u8 disk122[SECTORS122][512];
static fat32 volume122;
static unsigned fail_op122;
static unsigned display_mode_mock213=DISPLAY213_COUNT;
static int rd122(void *c, u32 l, void *b)
{
    (void)c;
    if (l >= SECTORS122)
        return -1;
    memcpy(b, disk122[l], 512);
    return 0;
}
static int wr122(void *c, u32 l, void *b)
{
    (void)c;
    if (l >= SECTORS122)
        return -1;
    memcpy(disk122[l], b, 512);
    return 0;
}
void mock_init122(void)
{
    memset(disk122, 0, sizeof disk122);
    volume122 =
        (fat32){0, rd122,          wr122, SECTORS122, 1, DATA_START122, SECTORS122 - DATA_START122,
                2, FAT_SECTORS122, 1,     2};
    memset(disk122[1] + 8, 255, 4);
    memcpy(disk122[1 + FAT_SECTORS122], disk122[1], 512);
    fail_op122 = 0;
    display_mode_mock213=DISPLAY213_COUNT;
}
void mock_fail_next122(unsigned op)
{
    fail_op122 = op;
}
int mock_dir122(const char *p)
{
    return !fat_dos_directory(&volume122, p);
}
int mock_mkdir122(const char *p)
{
    return !fat_mkdir(&volume122, p);
}
int mock_binary122(const char *p, const void *data, unsigned size)
{
    fatfile f;
    u32 n;
    if (fat_create(&volume122, p, &f) || fat_write_extend(&f, data, size, &n))
        return 0;
    return n == size;
}
int mock_file122(const char *p, const char *data)
{
    return mock_binary122(p, data, (unsigned)strlen(data));
}
int mock_read122(const char *p, char *b, unsigned cap)
{
    fatfile f;
    u32 n;
    if (!cap || fat_open(&volume122, p, &f) || f.size >= cap || fat_read(&f, b, f.size, &n) ||
        n != f.size)
        return -1;
    b[n] = 0;
    return (int)n;
}
int mock_attr122(const char *p)
{
    u8 a = 0;
    return fat_dos_attr(&volume122, p, 0, 0, &a) ? -1 : a;
}
/* The kernel ABI contains 32-bit virtual addresses. Tests use non-PIE static
 * buffers and restore the high bits for pointers into the host call stack. */
static void *ptr122(u32 p, const void *near)
{
    uintptr_t a = (uintptr_t)near;
    u32 lo = (u32)a;
    if ((u32)(p - lo) < 0x100000u || (u32)(lo - p) < 0x100000u)
        return (void *)((a & ~(uintptr_t)0xffffffffu) | p);
    return (void *)(uintptr_t)p;
}
struct listing122
{
    rede_dirent54 *e;
    unsigned skip, seen, count, cap;
};
static void visit122(void *ctx, const char *n, u8 a, u16 date, u32 size)
{
    struct listing122 *l = ctx;
    if (l->seen++ < l->skip || l->count >= l->cap)
        return;
    rede_dirent54 *e = &l->e[l->count++];
    memset(e, 0, sizeof *e);
    memcpy(e->name, n, 11);
    e->attr = a;
    e->date = date;
    e->size = size;
}
struct listing130
{
    rede_dirent130 *e;
    unsigned skip, seen, count, cap;
};
static void visit130(void *ctx, const char *n, u8 a, u16 created, u16 date, u32 size)
{
    struct listing130 *l = ctx;
    if (l->seen++ < l->skip || l->count >= l->cap)
        return;
    rede_dirent130 *e = &l->e[l->count++];
    memset(e, 0, sizeof *e);
    memcpy(e->base.name, n, 11);
    e->base.attr = a;
    e->base.date = date;
    e->base.size = size;
    e->created = created;
}
static rede_request54 upload_job;
static u8 upload_copy[REDE298_IO];
static int upload_polled;

static uint32_t upload_service(rede_request54 *r)
{
    r->result = 0;
    if (r->op <= R54_FTP_REPLACE370)
    {
        if (upload_job.op)
            return 0;
        upload_job = *r;
        static const unsigned disk_ops[] = {R54_CREATE, R54_EXTEND, R54_RENAME117, R54_REPLACE117};
        upload_job.op = disk_ops[r->op - R54_FTP_CREATE370];
        if (r->length)
        {
            assert(r->length <= sizeof upload_copy);
            memcpy(upload_copy, ptr122(r->buffer, r), r->length);
            upload_job.buffer = (uint32_t)(uintptr_t)upload_copy;
        }
        upload_polled = 0;
        r->result = FTP_IO_READY370;
        return 0;
    }
    assert(upload_job.op && !strcmp(upload_job.path, r->path));
    if (r->op == R54_FTP_CANCEL370)
        upload_job.op = 0;
    else if (upload_polled++)
    {
        r->result = RedeFsCall(&upload_job) ? FTP_IO_FAILED370 : FTP_IO_READY370;
        upload_job.op = 0;
    }
    return 0;
}
uint32_t RedeFsCall(rede_request54 *r)
{
    if (r->op >= R54_FTP_CREATE370 && r->op <= R54_FTP_CANCEL370)
        return upload_service(r);
    if (r->op == fail_op122)
    {
        fail_op122 = 0;
        return REDE54_ERR;
    }
    fatfile f;
    u32 n = 0;
    u8 a = 0;
    int rc = -1;
    r->result = r->size = r->attr = 0;
    r->capacity = volume122.total;
    r->spc = 1;
    r->writable = volume122.write != 0;
    switch (r->op)
    {
    case R54_DISPLAY_GET213:
        if(display_mode_mock213<DISPLAY213_COUNT){r->offset=display_mode_mock213;rc=0;}
        break;
    case R54_DISPLAY_SET213:
        if(r->offset<DISPLAY213_COUNT){display_mode_mock213=r->offset;rc=0;}
        break;
    case R54_MOUNT:
        rc = 0;
        break;
    case R54_DIR:
        rc = fat_dos_directory(&volume122, r->path);
        break;
    case R54_MKDIR:
        rc = fat_mkdir(&volume122, r->path);
        break;
    case R54_RMDIR:
        rc = fat_rmdir(&volume122, r->path);
        break;
    case R54_DELETE:
        rc = fat_delete(&volume122, r->path);
        break;
    case R54_OPEN:
        rc = fat_open(&volume122, r->path, &f);
        if (!rc)
            r->size = f.size;
        break;
    case R54_CREATE:
        rc = fat_create(&volume122, r->path, &f);
        break;
    case R54_ATTR:
        rc = fat_dos_attr(&volume122, r->path, (u8)r->flags, (u8)(r->flags >> 8), &a);
        r->attr = a;
        break;
    case R54_DATE193:
        if (r->offset == REDE54_METADATA354 && !r->length)
        {
            rc = fat_metadata354(&volume122, r->path, &r->result, &r->size, &a);
            r->attr = a;
        }
        break;
    case R54_READ:
    case R54_WRITE:
    case R54_EXTEND:
        if (!fat_open(&volume122, r->path, &f) && !fat_seek(&f, r->offset))
        {
            void *b = ptr122(r->buffer, r);
            rc = r->op == R54_READ    ? fat_read(&f, b, r->length, &n)
                 : r->op == R54_WRITE ? fat_write(&f, b, r->length, &n)
                                      : fat_write_extend(&f, b, r->length, &n);
            r->result = n;
            r->size = f.size;
        }
        break;
    case R54_LIST:
    {
        struct listing122 l = {ptr122(r->buffer, r), r->offset, 0, 0, r->length};
        rc = fat_dos_list(&volume122, r->path, visit122, &l);
        r->result = l.count;
        break;
    }
    case R54_RENAME117:
    case R54_REPLACE117:
        rc = fat_rename117(&volume122, r->path, ptr122(r->buffer, r), r->op == R54_REPLACE117);
        break;
    case R54_LIST130:
    {
        struct listing130 l = {ptr122(r->buffer, r), r->offset, 0, 0, r->length};
        rc = fat_list130(&volume122, r->path, visit130, &l);
        r->result = l.count;
        break;
    }
    case R54_RENAME_DIR130:
        rc = fat_rename_dir130(&volume122, r->path, ptr122(r->buffer, r));
        break;
    case R54_REMOVE_DIR130:
        rc = fat_remove_dir130(&volume122, r->path);
        break;
    case R54_FREE:
        rc = fat_free_clusters(&volume122, &r->result);
        break;
    default:
        break;
    }
    r->writable = volume122.write != 0;
    return rc ? REDE54_ERR : 0;
}
uint32_t RedeReadFile(rede_request54 *r)
{
    return RedeFsCall(r);
}
uint32_t RedeWriteFile(rede_request54 *r)
{
    return RedeFsCall(r);
}
