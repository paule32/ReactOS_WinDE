#include "ping_pe.h"
#include "../common/pepack299.h"
static u32 le32(const u8 *p)
{
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24;
}
static u16 le16(const u8 *p)
{
    return (u16)((u32)p[0] | (u32)p[1] << 8);
}
static void copy(u8 *d, const u8 *s, u32 n)
{
    while (n--)
        *d++ = *s++;
}
/* Intentionally narrow loader, NOT an arbitrary supervisor-mode EXE loader.
 * Both header/section bounds and identity must pass before any image write. */
int ping_pe_map(const u8 *f, u32 n, const u8 *trusted, u32 tn, u8 *image, u32 cap)
{
    if (!f || !trusted || !image || n < 1024 || n > 4608 || n != tn || cap < 8192)
        return -1;
    for (u32 i = 0; i < n; i++)
        if (f[i] != trusted[i])
            return -1;
    if (le16(f) != 0x5a4d || le32(f + 0x3c) != 0x80 || le32(f + 0x80) != 0x4550 ||
        le16(f + 0x84) != 0x14c || le16(f + 0x86) != 1 || le16(f + 0x94) != 224 ||
        le16(f + 0x96) != 0x103)
        return -1;
    const u8 *o = f + 0x98, *s = o + 224;
    if (le16(o) != 0x10b || le32(o + 16) != 0x1000 || le32(o + 28) != REDE_PING_IMAGE ||
        le32(o + 32) != 4096 || le32(o + 36) != 512 || le32(o + 56) != 8192 ||
        le32(o + 60) != 512 || le16(o + 68) != 3 || le32(o + 92) != 16)
        return -1;
    for (u32 i = 96; i < 224; i++)
        if (o[i])
            return -1;
    u32 vs = le32(s + 8), raw = le32(s + 16), logical = raw;
    unsigned marker=le32(o+52), disk=n-512;
    int packed=marker==PE299_MARKER || marker==PE361_MARKER;
    if ((marker && !packed) || !raw || raw>4096 || (raw&511) || le32(s+12)!=4096 ||
        le32(s+20)!=512 || le32(s+36)!=0x60000020 ||
        (marker!=PE361_MARKER && disk!=raw)) return -1;
    if (marker==PE299_MARKER) logical=pe299_size(f+512,disk,512);
    if (!vs || vs>logical || logical>4096) return -1;
    for (u32 i=0;i<8192;++i) image[i]=0;
    copy(image,f,512);
    if (packed) {
        if (!pe299_decode(f+512,disk,512,image+4096,logical)) return -1;
        for (u32 i=0;i<4;++i) {
            image[0x98+52+i]=0;
            image[0x98+224+16+i]=(u8)(logical>>(8*i));
        }
    } else copy(image+4096,f+512,logical);
    return 0;
}
int ping_pe_read(fat32 *fs, u8 *out, u32 cap, u32 *n)
{
    fatfile f;
    *n = 0;
    if (!fs || fat_open(fs, "PING    EXE", &f) || f.size > cap)
        return -1;
    return fat_read(&f, out, f.size, n) || *n != f.size ? -1 : 0;
}
/* Install only if absent. Never overwrite an existing executable, even if
 * incompatible; the user may explicitly replace it after closing QEMU. */
int ping_pe_install(fat32 *fs, const u8 *data, u32 n)
{
    fatfile f;
    u32 written;
    if (!fs || !data || !n || n > 4608)
        return -1;
    if (!fat_open(fs, "PING    EXE", &f))
        return 0;
    if (fat_create(fs, "PING    EXE", &f))
        return -1;
    if (fat_write_extend(&f, data, n, &written) || written != n)
    {
        fat_delete(fs, "PING    EXE");
        return -1;
    }
    return 1;
}
#ifdef REDE_PING_PE
#include "ping_image_generated.h"
int native_ping_install(fat32 *fs)
{
    return ping_pe_install(fs, rede_ping_file, sizeof rede_ping_file);
}
static void app_output(void *ctx, const char *message)
{
    con_output(ctx, message);
}
static int app_start(void *ctx, const char *host, unsigned count)
{
    return con_ping_start(ctx, native_net_state(), host, count);
}
int con_ping_exe(con_state *s, fat32 *fs, const char *arg)
{
    u8 file[4608];
    u32 n;
    if (!fs)
    {
        con_output(s, "PING.EXE: C: drive not available");
        return 1;
    }
    if (ping_pe_read(fs, file, sizeof file, &n))
    {
        con_output(s, "PING.EXE: file missing or read error");
        return 1;
    }
#ifdef REDE_PING_PE_HOST_TEST
    /* Host tests verify the real file/loader path; only the instruction
     * execution is replaced by the identical program compiled for the host. */
    u8 host_image[8192];
    u8 *image = host_image;
    int (*entry)(const rede_ping_api *, const char *) = ping_entry;
#else
    u8 *image = (u8 *)REDE_PING_IMAGE;
    int (*entry)(const rede_ping_api *, const char *) = (void *)(REDE_PING_IMAGE + 4096u);
#endif
    int result=ping_pe_map(file, n, rede_ping_file, sizeof rede_ping_file, image, 8192);
#ifdef REDE_PING_PLAIN299
    if (result) result=ping_pe_map(file,n,rede_ping_plain299,sizeof rede_ping_plain299,image,8192);
#endif
    if (result)
    {
        con_output(s, "PING.EXE: incompatible or modified program");
        return 1;
    }
    const rede_ping_api api = {REDE_PING_ABI, s, app_output, app_start};
    int r = entry(&api, arg);
    if (r < 0)
        con_output(s, "PING.EXE: entry point failed");
    return 1;
}
#endif
