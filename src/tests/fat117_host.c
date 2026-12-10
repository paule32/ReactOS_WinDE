#include "../native/native.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static u8 disk[128][512];
static int fail = -1;
static int rd(void *c, u32 l, void *b)
{
    (void)c;
    if (l >= 128)
        return -1;
    memcpy(b, disk[l], 512);
    return 0;
}
static int wr(void *c, u32 l, void *b)
{
    (void)c;
    if (l >= 128 || (int)l == fail)
        return -1;
    memcpy(disk[l], b, 512);
    return 0;
}
static void add(fat32 *f, const char *p, const char *data)
{
    fatfile a;
    u32 n;
    assert(!fat_create(f, p, &a));
    assert(!fat_write_extend(&a, data, strlen(data), &n) && n == strlen(data));
}
static void check(fat32 *f, const char *p, const char *data)
{
    fatfile a;
    char b[32];
    u32 n;
    assert(!fat_open(f, p, &a));
    assert(!fat_read(&a, b, sizeof b, &n) && n == strlen(data) && !memcmp(b, data, n));
}
int main(void)
{
    fat32 f = {0, rd, wr, 128, 1, 3, 125, 2, 1, 1, 2};
    memset(disk[1] + 8, 255, 4);
    memcpy(disk[2], disk[1], 512);
    fatfile a;
    add(&f, "OLD     TXT", "old");
    add(&f, "TEMP    TMP", "new");
    assert(fat_rename117(&f, "TEMP    TMP", "OLD     TXT", 0));
    check(&f, "OLD     TXT", "old");
    assert(!fat_rename117(&f, "TEMP    TMP", "OLD     TXT", 1));
    check(&f, "OLD     TXT", "new");
    assert(fat_open(&f, "TEMP    TMP", &a));
    assert(!fat_rename117(&f, "OLD     TXT", "NEW     TXT", 0));
    check(&f, "NEW     TXT", "new");
    assert(fat_open(&f, "OLD     TXT", &a));
    assert(!fat_mkdir(&f, "SUB        "));
    add(&f, "SUB        /OLD     TXT", "nested");
    assert(fat_rename117(&f, "NEW     TXT", "SUB        /NEW     TXT", 0));
    check(&f, "SUB        /OLD     TXT", "nested");
    add(&f, "TEMP    TMP", "other");
    fail = 3;
    assert(fat_rename117(&f, "TEMP    TMP", "NEW     TXT", 1));
    assert(!f.write);
    check(&f, "NEW     TXT", "new");
    puts(
        "real FAT: replace, collision, rename, nested path, cross-dir rejection, failed-write lock OK");
    return 0;
}
