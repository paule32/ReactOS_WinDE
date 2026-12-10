#ifdef REDE_RETRO30
#include "retro/retro.h"
#endif
#include "native.h"
#ifdef REDE_PNG30
#include "image/png.h"
#endif
#ifdef REDE_PING_PE
#include "ping_pe.h"
#endif
/* Private Stage 28 module, all calls serialized by the kernel idle loop. */
#define CM_BYTES (32u*40u+32u*108u)
#define SNAP_BYTES (CM_BYTES+4u)
static ata_disk disk;
static fat32 volume;
static fatfile ha, hb, source;
#ifdef REDE_HIVES160
static fatfile hive160;
#endif
static ttf font;
static raster_work workspace;
static u8 mask[64 * 64], snapshot[SNAP_BYTES], saved[SNAP_BYTES];
#define FONT_CACHE_SLOTS 8u
#define FONT_CACHE_BLOCK 4096u
static u8 cache[FONT_CACHE_SLOTS][FONT_CACHE_BLOCK];
static u32 cache_at[FONT_CACHE_SLOTS], cache_len[FONT_CACHE_SLOTS], sequence;
static void cache_reset(void)
{
    for (u32 i = 0; i < FONT_CACHE_SLOTS; i++)
        cache_len[i] = 0;
}
static int mounted, have_saved, font_ready, font_io_error, registry_load_io;
#ifdef REDE_RETRO30
#include "retro/c64_storage186.inc"
#endif
static void copy(void *d, const void *s, u32 n)
{
    u8 *a = d;
    const u8 *b = s;
    while (n--)
        *a++ = *b++;
}
static int equal(const void *a, const void *b, u32 n)
{
    const u8 *x = a, *y = b;
    while (n--)
        if (*x++ != *y++)
            return 0;
    return 1;
}
static u32 get(const u8 *p)
{
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24;
}
static void put(u8 *p, u32 v)
{
    for (u32 i = 0; i < 4; i++)
        p[i] = (u8)(v >> (i * 8));
}
static int name_ok(const u8 *p)
{
    for (u32 i = 0; i < 32; i++)
    {
        u8 c = p[i];
        if (!c)
            return i != 0;
        if (c < 32 || c > 126 || c == '/' || c == '\\')
            return 0;
    }
    return 0;
}
/* The old CM format is private ASCII, bounded to 32 keys and 32 values. */
static int snapshot_ok(const u8 *p)
{
    u32 n = get(p);
    const u8 *k = p + 4, *v = k + 32 * 40;
    if (n < 2 || n > 33 || get(k) != 0xffffffffu)
        return 0;
    for (u32 i = 1; i < 32; i++)
    {
        u32 parent = get(k + i * 40);
        if (!parent)
            continue;
        if (i + 1 >= n || parent > i || !get(k + (parent - 1) * 40) || !name_ok(k + i * 40 + 4))
            return 0;
    }
    for (u32 i = 0; i < 32; i++, v += 108)
    {
        u32 id = get(v), type = get(v + 4), len = get(v + 8);
        if (!id)
            continue;
        if (id >= n || !get(k + (id - 1) * 40) || !name_ok(v + 12) || !len || len > 64)
            return 0;
        if (type == 4 && len != 4)
            return 0;
        if (type == 1 && v[44 + len - 1])
            return 0;
        if (type == 7 && (len < 2 || v[44 + len - 1] || v[44 + len - 2]))
            return 0;
        if (type != 1 && type != 3 && type != 4 && type != 7)
            return 0;
    }
    return 1;
}
static int ensure(const char *n, fatfile *f, u32 bytes)
{
    if (fat_open(&volume, n, f) && fat_create(&volume, n, f))
        return -1;
    if (f->size < bytes && fat_grow(f, bytes))
        return -1;
    return 0;
}
/* Only the dedicated REDE FAT32 superfloppy on primary slave is writable. */
int native_attach(void *ctx, sector_io reader, sector_io writer, u32 sectors, void *keys, u32 *next)
{
    u8 b[512];
    mounted = 0;
    have_saved = 0;
    sequence = 0;
    registry_load_io = 0;
    font_ready = 0;
    cache_reset();
    if (!reader || !writer || reader(ctx, 0, b) || !equal(b + 3, "REDE2026", 8) ||
        get(b + 67) != 0x52454445u)
        return -1;
    int mount = fat_mount(&volume, ctx, reader, writer, sectors);
    if (mount)
        return mount;
#ifdef REDE_HIVES160
    /* ISO is read-only. Persist on C:/WIN32/HIVES.R32, not on the CD. */
    if (fat_open(&volume, "WIN32      /HIVES   R32", &hive160))
    {
        (void)fat_mkdir(&volume, "WIN32      ");
        if (ensure("WIN32      /HIVES   R32", &hive160, 16384))
            return volume.write ? -1 : FAT_MOUNT_MIRROR;
    }
    else if (hive160.size != 16384)
        return -1;
#else
    if (ensure("HIVEA   DAT", &ha, 8192) || ensure("HIVEB   DAT", &hb, 8192))
        return volume.write ? -1 : FAT_MOUNT_MIRROR;
#endif
    mounted = 1;
#ifdef REDE_RETRO30
    retro_c64_bind_storage(c64_fat_io186);
#endif
#ifdef REDE_PING_PE
    /* A failed install does not prevent FAT32 or the registry from working. */
    (void)native_ping_install(&volume);
    if (!volume.write)
    {
        mounted = 0;
        return FAT_MOUNT_MIRROR;
    }
#endif
#ifdef REDE_HIVES160
    int load = hive_load160(&hive160, snapshot, SNAP_BYTES, &sequence, snapshot_ok);
    /* Migrate the previous two-file format without deleting it. Only use legacy
 * data when neither new slot validates, never on a new-hive I/O failure. */
    if (load == -1 && !fat_open(&volume, "HIVEA   DAT", &ha) &&
        !fat_open(&volume, "HIVEB   DAT", &hb))
    {
        load = hive_load_checked(&ha, &hb, snapshot, SNAP_BYTES, &sequence, snapshot_ok);
        if (!load)
        {
            if (sequence == 0xffffffffu ||
                hive_save160(&hive160, snapshot, SNAP_BYTES, sequence + 1))
                registry_load_io = 1;
            else
                sequence++;
        }
    }
#else
    int load = hive_load_checked(&ha, &hb, snapshot, SNAP_BYTES, &sequence, snapshot_ok);
#endif
    if (load == HIVE_LOAD_IO)
        registry_load_io = 1;
    if (!load)
    {
        *next = get(snapshot);
        copy(keys, snapshot + 4, CM_BYTES);
        copy(saved, snapshot, SNAP_BYTES);
        have_saved = 1;
        return 1;
    }
    return 0;
}
int native_start(void *keys, u32 *next)
{
    u8 b[512];
    disk = (ata_disk){0x1f0, 0x3f6, 1, 0, 0};
    mounted = 0;
    if (ata_pio_identify(&disk) || ata_pio_read(&disk, 0, b) || !equal(b + 3, "REDE2026", 8) ||
        get(b + 67) != 0x52454445u)
        return -1;
    disk.writable = 1;
    int result = native_attach(&disk, ata_pio_read, ata_pio_write, disk.sectors, keys, next);
    if (result < 0)
        disk.writable = 0;
    return result;
}
int native_sync(const void *keys, u32 next)
{
    if (!mounted)
        return NATIVE_REG_UNMOUNTED;
    if (!volume.write)
        return NATIVE_REG_FAT_LOCKED;
    /* Do not overwrite an unreadable hive from boot. The RAM registry
       remains available; reboot after correcting the storage problem. */
    if (registry_load_io)
        return NATIVE_REG_LOAD_IO;
    put(snapshot, next);
    copy(snapshot + 4, keys, CM_BYTES);
    if (!snapshot_ok(snapshot))
        return NATIVE_REG_INVALID;
    if (have_saved && equal(snapshot, saved, SNAP_BYTES))
        return 0;
    if (sequence == 0xffffffffu)
        return NATIVE_REG_SEQUENCE;
    #ifdef REDE_HIVES160
    int r = hive_save160(&hive160, snapshot, SNAP_BYTES, sequence + 1);
#else
    int r = hive_save(&ha, &hb, snapshot, SNAP_BYTES, sequence + 1);
#endif
    if (r)
    {
        if (r == HIVE_SAVE_HEADER)
            return NATIVE_REG_HEADER;
        if (r == HIVE_SAVE_PAYLOAD)
            return NATIVE_REG_PAYLOAD;
        if (r == HIVE_SAVE_COMMIT)
            return NATIVE_REG_COMMIT;
        return NATIVE_REG_CAPACITY;
    }
    sequence++;
    copy(saved, snapshot, SNAP_BYTES);
    have_saved = 1;
    return 1;
}
/* Eight 4 KiB read-at cache lines avoid repeated ATA reads while moving
   between cmap, loca, hmtx and glyf. Reset on every file switch. */
static int font_read(void *ctx, u32 pos, void *out, u32 n)
{
    fatfile *f = ctx;
    u8 *p = out;
    if (pos > f->size || n > f->size - pos)
        return -1;
    while (n)
    {
        u32 base = pos & ~(FONT_CACHE_BLOCK - 1),
            slot = (base / FONT_CACHE_BLOCK) % FONT_CACHE_SLOTS;
        if (base != cache_at[slot] || !cache_len[slot])
        {
            cache_len[slot] = 0;
            if (fat_seek(f, base) || fat_read(f, cache[slot], FONT_CACHE_BLOCK, &cache_len[slot]) ||
                !cache_len[slot])
            {
                cache_len[slot] = 0;
                font_io_error = 1;
                return -1;
            }
            cache_at[slot] = base;
        }
        u32 off = pos - base;
        if (off >= cache_len[slot])
            return -1;
        u32 take = cache_len[slot] - off;
        if (take > n)
            take = n;
        copy(p, cache[slot] + off, take);
        p += take;
        pos += take;
        n -= take;
    }
    return 0;
}
int native_font_open(void)
{
    font_ready = 0;
    if (!mounted)
        return -1;
    if (fat_open(&volume, "FONT    TTF", &source) && fat_open(&volume, "SYSTEM  TTF", &source))
        return -1;
    cache_reset();
    if (ttf_open(&font, &source, font_read, source.size))
        return -1;
    font_ready = 1;
    return 0;
}
/* Copy to a separately named installed resource; never overwrite existing bytes. */
int native_font_install(void)
{
    fatfile dst;
    u8 b[512], v[512];
    u32 d, n;
    if (!font_ready || !mounted)
        return -1;
    int exists = !fat_open(&volume, "SYSTEM  TTF", &dst);
    if (exists && dst.size)
    {
        if (dst.size != source.size)
            return -1;
        for (u32 pos = 0; pos < source.size; pos += n)
        {
            n = source.size - pos;
            if (n > 512)
                n = 512;
            if (font_read(&source, pos, b, n) || fat_seek(&dst, pos) || fat_read(&dst, v, n, &d) ||
                d != n || !equal(b, v, n))
                return -1;
        }
        return 0;
    }
    if (!exists && fat_create(&volume, "SYSTEM  TTF", &dst))
        return -1;
    if (fat_grow(&dst, source.size))
        return -1;
    for (u32 pos = 0; pos < source.size; pos += n)
    {
        n = source.size - pos;
        if (n > 512)
            n = 512;
        if (font_read(&source, pos, b, n) || fat_seek(&dst, pos) || fat_write(&dst, b, n, &d) ||
            d != n)
            return -1;
    }
    return 0;
}
static int signed_be16(const u8 *p)
{
    return (int)(int16_t)((u32)p[0] * 256 + p[1]);
}
/* Actual font rasterizer, independent of the window manager. Caller supplies a
   packed RGB565 surface. Baseline alignment uses the glyph bounding box. */
int font_render_line(ttf *f, const char *text, u16 *surface, u32 width, u32 height, u32 x,
                     u32 baseline, u32 px, raster_work *w, u8 *alpha)
{
    if (!f || !surface || !w || !alpha || !px || px > 48 || width > 800 || height > 600 ||
        !f->units)
        return -1;
    int rendered = 0;
    while (*text && x < width)
    {
        u32 g, off, len;
        u16 adv;
        u8 box[10];
        if (ttf_glyph(f, (u8)*text++, &g) || ttf_advance(f, g, &adv) ||
            ttf_outline(f, g, &off, &len))
            return -1;
        u32 step = ((u32)adv * px + f->units / 2) / f->units;
        if (!step)
            step = 1;
        if (len && len >= 10 && !f->read(f->ctx, off, box, 10))
        {
            int left = signed_be16(box + 2) * (int)px / (int)f->units,
                top = signed_be16(box + 8) * (int)px / (int)f->units;
            if (!ttf_raster_simple(f, g, px, alpha, 64, 64, w))
            {
                for (u32 yy = 0; yy < 64; yy++)
                    for (u32 xx = 0; xx < 64; xx++)
                    {
                        u32 a = alpha[yy * 64 + xx];
                        int dx = (int)x + left + (int)xx, dy = (int)baseline - top + (int)yy;
                        if (!a || dx < 0 || dy < 0 || (u32)dx >= width || (u32)dy >= height)
                            continue;
                        u16 *p = surface + (u32)dy * width + (u32)dx;
                        u32 inv = 255 - a, old = *p;
                        *p = (u16)((((old >> 11) * inv / 255) << 11) |
                                   ((((old >> 5) & 63) * inv / 255) << 5) |
                                   ((old & 31) * inv / 255));
                    }
                rendered++;
            }
        }
        x += step;
    }
    return rendered;
}
static int draw_preview(ttf *f, u16 *surface, u32 width, u32 height)
{
    if (!surface || width < 120 || width > 800 || height < 180 || height > 600)
        return -1;
    static const u8 sizes[] = {10, 14, 18, 24, 32, 48};
    static const u8 bases[] = {66, 85, 109, 138, 174, 225};
    int total = 0;
    font_io_error = 0;
    for (u32 i = 0; i < 6; i++)
    {
        int n = font_render_line(f, "ReactOS DE 2026", surface, width, height, 12, bases[i],
                                 sizes[i], &workspace, mask);
        if (font_io_error)
            return -2;
        if (n < 0)
            return -3;
        total += n;
    }
    return total ? 0 : -3;
}
int native_font_draw(u16 *surface, u32 width, u32 height)
{
    if (!font_ready)
        return -1;
    return draw_preview(&font, surface, width, height);
}
 #if defined(REDE_NETWORK30) || !defined(REDE_FREESTANDING)
/* System font atlas, owned by the compositor, never by the font viewer.
   Each ASCII glyph has one advance byte and a 16x16 coverage mask.
   Style 0 = 10pt bold (13px), 1 = 9pt bold, 2 = 9pt regular (12px).
   Logical DPI is 96; use actual Arial Bold if present, else embolden Arial. */
#define UI_STRIDE 257u
#define UI_STYLE (95u*UI_STRIDE)
static int ui_face(ttf *f, fatfile *file, const char *root, const char *installed)
{
    cache_reset();
    if (!mounted || (fat_open(&volume, root, file) && fat_open(&volume, installed, file)))
        return -1;
    return ttf_open(f, file, font_read, file->size);
}
static void ui_atlas(ttf *f, u8 *out, u32 px, int bold)
{
    for (u32 c = 32; c < 127; c++, out += UI_STRIDE)
    {
        u32 g, off, len;
        u16 advance;
        u8 box[10];
        out[0] = 0;
        for (u32 i = 1; i < UI_STRIDE; i++)
            out[i] = 0;
        if (ttf_glyph(f, c, &g) || !g || ttf_advance(f, g, &advance) ||
            ttf_outline(f, g, &off, &len))
            continue;
        u32 step = ((u32)advance * px + f->units / 2) / f->units;
        if (!step)
            step = 1;
        if (step > 16)
            continue;
        if (len)
        {
            if (len < 10 || f->read(f->ctx, off, box, 10) ||
                ttf_raster_simple(f, g, px, mask, 16, 16, &workspace))
                continue;
            int x = signed_be16(box + 2) * (int)px / (int)f->units;
            int y = 12 - signed_be16(box + 8) * (int)px / (int)f->units;
            for (int r = 0; r < 16; r++)
                for (int k = 0; k < 16; k++)
                {
                    int dx = x + k, dy = y + r;
                    u8 a = mask[r * 16 + k];
                    if (dx < 0 || dx >= 16 || dy < 0 || dy >= 16)
                        continue;
                    u8 *d = out + 1 + dy * 16 + dx;
                    if (a > *d)
                        *d = a;
                    if (bold && dx < 15 && a > d[1])
                        d[1] = a;
                }
        }
        out[0] = (u8)(step + (bold && step < 16));
    }
}
int native_ui_prepare(u8 *atlas)
{
    fatfile file;
    ttf face;
    int result = -1;
    if (!atlas)
        return -1;
    font_io_error = 0;
    if (ui_face(&face, &file, "ARIAL   TTF", "FONTS      /ARIAL   TTF"))
        goto done;
    ui_atlas(&face, atlas + 2 * UI_STYLE, 12, 0);
    if (font_io_error || !atlas[2 * UI_STYLE + ('A' - 32) * UI_STRIDE])
        goto done;
    if (!ui_face(&face, &file, "ARIALBD TTF", "FONTS      /ARIALBD TTF"))
    {
        font_io_error = 0;
        ui_atlas(&face, atlas, 13, 0);
        ui_atlas(&face, atlas + UI_STYLE, 12, 0);
        result = 2;
        if (!font_io_error && atlas[('A' - 32) * UI_STRIDE] &&
            atlas[UI_STYLE + ('A' - 32) * UI_STRIDE])
            goto done;
    }
    font_io_error = 0;
    if (ui_face(&face, &file, "ARIAL   TTF", "FONTS      /ARIAL   TTF"))
    {
        result = -1;
        goto done;
    }
    ui_atlas(&face, atlas, 13, 1);
    ui_atlas(&face, atlas + UI_STYLE, 12, 1);
    result = font_io_error ? -1 : 1;
done:
    cache_reset();
    return result;
}
/* ISO resource bytes are borrowed only during this call. No retained pointer. */
typedef struct
{
    const u8 *data;
    u32 size;
} ui_blob156;
static int ui_memory156(void *ctx, u32 pos, void *out, u32 n)
{
    ui_blob156 *b = ctx;
    if (pos > b->size || n > b->size - pos)
        return -1;
    copy(out, b->data + pos, n);
    return 0;
}
int native_ui_prepare156(u8 *atlas, const u8 *data, u32 size)
{
    ttf face;
    ui_blob156 blob = {data, size};
    if (!atlas || !data || size < 12 || size > 1024u * 1024u ||
        ttf_open(&face, &blob, ui_memory156, size))
        return -1;
    ui_atlas(&face, atlas + 2 * UI_STYLE, 12, 0);
    ui_atlas(&face, atlas, 13, 1);
    ui_atlas(&face, atlas + UI_STYLE, 12, 1);
    /* Avoid selecting a broken face or a face without ordinary Latin glyphs. */
    for (u32 style = 0; style < 3; style++)
        for (u32 c = 32; c < 127; c++)
            if (!atlas[style * UI_STYLE + (c - 32) * UI_STRIDE])
                return -1;
    return 1;
}
int native_mono_prepare163(u8 *atlas, const u8 *data, u32 size)
{
    ttf face;
    ui_blob156 blob = {data, size};
    if (!atlas || !data || size < 12 || size > 1024u * 1024u ||
        ttf_open(&face, &blob, ui_memory156, size))
        return -1;
    ui_atlas(&face, atlas, 12, 0);
    for (u32 c = 32; c < 127; c++)
        if (!atlas[(c - 32) * UI_STRIDE])
            return -1;
    return 1;
}

 #endif
/* Root short-name chooser and persistent installed-font directory. */
static char choices[10][12], selected_path[24];
static u32 choice_count, choice_cursor, choice_page;
static int installed_mode;
static const char font_dir[] = "FONTS      ";
static int is_ttf(const char *n)
{
    return n[8] == 'T' && n[9] == 'T' && n[10] == 'F';
}
int native_list(int mode, int page)
{
    if (!mounted || page < 0 || page > 100000 || mode < 0 || mode > 1)
        return -1;
    installed_mode = mode;
    choice_count = 0;
    choice_cursor = 0;
    choice_page = (u32)page;
    char n[12];
    u8 attr;
    u32 skip = choice_page * 10;
    int r;
    while ((r = fat_enum(&volume, mode ? font_dir : "", &choice_cursor, n, &attr)) > 0)
    {
        if ((attr & 16) || !is_ttf(n))
            continue;
        if (skip)
        {
            skip--;
            continue;
        }
        copy(choices[choice_count++], n, 12);
        if (choice_count == 10)
            break;
    }
    if (r < 0)
    {
        choice_count = 0;
        return -1;
    }
    return (int)choice_count;
}
int native_list_name(u32 i, char *out)
{
    if (i >= choice_count)
        return -1;
    u32 j = 0;
    for (u32 k = 0; k < 8 && choices[i][k] != ' '; k++)
        out[j++] = choices[i][k];
    out[j++] = '.';
    for (u32 k = 8; k < 11; k++)
        out[j++] = choices[i][k];
    out[j] = 0;
    return 0;
}
/* Keep the active font and path unchanged until both parsing and, when
   requested, rasterizing the new preview have succeeded. */
static int select_impl(u32 i, u16 *surface, u32 width, u32 height)
{
    if (!mounted || i >= choice_count)
        return -1;
    char path[24];
    u32 off = 0;
    if (installed_mode)
    {
        copy(path, font_dir, 11);
        path[11] = '/';
        off = 12;
    }
    copy(path + off, choices[i], 12);
    fatfile candidate;
    if (fat_open(&volume, path, &candidate))
        return -2;
    ttf parsed;
    cache_reset();
    font_io_error = 0;
    if (ttf_open(&parsed, &candidate, font_read, candidate.size))
    {
        cache_reset();
        return font_io_error ? -2 : -1;
    }
    if (surface)
    {
        int r = draw_preview(&parsed, surface, width, height);
        if (r)
        {
            cache_reset();
            return r;
        }
    }
    source = candidate;
    font = parsed;
    font.ctx = &source;
    copy(selected_path, path, off + 12);
    font_ready = 1;
    return 0;
}
int native_select(u32 i)
{
    return select_impl(i, 0, 0, 0);
}
int native_select_preview(u32 i, u16 *surface, u32 width, u32 height)
{
    if (!surface)
        return -1;
    return select_impl(i, surface, width, height);
}
int native_install_selected(void)
{
    if (!font_ready || !selected_path[0])
        return -1;
    char path[24];
    copy(path, font_dir, 11);
    path[11] = '/';
    const char *n = selected_path;
    if (n[11] == '/')
        return 0;
    copy(path + 12, n, 12);
    fatfile dst;
    u8 b[512];
    u32 d;
    fat_mkdir(&volume, font_dir);
    if (!fat_open(&volume, path, &dst))
        return -1;
    if (fat_create(&volume, path, &dst))
        return -1;
    if (fat_grow(&dst, source.size))
    {
        fat_delete(&volume, path);
        return -1;
    }
    for (u32 pos = 0; pos < source.size;)
    {
        u32 len = source.size - pos;
        if (len > 512)
            len = 512;
        if (font_read(&source, pos, b, len) || fat_write(&dst, b, len, &d) || d != len)
        {
            fat_delete(&volume, path);
            return -1;
        }
        pos += len;
    }
    return 0;
}
/* Explorer state is independent of the font chooser. Read-only browsing. */
static char exp_path[193], exp_names[10][12];
static u8 exp_attrs[10];
static u32 exp_sizes[10], exp_count, exp_page, exp_depth;
static fatfile exp_file;
static int exp_selected;
static char exp_selected_name[12];
static void exp_join(char *out, const char *name)
{
    u32 n = exp_depth ? exp_depth * 12 - 1 : 0;
    copy(out, exp_path, n);
    if (n)
        out[n++] = '/';
    copy(out + n, name, 12);
}
int native_exp_list(int action)
{
    if (!mounted)
        return -1;
    if (action == 0)
    {
        exp_depth = 0;
        exp_path[0] = 0;
        exp_page = 0;
    }
    else if (action == 1)
    {
        if (exp_count == 10)
            exp_page++;
    }
    else if (action == 2)
    {
        if (exp_page)
            exp_page--;
    }
    else if (action == 3)
    {
        if (exp_depth)
        {
            exp_depth--;
            exp_path[exp_depth ? exp_depth * 12 - 1 : 0] = 0;
        }
        exp_page = 0;
    }
    else if (action != 4)
        return -1;
    exp_selected = 0;
    for (;;)
    {
        u32 cursor = 0, skip = exp_page * 10;
        char n[12], path[205];
        u8 attr;
        int r;
        exp_count = 0;
        while ((r = fat_enum(&volume, exp_path, &cursor, n, &attr)) > 0)
        {
            if (skip)
            {
                skip--;
                continue;
            }
            copy(exp_names[exp_count], n, 12);
            exp_attrs[exp_count] = attr;
            exp_sizes[exp_count] = 0;
            if (!(attr & 16))
            {
                fatfile f;
                exp_join(path, n);
                if (fat_open(&volume, path, &f))
                    return -1;
                exp_sizes[exp_count] = f.size;
            }
            if (++exp_count == 10)
                break;
        }
        if (r < 0)
            return -1;
        if (exp_count || !exp_page)
            return (int)exp_count;
        exp_page--;
    }
}
static void exp_short(char *out, const char *n)
{
    u32 j = 0;
    for (u32 k = 0; k < 8 && n[k] != ' '; k++)
        out[j++] = n[k];
    if (n[8] != ' ')
    {
        out[j++] = '.';
        for (u32 k = 8; k < 11 && n[k] != ' '; k++)
            out[j++] = n[k];
    }
    out[j] = 0;
}
static void exp_decimal(char *out, u32 n)
{
    char b[10];
    u32 i = 0;
    do
    {
        b[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i)
        *out++ = b[--i];
    *out = 0;
}
int native_exp_row(u32 i, char *out)
{
    if (i >= exp_count || !out)
        return -1;
    char n[13];
    exp_short(n, exp_names[i]);
    u32 j = 0;
    out[j++] = (char)('0' + i);
    out[j++] = ' ';
    for (u32 k = 0; n[k]; k++)
        out[j++] = n[k];
    while (j < 17)
        out[j++] = ' ';
    if (exp_attrs[i] & 16)
        copy(out + j, "DIR", 4);
    else
        exp_decimal(out + j, exp_sizes[i]);
    return 0;
}
int native_exp_select(u32 i)
{
    if (i >= exp_count)
        return -1;
    char path[205];
    exp_join(path, exp_names[i]);
    if (exp_attrs[i] & 16)
    {
        if (exp_depth >= 16)
            return -1;
        exp_depth++;
        copy(exp_path, path, exp_depth * 12);
        exp_page = 0;
        return native_exp_list(4);
    }
    if (fat_open(&volume, path, &exp_file))
        return -1;
    copy(exp_selected_name, exp_names[i], 12);
    exp_selected = 1;
    return 10 + 1;
}
int native_exp_preview(u32 row, char *out)
{
    if (!exp_selected || !out || row > 9)
        return -1;
    if (!row)
    {
        exp_short(out, exp_selected_name);
        return 0;
    }
    if (row == 1)
    {
        copy(out, "BYTES ", 6);
        exp_decimal(out + 6, exp_file.size);
        return 0;
    }
    u8 b[12];
    u32 got = 0, pos = (row - 2) * 12;
    static const char hex[] = "0123456789ABCDEF";
    if (pos >= exp_file.size)
    {
        out[0] = 0;
        return 0;
    }
    if (fat_seek(&exp_file, pos) || fat_read(&exp_file, b, 12, &got))
        return -1;
    u32 j = 0;
    for (u32 k = 0; k < got; k++)
    {
        out[j++] = hex[b[k] >> 4];
        out[j++] = hex[b[k] & 15];
        out[j++] = ' ';
    }
    out[j++] = ' ';
    for (u32 k = 0; k < got; k++)
        out[j++] = (b[k] >= 32 && b[k] <= 126) ? (char)b[k] : '.';
    out[j] = 0;
    return 0;
}
#ifdef REDE_NETWORK30
#include "network/network.h"
#include "network/net.h"
#include "console.h"
#include "../drivers/usb/hid_keyboard.h"
int native_con_key(con_state *s, u32 key, const u8 *rtc)
{
    return con_key(s, key, rtc, mounted ? &volume : 0);
}
int native_con_tick(con_state *s, u32 now)
{
    return con_net_tick(s, native_net_state(), now);
}
void native_con_cancel(con_state *s)
{
    con_net_cancel(s, native_net_state());
}
#endif
/* Fixed 32-bit module dispatch table, linker places it at NATIVE_LOAD_BASE (layout-dependent). */
struct native_exports
{
    u32 magic, version;
    int (*start)(void *, u32 *);
    int (*sync)(const void *, u32);
    int (*open)(void);
    int (*draw)(u16 *, u32, u32);
    int (*install)(void);
    int (*list)(int, int);
    int (*name)(u32, char *);
    int (*select)(u32);
    int (*install_selected)(void);
    int (*select_preview)(u32, u16 *, u32, u32);
    int (*exp_list)(int);
    int (*exp_row)(u32, char *);
    int (*exp_select)(u32);
    int (*exp_preview)(u32, char *);
#ifdef REDE_NETWORK30
    int (*net_start)(u32);
    int (*net_poll)(u32);
    u32 net_magic;
    void (*con_init)(con_state *);
    int (*con_key)(con_state *, u32, const u8 *);
    void (*con_scroll)(con_state *, int);
    void (*con_view)(con_state *, u32, u32, char *, u32 *);
    u32 usb_magic;
    int (*usb_start)(u32);
    int (*usb_poll)(u32, hid_event *);
    u32 con6_magic;
    int (*con_tick)(con_state *, u32);
    void (*con_select)(con_state *, u32, u32, u32);
    int (*con_selection)(const con_state *, u32, u32 *);
    int (*con_copy)(const con_state *, const char *, con_clipboard *);
    int (*con_paste)(con_state *, const con_clipboard *);
    void (*con_cancel)(con_state *);
#ifdef REDE_PNG30
    u32 png_magic;
    int (*png_render)(const u8 *, u32, u16 *, u32, u32, void *, u32);
#ifdef REDE_RETRO30
    u32 retro_magic;
    int (*c64_draw)(const u8 *, u16 *, volatile u16 *, u32);
    int (*wb_start)(u16 *, volatile u16 *, u32, const u8 *, const u8 *, u32);
    void (*wb_mouse)(int, int, u32, u32);
    u32 ui_magic;
    int (*ui_prepare)(u8 *, const u8 *, u32);
    u32 net70_magic;
    int (*net70_call)(rede_net70 *);
    u32 net92_magic;
    int (*net92_bind)(const net_service91 *);
    u32 net105_magic;
    int (*net105_start)(u32, u32 (*)(u32), int (*)(u32, u32));
    int (*net105_driver)(const rtl_service105 *);
#endif
#endif
#endif
};
__attribute__((used, section(".native_api")))
const struct native_exports rede_native_api = {0x344e4452,
                                               1,
                                               native_start,
                                               native_sync,
                                               native_font_open,
                                               native_font_draw,
                                               native_font_install,
                                               native_list,
                                               native_list_name,
                                               native_select,
                                               native_install_selected,
                                               native_select_preview,
                                               native_exp_list,
                                               native_exp_row,
                                               native_exp_select,
                                               native_exp_preview
#ifdef REDE_NETWORK30
                                               ,
                                               native_net_start,
                                               native_net_poll,
                                               0x3033544eu,
                                               con_init,
                                               native_con_key,
                                               con_scroll,
                                               con_view,
                                               0x31444948u,
                                               native_usb_start,
                                               native_usb_poll,
                                               0x364e4f43u,
                                               native_con_tick,
                                               con_select,
                                               con_selection,
                                               con_copy,
                                               con_paste,
                                               native_con_cancel
#ifdef REDE_PNG30
                                               ,
                                               0x31474e50u,
                                               png_render_rgb565
#ifdef REDE_RETRO30
                                               ,
                                               0x31544552u,
                                               retro_c64_draw,
                                               retro_wb_start,
                                               retro_wb_mouse,
                                               0x36464e55u,
                                               native_ui_prepare156,
                                               REDE_NET70_MAGIC,
                                               native_net_request70,
                                               NET92_NATIVE_MAGIC,
                                               native_net_bind92,
                                               NET105_NATIVE_MAGIC,
                                               native_net_start105,
                                               native_net_bind_driver105
#endif
#endif
#endif
};

#if defined(REDE_NETWORK30) && defined(REDE_RETRO30)
#include "editor158.h"
/* Legacy ABI slot retained for old images; graphical documents now reside in PE32. */
static editor158 *native_editor158(u32 op, u32 slot, u32 a, u32 b)
{
#ifdef REDE_LEGACY_EDITOR158
    return editor158_dispatch(mounted ? &volume : 0, op, slot, a, b);
#else
    (void)op;
    (void)slot;
    (void)a;
    (void)b;
    return 0;
#endif
}
struct editor_exports158
{
    u32 magic;
    editor158 *(*dispatch)(u32, u32, u32, u32);
    int (*mono)(u8 *, const u8 *, u32);
};
__attribute__((used, section(".native_editor158")))
const struct editor_exports158 rede_editor158 = {0x38354445u, native_editor158,
                                                 native_mono_prepare163};
struct retro_exports173
{
    u32 magic;
    void (*key)(u32, u32, u32);
};
__attribute__((used, aligned(4), section(".native_retro173")))
const struct retro_exports173 rede_retro173 = {0x33374257u, retro_wb_key};
__attribute__((used, aligned(4), section(".native_retro174"))) void *(*const rede_retro174)(
    unsigned) = retro_wb_exchange174;
#endif
