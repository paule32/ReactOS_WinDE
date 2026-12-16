/* Production FAT, sequential service and publication. Only the disk and
   process memory boundary are modeled. */
#include "../kernel/userland/shell_service.h"
#include "../native/textui/format.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static u8 disk[32768][512], memory[9000000];
static int failWrite, corrupt, reads, writes, fatWrites, failMirror;
static int rd(void *ctx, u32 sector, void *buf)
{
    (void)ctx;
    assert(sector < 32768);
    reads++;
    memcpy(buf, disk[sector], 512);
    if (corrupt && sector > 64)
    {
        ((u8 *)buf)[0] ^= 1;
        corrupt = 0;
    }
    return 0;
}
static int wr(void *ctx, u32 sector, void *buf)
{
    (void)ctx;
    assert(sector < 32768);
    writes++;
    if (sector >= 1 && sector < 17)
        fatWrites++;
    if (failMirror && sector >= 9 && sector < 17)
        return -1;
    if (failWrite && sector > 64)
    {
        failWrite = 0;
        return -1;
    }
    memcpy(disk[sector], buf, 512);
    return 0;
}
int ul_user_range(ul_platform43 *p, ul32 space, ul32 at, ul32 n, int write)
{
    (void)p;
    (void)space;
    (void)write;
    return at > 0 && at < sizeof memory && n && n <= sizeof memory - at;
}
int ul_copy46(ul_platform43 *p, ul32 space, ul32 at, void *buf, ul32 n, int write)
{
    if (!ul_user_range(p, space, at, n, write))
        return 0;
    if (write)
        memcpy(memory + at, buf, n);
    else
        memcpy(buf, memory + at, n);
    return 1;
}
extern int fat_dos_attr(fat32 *, const char *, u8, u8, u8 *);
static int writable(ul_shell54 *s, const char *path)
{
    u8 a;
    return s->fs.write && !fat_dos_attr(&s->fs, path, 0, 0, &a) && !(a & 1);
}
#include "../kernel/userland/store250.inc"
static ul_shell54 host;
static u8 block[4096];
static rede_request54 r;
enum
{
    DATA = 4096,
    PREVIOUS = 4400000
};
static int put(const char *file, unsigned size, int old)
{
    rede_store250 d = {DATA, PREVIOUS, old + 1};
    memcpy(memory + 32, &d, sizeof d);
    r = (rede_request54){.op = R54_STORE250, .length = size, .buffer = 32};
    strcpy(r.path, file);
    return stream250(&host, 0, 1, &r, block);
}
static void get(const char *file, int size)
{
    r = (rede_request54){.op = R54_FETCH250, .length = 4300000, .buffer = PREVIOUS};
    strcpy(r.path, file);
    assert(!stream250(&host, 0, 1, &r, block) && r.result == (unsigned)size);
}
static int stop_read263(void) { return 1; }
int main(void)
{
    host.fs = (fat32){0, rd, wr, 8192, 1, 17, 1022, 2, 8, 8, 2};
    memset(disk[1] + 8, 255, 4);
    memcpy(disk[9], disk[1], 512);
    fatfile other;
    assert(!fat_create(&host.fs, "PNT00000TMP", &other));
    const char *target = "SAMPLE  BMP";
    for (unsigned i = 0; i < 2097152; i++)
        memory[DATA + i] = (u8)(i * 29 + 23);
    int size = 921654;
    assert(!put(target, size, -1));
    printf("640x480: %d reads, %d writes including verification\n", reads, writes);
    assert(reads < 4000 && writes < 2000);
    assert(!fat_open(&host.fs, "PNT00000TMP", &other));
    assert(fat_open(&host.fs, "PNT00001TMP", &other));
    get(target, size);
    assert(!memcmp(memory + DATA, memory + PREVIOUS, size));
    int previousWrites = writes;
    host.poll_read263 = stop_read263;
    assert(stream250(&host, 0, 1, &r, block) < 0 && host.read_break263);
    assert(writes == previousWrites);
    host.poll_read263 = 0;
    host.read_break263 = 0;
    get(target, size);
    assert(!memcmp(memory + DATA, memory + PREVIOUS, size));
    /* Updating a full canvas must not perform two FAT writes per cluster. */
    fatWrites = reads = 0;
    memory[DATA + size - 1] ^= 0x80;
    assert(!put(target, size, size));
    printf("Stage 253 replace: %d FAT writes, %d sector reads\n", fatWrites, reads);
    assert(fatWrites <= 24 && reads < 3800);
    get(target, size);
    assert(!memcmp(memory + DATA, memory + PREVIOUS, size));
    assert(!memcmp(disk[1], disk[9], 4096));
    assert(put(target, size, -1) && r.result == STORE250_CHANGED);
    memory[PREVIOUS + 5] ^= 1;
    assert(put(target, size, size) && r.result == STORE250_CHANGED);
    memory[PREVIOUS + 5] ^= 1;
    failWrite = 1;
    assert(put(target, size, size) && r.result == STORE250_WRITE);
    get(target, size);
    assert(!memcmp(memory + DATA, memory + PREVIOUS, size));
    corrupt = 1;
    assert(put("BAD     BMP", size, -1) && r.result == STORE250_VERIFY);
    assert(fat_open(&host.fs, "BAD     BMP", &other));
    assert(!fat_mkdir(&host.fs, "TEST       "));
    assert(!put("TEST       /FILE    GIF", 5555, -1));
    memory[DATA + 100] = 72;
    assert(!put(target, 18045, size));
    get(target, 18045);
    assert(!memcmp(memory + DATA, memory + PREVIOUS, 18045));
    assert(!memcmp(disk[1], disk[9], 4096));
    assert(!put("LARGE   BMP", 2097153, -1));
    assert(put("HUGE    BMP", UL_VM_HIGH - UL_VM_LOW + 1u, -1));
    assert(!put("EMPTY   PRG", 0, -1));
    get("EMPTY   PRG", 0);
    /* A 4 MiB source plus one byte must round-trip on both FATs even
       when the old DBIDE temporary name is already in use. */
    memset(disk, 0, sizeof disk);
    host.fs = (fat32){0, rd, wr, 32768, 1, 65, 4087, 2, 32, 8, 2};
    memset(disk[1]+8,255,4);
    memcpy(disk[33],disk[1],512);
    assert(!fat_create(&host.fs,"DB241   TMP",&other));
    assert(!fat_create(&host.fs,"PNT00000TMP",&other));
    const unsigned large = 4194304;
    for (unsigned j = 0; j <= large; j++) memory[DATA+j] = (u8)(j * 17 + 3);
    assert(!put("BIG     WFM",large,-1));
    get("BIG     WFM",large);
    assert(!memcmp(memory+DATA,memory+PREVIOUS,large));
    memory[DATA+100] ^= 3;
    assert(!put("BIG     WFM",large+1,large));
    get("BIG     WFM",large+1);
    assert(!memcmp(memory+DATA,memory+PREVIOUS,large+1));
    assert(!memcmp(disk[1],disk[33],32*512));
    assert(!fat_open(&host.fs,"DB241   TMP",&other));
    assert(!fat_open(&host.fs,"PNT00000TMP",&other));
    assert(fat_open(&host.fs,"PNT00001TMP",&other));
    host.fs = (fat32){0, rd, wr, 8192, 1, 17, 1022, 2, 8, 8, 2};
    /* One-sector clusters, fragmented free space and a short final sector. */
    memset(disk, 0, sizeof disk);
    host.fs.spc = 1;
    for (unsigned c = 2; c < 1024; c += 2)
        memset(disk[1 + c / 128] + (c % 128) * 4, 255, 4);
    memcpy(disk[9], disk[1], 4096);
    assert(!put(target, 65539, -1));
    get(target, 65539);
    assert(!memcmp(memory + DATA, memory + PREVIOUS, 65539));
    fatWrites = 0;
    assert(!fat_delete(&host.fs, target));
    assert(fatWrites == 6 && !memcmp(disk[1], disk[9], 4096));
    for (unsigned c = 2; c < 1024; c++)
        assert(disk[1 + c / 128][(c % 128) * 4] == ((c & 1) ? 0 : 255));
    assert(!put(target, 1024, -1));
    failMirror = 1;
    assert(fat_delete(&host.fs, target) && !host.fs.write);
    puts("Stage 250: compare, replace, collision, subfolder, short write and readback failure OK");
    return 0;
}
