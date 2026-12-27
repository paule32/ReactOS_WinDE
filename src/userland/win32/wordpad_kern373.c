/* TrueType horizontal kerning. The Latin/default OpenType feature takes
 * precedence over the original Windows kern table. */
#include "wordpad_kern373.h"

typedef struct
{
    const ttf *font;
    u32 offset, size;
} table;

static unsigned be16(const u8 *b) { return (unsigned)b[0] * 256 + b[1]; }
static u32 be32(const u8 *b) { return (u32)be16(b) * 65536u + be16(b + 2); }

static int read_bytes(table t, u32 at, void *b, u32 n)
{
    return at <= t.size && n <= t.size - at && !t.font->read(t.font->ctx, t.offset + at, b, n);
}

static int word(table t, u32 at)
{
    u8 b[2];
    return read_bytes(t, at, b, sizeof b) ? (int)be16(b) : -1;
}

static table child(table t, u32 offset)
{
    if (!offset || offset >= t.size)
        return (table){t.font, 0, 0};
    return (table){t.font, t.offset + offset, t.size - offset};
}

static int array(table t, u32 start, u32 count, unsigned stride)
{
    return start <= t.size && count <= (t.size - start) / stride;
}

static int find_tag(table t, u32 signature)
{
    int count = word(t, 0);
    if (count < 0 || !array(t, 2, (u32)count, 6))
        return 0;
    for (int i = 0; i < count; i++)
    {
        u8 record[6];
        if (!read_bytes(t, 2 + (u32)i * 6, record, sizeof record))
            return 0;
        if (be32(record) == signature)
            return (int)be16(record + 4);
    }
    return 0;
}

static table pair_subtable(table lookup, unsigned index, unsigned type)
{
    table sub = child(lookup, (u32)word(lookup, 6 + index * 2));
    if (type == 9)
    {
        u8 ext[8];
        if (!read_bytes(sub, 0, ext, sizeof ext) || be16(ext) != 1 || be16(ext + 2) != 2)
            return (table){lookup.font, 0, 0};
        sub = child(sub, be32(ext + 4));
    }
    return sub;
}

/* Pair positioning records in this editor adjust the first glyph's
 * horizontal advance. Device/variation corrections are optional metadata. */
static int pair_header(table sub, u8 b[16])
{
    if (!read_bytes(sub, 0, b, 10))
        return 0;
    unsigned format = be16(b), first = be16(b + 4);
    if ((first & ~0x44u) || be16(b + 6) != 0)
        return 0;
    return format == 1 || (format == 2 && read_bytes(sub, 10, b + 10, 6));
}

static int supported_lookup(table lookup)
{
    int type = word(lookup, 0), count = word(lookup, 4);
    if ((type != 2 && type != 9) || count <= 0 || count > 256 ||
        !array(lookup, 6, (u32)count, 2))
        return 0;
    for (int i = 0; i < count; i++)
    {
        u8 b[16];
        if (pair_header(pair_subtable(lookup, (unsigned)i, (unsigned)type), b))
            return 1;
    }
    return 0;
}

static void add_features(wp_kerning *plan, table features, table lookups, table language,
                         unsigned gpos_start)
{
    int lang_count = word(language, 4), feature_count = word(features, 0);
    int required = word(language, 2), lookup_count = word(lookups, 0);
    if (lang_count < 0 || lang_count > 256 || feature_count < 0 || required < 0 || lookup_count < 0 ||
        !array(language, 6, (u32)lang_count, 2) ||
        !array(features, 2, (u32)feature_count, 6) ||
        !array(lookups, 2, (u32)lookup_count, 2))
        return;

    /* Keep lookup indices sorted and unique. Their order in the LookupList
     * is the application order across all active features. */
    u16 indices[WP_KERN_LOOKUPS];
    for (int i = -1; i < lang_count && plan->count < WP_KERN_LOOKUPS; i++)
    {
        int feature_index = i < 0 ? required : word(language, 6 + (u32)i * 2);
        if (feature_index < 0 || feature_index >= feature_count)
            continue;
        u8 record[6];
        if (!read_bytes(features, 2 + (u32)feature_index * 6, record, sizeof record) ||
            be32(record) != 0x6b65726eu) /* kern */
            continue;
        table feature = child(features, be16(record + 4));
        int count = word(feature, 2);
        if (count <= 0 || count > 256 || !array(feature, 4, (u32)count, 2))
            continue;
        for (int j = 0; j < count && plan->count < WP_KERN_LOOKUPS; j++)
        {
            int index = word(feature, 4 + (u32)j * 2);
            if (index < 0 || index >= lookup_count)
                continue;
            unsigned at = 0;
            while (at < plan->count && indices[at] < (unsigned)index)
                at++;
            if (at < plan->count && indices[at] == (unsigned)index)
                continue;
            table lookup = child(lookups, (u32)word(lookups, 2 + (u32)index * 2));
            if (!supported_lookup(lookup))
                continue;
            for (unsigned k = plan->count++; k > at; k--)
            {
                indices[k] = indices[k - 1];
                plan->lookup[k] = plan->lookup[k - 1];
            }
            indices[at] = (u16)index;
            plan->lookup[at] = lookup.offset - gpos_start;
        }
    }
}

void wp_kerning_init(wp_kerning *plan, const ttf *font)
{
    plan->count = plan->kern_offset = plan->kern_size = plan->gpos_offset = plan->gpos_size = 0;
    table file = {font, 0, font->size};
    int count = word(file, 4);
    if (count <= 0 || count > 256 || !array(file, 12, (u32)count, 16))
        return;
    for (int i = 0; i < count; i++)
    {
        u8 record[16];
        if (!read_bytes(file, 12 + (u32)i * 16, record, sizeof record))
            return;
        u32 tag = be32(record), offset = be32(record + 8), size = be32(record + 12);
        if (offset > file.size || size > file.size - offset)
            continue;
        if (tag == 0x6b65726eu)
        {
            plan->kern_offset = offset;
            plan->kern_size = size;
        }
        else if (tag == 0x47504f53u) /* GPOS */
        {
            plan->gpos_offset = offset;
            plan->gpos_size = size;
        }
    }
    table gpos = {font, plan->gpos_offset, plan->gpos_size};
    u8 b[10];
    if (!read_bytes(gpos, 0, b, sizeof b) || be16(b) != 1)
        return;
    table scripts = child(gpos, be16(b + 4));
    table features = child(gpos, be16(b + 6));
    table lookups = child(gpos, be16(b + 8));
    static const u32 wanted[] = {0x6c61746eu, 0x44464c54u}; /* latn, DFLT */
    for (unsigned i = 0; i < sizeof wanted / sizeof *wanted && !plan->count; i++)
    {
        table script = child(scripts, (u32)find_tag(scripts, wanted[i]));
        table language = child(script, (u32)word(script, 0));
        add_features(plan, features, lookups, language, gpos.offset);
    }
}

/* Shared binary search for Coverage/ClassDef Format 2 range records. */
static int find_range(table t, unsigned count, unsigned glyph, unsigned *index)
{
    if (!array(t, 4, count, 6))
        return 0;
    unsigned lo = 0, hi = count;
    while (lo < hi)
    {
        unsigned mid = lo + (hi - lo) / 2;
        u8 b[6];
        if (!read_bytes(t, 4 + mid * 6, b, sizeof b))
            return 0;
        unsigned first = be16(b), last = be16(b + 2);
        if (glyph < first)
            hi = mid;
        else if (glyph > last)
            lo = mid + 1;
        else
        {
            *index = be16(b + 4);
            return (int)(1 + glyph - first);
        }
    }
    return 0;
}

static int coverage_index(table t, unsigned glyph)
{
    int format = word(t, 0), count = word(t, 2);
    if (count < 0)
        return -1;
    if (format == 2)
    {
        unsigned first_index;
        int range = find_range(t, (unsigned)count, glyph, &first_index);
        return range ? (int)first_index + range - 1 : -1;
    }
    if (format != 1 || !array(t, 4, (u32)count, 2))
        return -1;
    unsigned lo = 0, hi = (unsigned)count;
    while (lo < hi)
    {
        unsigned mid = lo + (hi - lo) / 2;
        int code = word(t, 4 + mid * 2);
        if (code < 0)
            return -1;
        if (glyph < (unsigned)code)
            hi = mid;
        else if (glyph > (unsigned)code)
            lo = mid + 1;
        else return (int)mid;
    }
    return -1;
}

static int glyph_class(table t, unsigned glyph)
{
    int format = word(t, 0), first = word(t, 2);
    if (first < 0)
        return -1;
    if (format == 2)
    {
        unsigned index;
        return find_range(t, (unsigned)first, glyph, &index) ? (int)index : 0;
    }
    int count = word(t, 4);
    if (format != 1 || count < 0 || !array(t, 6, (u32)count, 2))
        return -1;
    return glyph >= (unsigned)first && glyph - first < (unsigned)count ?
           word(t, 6 + (glyph - first) * 2) : 0;
}

static int pair_position(table sub, unsigned left, unsigned right, int *advance)
{
    u8 b[16];
    if (!pair_header(sub, b))
        return 0;
    int index = coverage_index(child(sub, be16(b + 2)), left);
    if (index < 0)
        return 0;
    unsigned format = be16(b), value = be16(b + 4);
    unsigned record_size = (value & 4 ? 2 : 0) + (value & 64 ? 2 : 0);
    if (format == 1)
    {
        unsigned sets = be16(b + 8);
        if ((unsigned)index >= sets || !array(sub, 10, sets, 2))
            return 0;
        table pairs = child(sub, (u32)word(sub, 10 + (u32)index * 2));
        unsigned stride = 2 + record_size;
        int n = word(pairs, 0);
        if (n < 0 || !array(pairs, 2, (u32)n, stride))
            return 0;
        unsigned lo = 0, hi = (unsigned)n;
        while (lo < hi)
        {
            unsigned mid = lo + (hi - lo) / 2, at = 2 + mid * stride;
            int glyph = word(pairs, at);
            if (glyph < 0)
                return 0;
            if (right < (unsigned)glyph)
                hi = mid;
            else if (right > (unsigned)glyph)
                lo = mid + 1;
            else
            {
                int adjustment = value & 4 ? word(pairs, at + 2) : 0;
                if (adjustment < 0)
                    return 0;
                *advance = (int16_t)adjustment;
                return 1;
            }
        }
        return 0;
    }
    unsigned rows = be16(b + 12), cols = be16(b + 14);
    int row = glyph_class(child(sub, be16(b + 8)), left);
    int col = glyph_class(child(sub, be16(b + 10)), right);
    if (row < 0 || col < 0 || (unsigned)row >= rows || (unsigned)col >= cols ||
        (record_size && !array(sub, 16, rows * cols, record_size)))
        return 0;
    int adjustment = value & 4 ? word(sub, 16 + ((u32)row * cols + (u32)col) * record_size) : 0;
    if (adjustment < 0)
        return 0;
    *advance = (int16_t)adjustment;
    return 1;
}

static int legacy_pair(table source, unsigned left, unsigned right)
{
    int count = word(source, 2);
    if (word(source, 0) != 0 || count <= 0 || count > 256)
        return 0;
    u32 key = (left << 16) | right, at = 4;
    int result = 0;
    for (int i = 0; i < count; i++)
    {
        u8 b[6];
        if (!read_bytes(source, at, b, sizeof b))
            break;
        unsigned length = be16(b + 2), coverage = be16(b + 4);
        if (length < 6 || length > source.size - at)
            break;
        table sub = {source.font, source.offset + at, length};
        at += length;
        /* Windows kern format 0, horizontal, with optional override bit. */
        if (be16(b) || (coverage & ~8u) != 1)
            continue;
        int count_pairs = word(sub, 6);
        if (count_pairs <= 0 || !array(sub, 14, (u32)count_pairs, 6))
            continue;
        unsigned lo = 0, hi = (unsigned)count_pairs;
        while (lo < hi)
        {
            unsigned mid = lo + (hi - lo) / 2;
            if (!read_bytes(sub, 14 + mid * 6, b, sizeof b))
                break;
            u32 pair = be32(b);
            if (key < pair)
                hi = mid;
            else if (key > pair)
                lo = mid + 1;
            else
            {
                if (coverage & 8)
                    result = 0;
                result += (int16_t)be16(b + 4);
                break;
            }
        }
    }
    return result;
}

int wp_kerning_pair(const wp_kerning *plan, const ttf *font, unsigned left, unsigned right)
{
    if (!left || !right || left >= font->count || right >= font->count)
        return 0;
    if (!plan->count)
        return legacy_pair((table){font, plan->kern_offset, plan->kern_size}, left, right);
    table gpos = {font, plan->gpos_offset, plan->gpos_size};
    int total = 0;
    for (unsigned i = 0; i < plan->count; i++)
    {
        table lookup = child(gpos, plan->lookup[i]);
        int type = word(lookup, 0), n = word(lookup, 4), value;
        for (int j = 0; j < n; j++)
            if (pair_position(pair_subtable(lookup, (unsigned)j, (unsigned)type), left, right, &value))
            {
                total += value;
                break;
            }
    }
    return total;
}
