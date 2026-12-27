#include "wordpad_ttf371.h"
#include "wordpad_kern373.h"
#include "../shell32/fsproxy.h"
#include "../shell32/heap.h"

enum { FONT_LIMIT = 96, AUTO_FONT_LIMIT = 80, FONT_BYTES = 4 * 1024 * 1024,
       FACE_CACHE = 4, GLYPH_CACHE = 192 };
enum { CELL_W = WP_MASK_WIDTH, CELL_H = 52, SCRATCH = 128 };

static void copy(void *dest, const void *source, unsigned size)
{
    u8 *out = dest;
    const u8 *in = source;
    while (size--)
        *out++ = *in++;
}
static unsigned length(const char *s)
{
    unsigned n = 0;
    while (s[n])
        n++;
    return n;
}
static unsigned lower(unsigned c)
{
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}
static int equal(const char *a, const char *b)
{
    while (*a && lower((u8)*a) == lower((u8)*b))
    {
        a++;
        b++;
    }
    return lower((u8)*a) == lower((u8)*b);
}
static unsigned be16(const u8 *b) { return (unsigned)b[0] * 256 + b[1]; }
static unsigned be32(const u8 *b) { return be16(b) * 65536u + be16(b + 2); }

int wp_ttf_name(ttf *font, char name[WP_FONT_NAME], unsigned *style)
{
    u8 b[16];
    if (font->read(font->ctx, font->head + 44, b, 2))
        return 0;
    *style = be16(b) & 3; /* head.macStyle: bold and italic. */
    if (font->read(font->ctx, 0, b, 12))
        return 0;
    unsigned tables = be16(b + 4), start = 0, size = 0;
    for (unsigned i = 0; i < tables; i++)
    {
        if (font->read(font->ctx, 12 + i * 16, b, 16))
            return 0;
        if (be32(b) == 0x6e616d65u)
        {
            start = be32(b + 8);
            size = be32(b + 12);
            break;
        }
    }
    if (start > font->size || size < 6 || size > font->size - start ||
        font->read(font->ctx, start, b, 6) || be16(b) > 1)
        return 0;
    unsigned count = be16(b + 2), strings = be16(b + 4), best = 0;
    if (count > 2048 || 6 + count * 12 > strings || strings > size)
        return 0;
    for (unsigned i = 0; i < count; i++)
    {
        if (font->read(font->ctx, start + 6 + i * 12, b, 12))
            return 0;
        unsigned platform = be16(b), encoding = be16(b + 2), language = be16(b + 4);
        unsigned id = be16(b + 6), len = be16(b + 8), offset = be16(b + 10);
        int unicode = platform == 0 || (platform == 3 && (encoding == 1 || encoding == 10));
        if ((id != 1 && id != 16) || (!unicode && (platform != 1 || encoding)) ||
            !len || len > 2 * WP_FONT_NAME || (unicode && (len & 1)) ||
            offset > size - strings || len > size - strings - offset)
            continue;
        unsigned score = (id == 1 ? 8 : 0) + (unicode ? 4 : 0) +
                         (language == 0x409 || !language ? 2 : 0) + 1;
        if (score <= best)
            continue;
        u8 raw[2 * WP_FONT_NAME];
        char decoded[WP_FONT_NAME];
        unsigned used = 0;
        if (font->read(font->ctx, start + strings + offset, raw, len))
            return 0;
        for (unsigned j = 0; j < len;)
        {
            unsigned ch = unicode ? be16(raw + j) : raw[j];
            j += unicode ? 2 : 1;
            if (unicode && ch >= 0xd800 && ch <= 0xdbff && j < len)
            {
                unsigned low = be16(raw + j);
                if (low >= 0xdc00 && low <= 0xdfff)
                {
                    ch = 0x10000 + ((ch - 0xd800) << 10) + low - 0xdc00;
                    j += 2;
                }
            }
            if (ch < 32 || ch == 127 || (!unicode && ch > 126) || (ch >= 0xd800 && ch <= 0xdfff))
            {
                used = 0;
                break;
            }
            char utf8[4];
            unsigned n = wordpad_utf8_write(utf8, ch);
            if (!n || n >= WP_FONT_NAME - used)
            {
                used = 0;
                break;
            }
            copy(decoded + used, utf8, n);
            used += n;
        }
        if (used)
        {
            decoded[used] = 0;
            copy(name, decoded, used + 1);
            best = score;
        }
    }
    return best != 0;
}

static raster_work workspace;
static u8 outline_alpha[SCRATCH * SCRATCH];

static unsigned scaled_px(unsigned px, unsigned style)
{
    return style & 48 ? px - px / 4 : px;
}
static unsigned width_px(ttf *font, int advance, unsigned px)
{
    unsigned width = advance > 0 ? ((unsigned)advance * px + font->units / 2) / font->units : 0;
    /* Give a zero-advance code point a caret position in this editor. */
    return width ? width : 1;
}
static unsigned advance_px(ttf *font, unsigned glyph, unsigned px)
{
    u16 advance;
    if (ttf_advance(font, glyph, &advance))
        return 0;
    return width_px(font, advance, px);
}
int wp_ttf_mask(ttf *font, unsigned code, unsigned px, unsigned style, unsigned synth,
                u8 *out, unsigned width, unsigned height)
{
    unsigned glyph;
    int box[4], bearing;
    if (!px || px > 48 || !width || width > CELL_W || height < 16 || height > CELL_H ||
        ttf_glyph(font, code == '\t' ? ' ' : code, &glyph) || !glyph ||
        ttf_bounds(font, glyph, box) || ttf_bearing(font, glyph, &bearing))
        return 0;
    for (unsigned i = 0; i < width * height; i++)
        out[i] = 0;
    int baseline = (int)height - 3 - ((int)height - 4) / 4;
    if (style & 48)
    {
        int shift = (int)px / 4;
        px = scaled_px(px, style);
        baseline += style & 32 ? -shift : shift / 2;
    }
    unsigned gw = ((unsigned)(box[2] - box[0]) * px + font->units - 1) / font->units;
    unsigned gh = ((unsigned)(box[3] - box[1]) * px + font->units - 1) / font->units;
    if (gw && gh)
    {
        if (gw > SCRATCH || gh > SCRATCH ||
            ttf_raster_simple(font, glyph, px, outline_alpha, gw, gh, &workspace))
            return 0;
        int top = baseline - (box[3] * (int)px + (int)font->units / 2) / (int)font->units;
        unsigned slant = (synth & 2) ? (gh - 1) / 5 : 0;
        int left = (int)WP_MASK_PAD + bearing * (int)px / (int)font->units;
        for (unsigned y = 0; y < gh; y++)
        {
            int yy = top + (int)y;
            if (yy < 0 || yy >= (int)height)
                continue;
            unsigned shift = slant > y / 5 ? slant - y / 5 : 0;
            for (unsigned x = 0; x < gw; x++)
            {
                int xx = left + (int)(x + shift);
                u8 coverage = outline_alpha[y * gw + x];
                if (xx >= 0 && xx < (int)width)
                {
                    u8 *pixel = &out[(unsigned)yy * width + (unsigned)xx];
                    if (coverage > *pixel) *pixel = coverage;
                }
                if ((synth & 1) && xx >= -1 && xx + 1 < (int)width)
                {
                    u8 *pixel = &out[(unsigned)yy * width + (unsigned)(xx + 1)];
                    if (coverage > *pixel) *pixel = coverage;
                }
            }
        }
    }
    int under = baseline + 1, strike = baseline - (int)px / 3;
    unsigned right = WP_MASK_PAD + advance_px(font, glyph, px) * (code == '\t' ? 4 : 1);
    for (unsigned x = WP_MASK_PAD; x < width && x < right; x++)
    {
        if ((style & 4) && under >= 0 && under < (int)height)
            out[(unsigned)under * width + x] = 255;
        if ((style & 8) && strike >= 0 && strike < (int)height)
            out[(unsigned)strike * width + x] = 255;
    }
    return 1;
}

typedef struct {
    char path[REDE_FILE_PATH_CAPACITY], name[WP_FONT_NAME];
    unsigned drive, generation, style;
} font_source;

typedef struct {
    rede_cd56 cd;
    fatfile file;
    fat32 volume;
    unsigned size, offset, cached;
    u8 bytes[4096];
} font_reader;

static font_source sources[FONT_LIMIT];
static unsigned source_count, scanned, clock371;
static font_reader reader;
typedef struct { ttf font; wp_kerning kerning; u8 *data; unsigned id, stamp; } face_slot;
static face_slot faces[FACE_CACHE];
typedef struct {
    unsigned code, id, px, style, width, height, stamp, view, index, available;
    u8 alpha[CELL_W * CELL_H];
} glyph_slot;
static glyph_slot glyphs[GLYPH_CACHE];
static u8 *atlas;
static unsigned atlas_capacity, snapshot_serial;
/* Lookup cache indexed by document font slot and the requested style. */
static uint16_t resolved[WP_FONTS][4];
typedef struct { unsigned code, id, px, width; } metric_slot;
static metric_slot metrics[1024];
typedef struct { unsigned left, right, id, px; int adjust; } pair_slot;
static pair_slot pairs[1024];

void wp_ttf_event(void)
{
    for (unsigned i = 0; i < WP_FONTS; i++)
        for (unsigned j = 0; j < 4; j++)
            resolved[i][j] = 0;
}
static void reset_metrics(void)
{
    for (unsigned i = 0; i < sizeof metrics / sizeof *metrics; i++)
        metrics[i].id = 0;
    for (unsigned i = 0; i < sizeof pairs / sizeof *pairs; i++)
        pairs[i].id = 0;
    wp_ttf_event();
}

static int open_reader(const font_source *source)
{
    reader.cached = 0;
    if (source->drive == 'D')
    {
        reader.cd = (rede_cd56){.version = REDE54_ABI, .op = R56_STAT};
        copy(reader.cd.path, source->path, length(source->path) + 1);
        if (RedeCdStat(&reader.cd) || (reader.cd.attr & 16))
            return 0;
        reader.size = reader.cd.size;
    }
    else
    {
        reader.volume = (fat32){0};
        if (source->drive >= 'E')
        {
            reader.volume.ctx = (void *)(uintptr_t)source->drive;
            reader.volume.fat = source->generation >> REDE69_GENERATION_SHIFT;
        }
        if (fat_open(&reader.volume, source->path, &reader.file))
            return 0;
        reader.size = reader.file.size;
    }
    return reader.size >= 12 && reader.size <= FONT_BYTES;
}
static int disk_read(unsigned offset, void *dest, unsigned n)
{
    if (reader.cd.version)
    {
        reader.cd.op = R56_READ;
        reader.cd.offset = offset;
        reader.cd.length = n;
        reader.cd.buffer = (uintptr_t)dest;
        return RedeCdRead(&reader.cd) || reader.cd.result != n;
    }
    u32 got;
    return fat_seek(&reader.file, offset) || fat_read(&reader.file, dest, n, &got) || got != n;
}
static int font_read(void *ctx, u32 offset, void *dest, u32 n)
{
    (void)ctx;
    if (offset > reader.size || n > reader.size - offset || n > sizeof reader.bytes)
        return -1;
    if (!reader.cached || offset < reader.offset || offset - reader.offset > reader.cached ||
        n > reader.cached - (offset - reader.offset))
    {
        reader.offset = offset;
        reader.cached = reader.size - offset;
        if (reader.cached > sizeof reader.bytes)
            reader.cached = sizeof reader.bytes;
        if (disk_read(offset, reader.bytes, reader.cached))
        {
            reader.cached = 0;
            return -1;
        }
    }
    copy(dest, reader.bytes + offset - reader.offset, n);
    return 0;
}
static int memory_read(void *ctx, u32 offset, void *dest, u32 n)
{
    /* The TrueType parser checks every range against the face length. */
    copy(dest, (const u8 *)ctx + offset, n);
    return 0;
}
static int inspect(font_source *source)
{
    ttf face;
    reader.cd.version = 0;
    return open_reader(source) && !ttf_open(&face, 0, font_read, reader.size) &&
           wp_ttf_name(&face, source->name, &source->style);
}
static unsigned add_source(font_source *source, int refresh)
{
    unsigned i = 0;
    for (; i < source_count; i++)
        if (sources[i].drive == source->drive && sources[i].generation == source->generation &&
            equal(sources[i].path, source->path))
            break;
    if (i < source_count && !refresh)
        return i + 1;
    if (i == FONT_LIMIT || !inspect(source))
        return 0;
    if (i < source_count)
    {
        /* A user can reopen the same filename after replacing its contents. */
        for (unsigned j = 0; j < FACE_CACHE; j++)
            if (faces[j].id == i + 1)
            {
                if (faces[j].data) HeapFree(GetProcessHeap(), 0, faces[j].data);
                faces[j] = (face_slot){0};
            }
        for (unsigned j = 0; j < GLYPH_CACHE; j++)
            if (glyphs[j].id == i + 1)
                glyphs[j].id = 0;
        reset_metrics();
    }
    else
        source_count++;
    sources[i] = *source;
    return i + 1;
}
static void fat_font(void *context, const char *name, u8 attr, u16 date, u32 size)
{
    unsigned *visited = context;
    (void)date;
    if ((attr & 16) || size < 12 || size > FONT_BYTES || !equal(name + 8, "TTF") ||
        (*visited)++ >= AUTO_FONT_LIMIT || source_count >= AUTO_FONT_LIMIT)
        return;
    font_source source = {.drive = 'C', .path = "FONTS      /"};
    copy(source.path + 12, name, 12);
    (void)add_source(&source, 0);
}
static void scan_fonts(void)
{
    if (scanned)
        return;
    scanned = 1;
    fat32 volume;
    u32 capacity;
    unsigned visited = 0;
    if (!shell_mount54(&volume, &capacity))
        (void)fat_dos_list(&volume, "FONTS      ", fat_font, &visited);
    rede_cd56 entry = {.version = REDE54_ABI, .op = R56_NEXT, .path = "D:/WIN32/FONTS"};
    for (unsigned i = 0; i < 384 && source_count < AUTO_FONT_LIMIT; i++)
    {
        if (RedeCdNext(&entry) || !entry.result)
            break;
        unsigned n = length(entry.name);
        font_source source = {.drive = 'D', .path = "D:/WIN32/FONTS/"};
        unsigned prefix = sizeof "D:/WIN32/FONTS/" - 1;
        if ((entry.attr & 16) || n < 4 || n >= sizeof source.path - prefix ||
            !equal(entry.name + n - 4, ".ttf"))
            continue;
        copy(source.path + prefix, entry.name, n + 1);
        (void)add_source(&source, 0);
    }
}
static unsigned preferred;
static face_slot *load_face(unsigned id);

int wp_ttf_choose(const REDE_OPENFILE_RESULTA *pick, wordpad_fonts *fonts)
{
    font_source source = {.drive = pick->drive, .generation = pick->generation};
    unsigned n = 0;
    while (n < sizeof pick->path && pick->path[n])
        n++;
    if (!n || n >= sizeof source.path)
        return -1;
    copy(source.path, pick->path, n + 1);
    /* Reserve the selected face before scanning the default directories. */
    unsigned id = add_source(&source, 1);
    if (!id || !load_face(id))
        return -1;
    const char *name = sources[id - 1].name;
    unsigned slot = 0;
    while (slot < fonts->count && !equal(fonts->entries[slot].name, name))
        slot++;
    if (slot == fonts->count)
    {
        if (slot == WP_FONTS)
            return -1;
        fonts->count++;
        copy(fonts->entries[slot].name, name, length(name) + 1);
        fonts->entries[slot].family = WP_SERIF;
    }
    preferred = id;
    wp_ttf_event();
    return (int)slot;
}
static unsigned resolve_face(const char *name, unsigned style)
{
    unsigned id = 0, best = 0;
    for (unsigned i = 0; i < source_count; i++)
    {
        if (!equal(sources[i].name, name))
            continue;
        unsigned flags = sources[i].style;
        unsigned score = (flags == style ? 8 : (flags & ~style) ? 0 : flags ? 4 : 2) +
                         (i + 1 == preferred ? 2 : 1);
        if (score > best)
        {
            best = score;
            id = i + 1;
        }
    }
    return id;
}
static face_slot *load_face(unsigned id)
{
    face_slot *slot = &faces[0];
    for (unsigned i = 0; i < FACE_CACHE; i++)
    {
        if (faces[i].id == id)
        {
            faces[i].stamp = ++clock371;
            return faces[i].data ? &faces[i] : 0;
        }
        if (faces[i].stamp < slot->stamp)
            slot = &faces[i];
    }
    if (slot->data)
        HeapFree(GetProcessHeap(), 0, slot->data);
    *slot = (face_slot){.id = id, .stamp = ++clock371};
    reader.cd.version = 0;
    if (!open_reader(&sources[id - 1]))
        return 0;
    u8 *data = HeapAlloc(GetProcessHeap(), 0, reader.size);
    if (!data)
        return 0;
    for (unsigned offset = 0; offset < reader.size;)
    {
        unsigned n = reader.size - offset;
        if (n > REDE298_IO) n = REDE298_IO;
        if (disk_read(offset, data + offset, n))
        {
            HeapFree(GetProcessHeap(), 0, data);
            return 0;
        }
        offset += n;
    }
    if (ttf_open(&slot->font, data, memory_read, reader.size))
    {
        HeapFree(GetProcessHeap(), 0, data);
        return 0;
    }
    wp_kerning_init(&slot->kerning, &slot->font);
    slot->data = data;
    return slot;
}

void wp_ttf_reset(void)
{
    for (unsigned i = 0; i < FACE_CACHE; i++)
    {
        if (faces[i].data)
            HeapFree(GetProcessHeap(), 0, faces[i].data);
        faces[i] = (face_slot){0};
    }
    if (atlas)
        HeapFree(GetProcessHeap(), 0, atlas);
    atlas = 0;
    atlas_capacity = source_count = scanned = preferred = 0;
    reset_metrics();
    for (unsigned i = 0; i < GLYPH_CACHE; i++)
        glyphs[i].id = 0;
}

void wp_ttf_begin(editor159_wire *w)
{
    w->wordpad_mask_va = w->wordpad_masks = 0;
    snapshot_serial++;
}
static unsigned font_for_slot(const wordpad_fonts *fonts, unsigned slot, unsigned style)
{
    if (slot >= fonts->count)
        return 0;
    scan_fonts();
    uint16_t *value = &resolved[slot][style & 3];
    if (!*value)
        *value = (uint16_t)(1 + resolve_face(fonts->entries[slot].name, style & 3));
    return *value - 1;
}
static unsigned limit_width(unsigned width)
{
    return width <= WP_MASK_WIDTH ? width : WP_MASK_WIDTH;
}
unsigned wp_ttf_advance(const wordpad_fonts *fonts, unsigned code, unsigned slot,
                        unsigned px, unsigned style)
{
    unsigned tab = code == '\t' ? 4 : 1;
    if (tab == 4) code = ' ';
    unsigned id = font_for_slot(fonts, slot, style);
    px = scaled_px(px, style);
    unsigned width = (px * 5 + 7) / 8;
    if (id)
    {
        metric_slot *m = &metrics[(code * 33u + id * 31u + px) % (sizeof metrics / sizeof *metrics)];
        if (m->id != id || m->px != px || m->code != code)
        {
            unsigned glyph, measured;
            face_slot *entry = load_face(id);
            ttf *face = entry ? &entry->font : 0;
            if (face && !ttf_glyph(face, code, &glyph) && glyph &&
                (measured = advance_px(face, glyph, px)) != 0)
                width = measured;
            *m = (metric_slot){code, id, px, width};
        }
        else width = m->width;
    }
    /* Reject implausible advances from damaged metric tables. */
    return limit_width(width) * tab;
}
int wp_ttf_pair_adjust(const wordpad_fonts *fonts, unsigned left, unsigned right,
                       unsigned left_slot, unsigned right_slot, unsigned px, unsigned style)
{
    if (left < 32 || right < 32 || !px || px > 48)
        return 0;
    unsigned id = font_for_slot(fonts, left_slot, style);
    if (!id || (left_slot != right_slot && font_for_slot(fonts, right_slot, style) != id))
        return 0;
    px = scaled_px(px, style);
    pair_slot *p = &pairs[(left * 131u + right * 33u + id * 31u + px) % (sizeof pairs / sizeof *pairs)];
    if (p->id == id && p->px == px && p->left == left && p->right == right)
        return p->adjust;

    int adjust = 0;
    face_slot *entry = load_face(id);
    unsigned a, b;
    u16 advance;
    if (entry && (entry->kerning.count || entry->kerning.kern_size) &&
        !ttf_glyph(&entry->font, left, &a) && a &&
        !ttf_glyph(&entry->font, right, &b) && b)
    {
        int delta = wp_kerning_pair(&entry->kerning, &entry->font, a, b);
        if (delta && !ttf_advance(&entry->font, a, &advance))
        {
            /* Round the combined advance so fractional kerning can affect
             * the pixel position even when the adjustment alone rounds to 0. */
            unsigned normal = limit_width(width_px(&entry->font, advance, px));
            unsigned kerned = limit_width(width_px(&entry->font, advance + delta, px));
            adjust = (int)kerned - (int)normal;
        }
    }
    *p = (pair_slot){left, right, id, px, adjust};
    return adjust;
}
void wp_ttf_cell(editor159_wire *w, wordpad_draw *draw, const wordpad_fonts *fonts,
                 unsigned code, unsigned slot, unsigned px, unsigned style)
{
    draw->mask = 0;
    if ((code == ' ' || code == '\t') && !(style & 12))
        return;
    unsigned id = font_for_slot(fonts, slot, style);
    if (!id)
        return;
    unsigned width = w->wordpad_cell, height = w->wordpad_line;
    style &= 63;
    glyph_slot *g = &glyphs[0];
    for (unsigned i = 0; i < GLYPH_CACHE; i++)
    {
        glyph_slot *candidate = &glyphs[i];
        if (candidate->id == id && candidate->code == code && candidate->px == px &&
            candidate->style == style && candidate->width == width && candidate->height == height)
        {
            g = candidate;
            goto cached;
        }
        if (candidate->stamp < g->stamp)
            g = candidate;
    }
    face_slot *entry = load_face(id);
    g->id = id;
    g->code = code;
    g->px = px;
    g->style = style;
    g->width = width;
    g->height = height;
    g->view = snapshot_serial - 1;
    g->available = entry && wp_ttf_mask(&entry->font, code, px, style, style & ~sources[id - 1].style,
                                       g->alpha, width, height);
cached:
    g->stamp = ++clock371;
    if (!g->available)
        return;
    if (g->view != snapshot_serial)
    {
        unsigned bytes = width * height, need = (w->wordpad_masks + 1) * bytes;
        if (need > WP_TTF_MASK_LIMIT)
            return;
        if (need > atlas_capacity)
        {
            unsigned capacity = atlas_capacity ? atlas_capacity * 2 : 8192;
            if (capacity < need) capacity = need;
            if (capacity > WP_TTF_MASK_LIMIT) capacity = WP_TTF_MASK_LIMIT;
            u8 *fresh = HeapReAlloc(GetProcessHeap(), 0, atlas, capacity);
            if (!fresh)
                return;
            atlas = fresh;
            atlas_capacity = capacity;
        }
        copy(atlas + w->wordpad_masks * bytes, g->alpha, bytes);
        g->view = snapshot_serial;
        g->index = ++w->wordpad_masks;
    }
    draw->mask = (uint16_t)g->index;
}
void wp_ttf_end(editor159_wire *w)
{
    w->wordpad_mask_va = w->wordpad_masks ? (u32)(uintptr_t)atlas : 0;
}
