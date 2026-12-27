/* Freestanding Linux IA-32 fixture. Uses the kernel's real stack switch
 * and ATA PIO implementation with a register-level disk model. */
#include "../kernel/userland/shell_service.h"
#include "../kernel/userland/atapi.h"

static ata_disk disk = {0x1f0, 0x3f6, 1, 1, 128};
static unsigned busy_polls, data_words, operation_count, committed;
static u8 command, device_status = 0x40, sector[512];
static ul32 current_size;
static ul_shell54 shell;
static u8 allocation[70 * 1024] __attribute__((aligned(16)));
static unsigned reserved;

static void check(int ok, unsigned line)
{
    if (!ok)
    {
#ifdef __i386__
        __asm__ volatile("int $0x80" :: "a"(1), "b"(line % 255 + 1));
#else
        __asm__ volatile("syscall" :: "a"(60L), "D"((long)(line % 255 + 1))
                         : "rcx", "r11", "memory");
#endif
        __builtin_unreachable();
    }
}
#define CHECK(x) check(!!(x), __LINE__)

void *memcpy(void *dst, const void *src, size_t n)
{
    for (size_t i = 0; i < n; i++)
        ((u8 *)dst)[i] = ((const u8 *)src)[i];
    return dst;
}
static void *allocate(void *ctx, ul32 size)
{
    (void)ctx;
    CHECK(!reserved && size <= sizeof allocation);
    reserved = 1;
    return allocation;
}
static void release(void *ctx, void *b)
{
    (void)ctx;
    CHECK(reserved && b == allocation);
    reserved = 0;
}
static int validpath(const char *s, int root)
{
    (void)root;
    for (unsigned i = 0; i < 256; i++)
        if (!s[i])
            return i != 0;
    return 0;
}
int ul_user_range(ul_platform43 *p, ul32 space, ul32 a, ul32 n, int write)
{
    (void)p;
    return space == 42 && a && n <= 512 && !write;
}
int ul_copy46(ul_platform43 *p, ul32 space, ul32 a, void *b, ul32 n, int write)
{
    CHECK(ul_user_range(p, space, a, n, write));
    memcpy(b, (const void *)(uintptr_t)a, n);
    return 1;
}
void out8(u16 port, u8 value)
{
    if (port == 0x1f6)
        CHECK(!(device_status & 0x88));
    if (port != 0x1f7)
        return;
    CHECK(device_status == 0x40);
    command = value;
    data_words = 0;
    if (command == 0xe7)
    {
        busy_polls = 512;
        device_status = 0x80;
    }
    else
    {
        CHECK(command == 0x20 || command == 0x30);
        device_status = 0x48;
    }
}
u8 in8(u16 port)
{
    CHECK(port == 0x3f6 || port == 0x1f7);
    if (busy_polls && !--busy_polls)
        device_status = 0x40;
    return device_status;
}
void out16(u16 port, u16 value)
{
    CHECK(command == 0x30 && device_status == 0x48 && port == 0x1f0 && data_words < 256);
    sector[data_words * 2] = (u8)value;
    sector[data_words * 2 + 1] = (u8)(value >> 8);
    if (++data_words == 256)
        device_status = 0x40;
}
u16 in16(u16 port)
{
    CHECK(command == 0x20 && device_status == 0x48 && port == 0x1f0 && data_words < 256);
    u16 value = sector[data_words * 2] | ((u16)sector[data_words * 2 + 1] << 8);
    if (++data_words == 256)
        device_status = 0x40;
    return value;
}
int fat_open(fat32 *fs, const char *path, fatfile *f)
{
    CHECK(fs == &shell.fs && path[0] == 'F');
    f->size = current_size;
    return 0;
}
static int fileop(ul_shell54 *s, ul_platform43 *p, ul32 owner, rede_request54 *r, void *local)
{
    CHECK(s == &shell && owner == 42 && r->path[0] == 'F' && local);
    (void)p;
    operation_count++;
    if (r->op == R54_EXTEND)
    {
        CHECK(r->length == 512 && r->offset == current_size);
        if (ata_pio_write(&disk, r->offset / 512, local))
            return -1;
        r->result = r->length;
        current_size += r->length;
    }
    else if (r->op == R54_REPLACE117)
    {
        CHECK(((char *)local)[0] == 'T');
        CHECK(!ata_pio_flush(&disk));
        committed++;
    }
    else
        CHECK(r->op == R54_DELETE);
    return 0;
}
void atapi_set_fence370(void (*fence)(void))
{
    (void)fence;
}

#ifdef __x86_64__
#define FTP_DISK_SAVED_REGS 6
#endif
#include "../kernel/userland/ftp_disk370.inc"

static ul_platform43 platform = {.alloc = allocate, .release = release};
static rede_request54 request(unsigned op)
{
    rede_request54 r = {.op = op, .path = "FT000001TMP"};
    return r;
}
static unsigned status(unsigned op)
{
    rede_request54 r = request(op);
    CHECK(!ftp_disk_request(&shell, &platform, 42, &r));
    return r.result;
}
static void submit(unsigned op, void *src, unsigned len, unsigned expected)
{
    rede_request54 r = request(op);
    r.buffer = (uintptr_t)src;
    r.offset = op == R54_FTP_APPEND370 ? current_size : 0;
    r.length = len;
    CHECK(ftp_disk_request(&shell, &platform, 41, &r) < 0);
    CHECK(!ftp_disk_request(&shell, &platform, 42, &r) && r.result == expected);
}
int main(void)
{
    static u8 data[512], readback[512];
    shell.mounted = 1;
    shell.fs.write = ata_pio_write;
    shell.ftp_space117 = 42;

    for (unsigned i = 0; i < sizeof data; i++)
        data[i] = (u8)i;
    submit(R54_FTP_APPEND370, data, sizeof data, FTP_IO_READY370);
    submit(R54_FTP_APPEND370, data, sizeof data, 0);
    for (unsigned i = 0; i < sizeof data; i++)
        data[i] = 0;
    CHECK(!operation_count && !status(R54_FTP_POLL370));

    CHECK(ul_ftp_disk_tick370(1) && busy_polls && !current_size);
    CHECK(!status(R54_FTP_POLL370));
    CHECK(ul_ftp_disk_tick370(1) && busy_polls && operation_count == 1);

    /* A foreground disk read drains the outstanding write before it can
     * select the drive. The posted bytes outlive the caller's buffer. */
    CHECK(!ata_pio_read(&disk, 0, readback));
    CHECK(current_size == 512 && status(R54_FTP_POLL370) == FTP_IO_READY370);
    for (unsigned i = 0; i < sizeof readback; ++i)
        CHECK(readback[i] == (u8)i);

    static char dest[] = "TARGET  BIN";
    submit(R54_FTP_REPLACE370, dest, sizeof dest, FTP_IO_READY370);
    CHECK(ul_ftp_disk_tick370(1) && !committed && !status(R54_FTP_POLL370));
    unsigned slices = 0;
    while (ul_ftp_disk_tick370(1))
        CHECK(++slices < 16);
    CHECK(committed == 1 && status(R54_FTP_POLL370) == FTP_IO_READY370);

    submit(R54_FTP_APPEND370, data, sizeof data, FTP_IO_READY370);
    CHECK(!status(R54_FTP_CANCEL370) && !ul_ftp_disk_tick370(1));
    CHECK(operation_count == 2);
    submit(R54_FTP_APPEND370, data, sizeof data, FTP_IO_READY370);
    shell.dos_epoch288++;
    CHECK(!ul_ftp_disk_tick370(1) && status(R54_FTP_POLL370) == FTP_IO_FAILED370);
    CHECK(operation_count == 2);

    submit(R54_FTP_APPEND370, data, sizeof data, FTP_IO_READY370);
    CHECK(ul_ftp_disk_tick370(1) && busy_polls);
    CHECK(status(R54_FTP_CANCEL370) == FTP_IO_READY370);
    CHECK(!busy_polls && current_size == 1024 && committed == 1);
    CHECK(!ul_ftp_disk_tick370(1));
    ul_ftp_disk_drop370(&shell, &platform);
    CHECK(!reserved);
    return 0;
}
