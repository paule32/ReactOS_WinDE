/* FAT32 superfloppy quick format. All I/O is supplied by the caller.
 * No partition-table writes, no host filesystem access, no implicit format. */
#ifndef REDE_FORMAT30_H
#define REDE_FORMAT30_H
#include "../native.h"
static inline void fmt32(u8 *p, u32 v)
{
    for (int i = 0; i < 4; i++)
        p[i] = (u8)(v >> (i * 8));
}
static inline void fmt16(u8 *p, u32 v)
{
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
}
static u32 fmtget(const u8 *p)
{
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24;
}
static int fmt_equal(const u8 *p, const char *q, int n)
{
    for (int i = 0; i < n; i++)
        if (p[i] != (u8)q[i])
            return 0;
    return 1;
}
#ifndef REDE_SHELL54
/* Restrict destructive operations to a blank sector or our own superfloppy.
 * A blank sector is not proof that the rest of the disk is empty. */
static int format_allowed(const u8 *b)
{
    int any = 0;
    for (int i = 0; i < 512; i++)
        any |= b[i];
    return !any || (fmt_equal(b + 3, "REDE2026", 8) && fmtget(b + 67) == 0x52454445u &&
                    b[510] == 0x55 && b[511] == 0xaa && fmtget(b + 28) == 0);
}
static int fmt_same(const u8 *a, const u8 *b)
{
    for (int i = 0; i < 512; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
typedef struct
{
    const char *phase;
    const char *operation;
    u32 lba, done, total;
} format_report;
static format_report fmt_report;
static void (*fmt_progress)(const format_report *);
static int fmt_write_checked(void *ctx, sector_io read, sector_io write, u32 lba, u8 *b)
{
    u8 check[512];
    fmt_report.lba = lba;
    fmt_report.operation = "WRITE";
    if (write(ctx, lba, b))
        return -1;
    fmt_report.operation = "READ BACK";
    if (read(ctx, lba, check))
        return -1;
    fmt_report.operation = "COMPARE";
    if (!fmt_same(b, check))
        return -1;
    fmt_report.done++;
    if (fmt_progress && (!(fmt_report.done & 63) || fmt_report.done == fmt_report.total))
        fmt_progress(&fmt_report);
    return 0;
}
static int format_geometry(u32 total, u32 *spc, u32 *spf)
{
    if (total < 131072u || total > 16777216u)
        return -1; /* 64 MiB - 8 GiB */
    *spc = total >= 540000u ? 8 : 1;
    *spf = (total / *spc + 129) / 128;
    u32 n = (total - 32 - 2 * *spf) / *spc;
    return n >= 65525 && n < 0xffffff5 && *spf >= (n + 129) / 128 ? 0 : -1;
}
static int format_volume(void *ctx, sector_io read, sector_io write, u32 total)
{
    u8 b[512], zero[512] = {0};
    u32 spc, spf;
    fmt_report = (format_report){"Preflight", "VALIDATE", 0, 0, 0};
    if (!read || !write || format_geometry(total, &spc, &spf))
        return -1;
    fmt_report.operation = "READ SECTOR";
    if (read(ctx, 0, b))
        return -1;
    fmt_report.operation = "PROTECTION";
    if (!format_allowed(b))
        return -1;
    fmt_report.total = 32 + 2 * spf + spc + 4;
    fmt_report.phase = "Reserved sectors";
    /* Invalidate the primary BPB first. Publish it only after all metadata. */
    for (u32 l = 0; l < 32; l++)
        if (fmt_write_checked(ctx, read, write, l, zero))
            return -2;
    fmt_report.phase = "FAT tables";
    for (u32 i = 0; i < spf; i++)
    {
        u8 *p = zero;
        if (!i)
        {
            for (int j = 0; j < 512; j++)
                b[j] = 0;
            fmt32(b, 0x0ffffff8);
            fmt32(b + 4, 0x0fffffff);
            fmt32(b + 8, 0x0fffffff);
            p = b;
        }
        if (fmt_write_checked(ctx, read, write, 32 + i, p) ||
            fmt_write_checked(ctx, read, write, 32 + spf + i, p))
            return -2;
    }
    fmt_report.phase = "Root directory";
    for (u32 i = 0; i < spc; i++)
        if (fmt_write_checked(ctx, read, write, 32 + 2 * spf + i, zero))
            return -2;
    for (int j = 0; j < 512; j++)
        b[j] = 0;
    fmt32(b, 0x41615252);
    fmt32(b + 484, 0x61417272);
    fmt32(b + 488, 0xffffffffu);
    fmt32(b + 492, 0xffffffffu);
    b[510] = 0x55;
    b[511] = 0xaa;
    fmt_report.phase = "FSInfo";
    if (fmt_write_checked(ctx, read, write, 1, b) || fmt_write_checked(ctx, read, write, 7, b))
        return -2;
    for (int j = 0; j < 512; j++)
        b[j] = 0;
    b[0] = 0xeb;
    b[1] = 0x58;
    b[2] = 0x90;
    for (int j = 0; j < 8; j++)
        b[3 + j] = "REDE2026"[j];
    fmt16(b + 11, 512);
    b[13] = (u8)spc;
    fmt16(b + 14, 32);
    b[16] = 2;
    b[21] = 0xf8;
    fmt16(b + 24, 63);
    fmt16(b + 26, 255);
    fmt32(b + 32, total);
    fmt32(b + 36, spf);
    fmt32(b + 44, 2);
    fmt16(b + 48, 1);
    fmt16(b + 50, 6);
    b[64] = 0x80;
    b[66] = 0x29;
    fmt32(b + 67, 0x52454445);
    for (int j = 0; j < 11; j++)
        b[71 + j] = "REACTOS DE "[j];
    for (int j = 0; j < 8; j++)
        b[82 + j] = "FAT32   "[j];
    b[510] = 0x55;
    b[511] = 0xaa;
    fmt_report.phase = "Boot sectors";
    if (fmt_write_checked(ctx, read, write, 6, b) || fmt_write_checked(ctx, read, write, 0, b))
        return -2;
    fmt_report.phase = "Final FAT mount";
    fmt_report.operation = "MOUNT";
    fmt_report.lba = 0;
    fat32 fs;
    return fat_mount(&fs, ctx, read, write, total) ? -3 : 0;
}
#endif /* !REDE_SHELL54 */
#endif
