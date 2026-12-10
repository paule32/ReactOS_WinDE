#include "png.h"
/* PNG 1.2 scanlines and zlib/DEFLATE. All arithmetic is bounded to 32 bits. */
typedef struct
{
    u8 compressed[128u * 1024u];
    u8 window[32768];
    u8 row[2][PNG_MAX_DIM * 8];
} png_work;
_Static_assert(sizeof(png_work) == PNG_WORK_BYTES, "PNG workspace ABI");
typedef struct
{
    png_work *w;
    u16 *dst;
    const u8 *palette, *trans;
    u32 colors, trans_len, sw, sh, dw, dh, fitw, fith, left, top;
    u32 depth, type, channels, rowbytes, bpp, expected, produced, y, col, next_y;
    u32 a, b, window_limit;
    u8 filter;
} png_state;
typedef struct
{
    const u8 *p;
    u32 pos, end, bits, count;
    int bad;
} bitstream;
typedef struct
{
    u16 count[16], symbol[288];
} huffman;
static u32 be32(const u8 *p)
{
    return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
}
static u32 be16(const u8 *p)
{
    return (u32)p[0] << 8 | p[1];
}
static u32 crc32(const u8 *p, u32 n)
{
    u32 c = ~0u;
    while (n--)
    {
        c ^= *p++;
        for (u32 i = 0; i < 8; i++)
            c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u)));
    }
    return ~c;
}
static int parse(png_state *s, const u8 *p, u32 n, u32 *packed)
{
    static const u8 sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    if (n < 45 || n > PNG_MAX_FILE)
        return -1;
    for (u32 i = 0; i < 8; i++)
        if (p[i] != sig[i])
            return -1;
    u32 off = 8, phase = 0, have_plte = 0, have_trans = 0;
    *packed = 0;
    while (n - off >= 12)
    {
        u32 len = be32(p + off), tag = be32(p + off + 4);
        const u8 *d = p + off + 8;
        if (len > n - off - 12 || crc32(p + off + 4, len + 4) != be32(d + len))
            return -1;
        off += len + 12;
        if (!phase && tag != 0x49484452u)
            return -1;
        if (tag == 0x49484452u)
        { /* IHDR */
            if (phase || len != 13)
                return -1;
            s->sw = be32(d);
            s->sh = be32(d + 4);
            s->depth = d[8];
            s->type = d[9];
            if (!s->sw || !s->sh || s->sw > PNG_MAX_DIM || s->sh > PNG_MAX_DIM || d[10] || d[11] ||
                d[12])
                return -1;
            switch (s->type)
            {
            case 0:
                s->channels = 1;
                break;
            case 2:
                s->channels = 3;
                break;
            case 3:
                s->channels = 1;
                break;
            case 4:
                s->channels = 2;
                break;
            case 6:
                s->channels = 4;
                break;
            default:
                return -1;
            }
            if (s->depth != 8 && !(s->depth == 16 && s->type != 3) &&
                !((s->type == 0 || s->type == 3) &&
                  (s->depth == 1 || s->depth == 2 || s->depth == 4)))
                return -1;
            s->rowbytes = (s->sw * s->channels * s->depth + 7) / 8;
            s->bpp = (s->channels * s->depth + 7) / 8;
            s->expected = (s->rowbytes + 1) * s->sh;
            phase = 1;
        }
        else if (tag == 0x504c5445u)
        { /* PLTE */
            if (phase != 1 || have_plte || have_trans || s->type == 0 || s->type == 4 || !len ||
                len % 3 || len > 768)
                return -1;
            s->colors = len / 3;
            s->palette = d;
            have_plte = 1;
            if (s->type == 3 && s->colors > (1u << s->depth))
                return -1;
        }
        else if (tag == 0x74524e53u)
        { /* tRNS */
            if (phase != 1 || have_trans)
                return -1;
            if (s->type == 3)
            {
                if (!have_plte || !len || len > s->colors)
                    return -1;
            }
            else if (s->type == 0)
            {
                if (len != 2 || be16(d) > ((1u << s->depth) - 1))
                    return -1;
            }
            else if (s->type == 2)
            {
                if (len != 6 || be16(d) > ((1u << s->depth) - 1) ||
                    be16(d + 2) > ((1u << s->depth) - 1) || be16(d + 4) > ((1u << s->depth) - 1))
                    return -1;
            }
            else
                return -1;
            s->trans = d;
            s->trans_len = len;
            have_trans = 1;
        }
        else if (tag == 0x49444154u)
        { /* IDAT */
            if (phase > 2 || (s->type == 3 && !have_plte) ||
                len > sizeof(s->w->compressed) - *packed)
                return -1;
            for (u32 i = 0; i < len; i++)
                s->w->compressed[*packed + i] = d[i];
            *packed += len;
            phase = 2;
        }
        else if (tag == 0x49454e44u)
        { /* IEND */
            return (phase >= 2 && *packed >= 6 && !len && off == n) ? 0 : -1;
        }
        else
        {
            if (!(tag & 0x20000000u))
                return -1; /* unknown critical chunk */
            if (phase == 2)
                phase = 3; /* IDAT sequence must be contiguous */
        }
    }
    return -1;
}
static u32 sample(const u8 *row, u32 idx, u32 depth)
{
    if (depth == 8)
        return row[idx];
    if (depth == 16)
        return be16(row + idx * 2);
    u32 bit = idx * depth;
    return (row[bit / 8] >> (8 - depth - (bit & 7))) & ((1u << depth) - 1);
}
static u32 byte_sample(u32 v, u32 depth)
{
    return depth == 16 ? v >> 8 : (depth == 8 ? v : v * 255 / ((1u << depth) - 1));
}
static int pixel(const png_state *s, const u8 *row, u32 x, u16 *out)
{
    u32 r, g, b, a = 255, i = x * s->channels, v = sample(row, i, s->depth);
    if (s->type == 3)
    {
        if (v >= s->colors)
            return -1;
        r = s->palette[v * 3];
        g = s->palette[v * 3 + 1];
        b = s->palette[v * 3 + 2];
        if (v < s->trans_len)
            a = s->trans[v];
    }
    else if (s->type == 0 || s->type == 4)
    {
        r = g = b = byte_sample(v, s->depth);
        if (s->type == 4)
            a = byte_sample(sample(row, i + 1, s->depth), s->depth);
        else if (s->trans && v == be16(s->trans))
            a = 0;
    }
    else
    {
        u32 gv = sample(row, i + 1, s->depth), bv = sample(row, i + 2, s->depth);
        r = byte_sample(v, s->depth);
        g = byte_sample(gv, s->depth);
        b = byte_sample(bv, s->depth);
        if (s->type == 6)
            a = byte_sample(sample(row, i + 3, s->depth), s->depth);
        else if (s->trans && v == be16(s->trans) && gv == be16(s->trans + 2) &&
                 bv == be16(s->trans + 4))
            a = 0;
    }
    /* Straight alpha composited against the Amiga screen's white background. */
    if (a != 255)
    {
        r = (r * a + 255 * (255 - a) + 127) / 255;
        g = (g * a + 255 * (255 - a) + 127) / 255;
        b = (b * a + 255 * (255 - a) + 127) / 255;
    }
    *out = (u16)((r >> 3) << 11 | (g >> 2) << 5 | (b >> 3));
    return 0;
}
static int paeth(int a, int b, int c)
{
    int p = a + b - c, pa = p - a, pb = p - b, pc = p - c;
    if (pa < 0)
        pa = -pa;
    if (pb < 0)
        pb = -pb;
    if (pc < 0)
        pc = -pc;
    return pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
}
static int complete_row(png_state *s)
{
    u8 *r = s->w->row[s->y & 1], *prev = s->w->row[(s->y & 1) ^ 1];
    for (u32 i = 0; i < s->rowbytes; i++)
    {
        u32 a = i >= s->bpp ? r[i - s->bpp] : 0, b = s->y ? prev[i] : 0,
            c = s->y && i >= s->bpp ? prev[i - s->bpp] : 0, f = 0;
        switch (s->filter)
        {
        case 1:
            f = a;
            break;
        case 2:
            f = b;
            break;
        case 3:
            f = (a + b) / 2;
            break;
        case 4:
            f = (u32)paeth((int)a, (int)b, (int)c);
            break;
        default:
            break;
        }
        r[i] = (u8)(r[i] + f);
    }
    /* Validate every palette index, including pixels skipped by scaling. */
    if (s->type == 3)
        for (u32 x = 0; x < s->sw; x++)
            if (sample(r, x, s->depth) >= s->colors)
                return -1;
    u16 *first = 0;
    while (s->next_y < s->fith && s->next_y * s->sh / s->fith == s->y)
    {
        u16 *d = s->dst + (s->top + s->next_y) * s->dw + s->left;
        if (!first)
        {
            for (u32 x = 0; x < s->fitw; x++)
                if (pixel(s, r, x * s->sw / s->fitw, d + x))
                    return -1;
            first = d;
        }
        else
            for (u32 x = 0; x < s->fitw; x++)
                d[x] = first[x];
        s->next_y++;
    }
    s->y++;
    s->col = 0;
    return 0;
}
static int emit(png_state *s, u32 v)
{
    if (s->produced >= s->expected)
        return -1;
    s->w->window[s->produced & 32767] = (u8)v;
    s->produced++;
    s->a += v;
    if (s->a >= 65521)
        s->a -= 65521;
    s->b += s->a;
    if (s->b >= 65521)
        s->b -= 65521;
    if (!s->col)
    {
        if (v > 4)
            return -1;
        s->filter = (u8)v;
        s->col = 1;
        return 0;
    }
    s->w->row[s->y & 1][s->col - 1] = (u8)v;
    if (s->col++ == s->rowbytes)
        return complete_row(s);
    return 0;
}
static u32 bits(bitstream *b, u32 n)
{
    while (b->count < n)
    {
        if (b->pos >= b->end)
        {
            b->bad = 1;
            return 0;
        }
        b->bits |= (u32)b->p[b->pos++] << b->count;
        b->count += 8;
    }
    u32 v = b->bits & ((1u << n) - 1);
    b->bits >>= n;
    b->count -= n;
    return v;
}
/* Canonical Huffman tree, lengths <=15. Return unused code space. */
static int tree(huffman *h, const u8 *l, u32 n)
{
    u16 off[16];
    for (u32 i = 0; i < 16; i++)
        h->count[i] = 0;
    for (u32 i = 0; i < n; i++)
    {
        if (l[i] > 15)
            return -1;
        h->count[l[i]]++;
    }
    int left = 1;
    for (u32 i = 1; i <= 15; i++)
    {
        left = left * 2 - h->count[i];
        if (left < 0)
            return -1;
    }
    off[1] = 0;
    for (u32 i = 1; i < 15; i++)
        off[i + 1] = off[i] + h->count[i];
    for (u32 i = 0; i < n; i++)
        if (l[i])
            h->symbol[off[l[i]]++] = (u16)i;
    return left;
}
static int symbol(bitstream *b, const huffman *h)
{
    u32 code = 0, first = 0, index = 0;
    for (u32 len = 1; len <= 15; len++)
    {
        code |= bits(b, 1);
        if (b->bad)
            return -1;
        u32 count = h->count[len];
        if (code >= first && code - first < count)
            return h->symbol[index + code - first];
        index += count;
        first = (first + count) << 1;
        code <<= 1;
    }
    return -1;
}
static int trees(bitstream *b, u32 type, huffman *lit, huffman *dist)
{
    u8 l[320];
    if (type == 1)
    {
        for (u32 i = 0; i < 288; i++)
            l[i] = (u8)(i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8);
        for (u32 i = 288; i < 320; i++)
            l[i] = 5;
        return tree(lit, l, 288) || tree(dist, l + 288, 32) ? -1 : 0;
    }
    static const u8 order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    u32 nl = bits(b, 5) + 257, nd = bits(b, 5) + 1, nc = bits(b, 4) + 4;
    if (b->bad || nl > 286 || nd > 32)
        return -1;
    u8 cl[19] = {0};
    for (u32 i = 0; i < nc; i++)
        cl[order[i]] = (u8)bits(b, 3);
    huffman code;
    if (b->bad || tree(&code, cl, 19) != 0)
        return -1;
    u32 i = 0;
    while (i < nl + nd)
    {
        int v = symbol(b, &code);
        if (v < 0)
            return -1;
        if (v < 16)
        {
            l[i++] = (u8)v;
            continue;
        }
        u32 count, val = 0;
        if (v == 16)
        {
            if (!i)
                return -1;
            val = l[i - 1];
            count = bits(b, 2) + 3;
        }
        else if (v == 17)
            count = bits(b, 3) + 3;
        else if (v == 18)
            count = bits(b, 7) + 11;
        else
            return -1;
        if (b->bad || count > nl + nd - i)
            return -1;
        while (count--)
            l[i++] = (u8)val;
    }
    if (!l[256])
        return -1;
    int a = tree(lit, l, nl), d = tree(dist, l + nl, nd);
    if (a < 0 || d < 0)
        return -1;
    /* Incomplete trees are valid only for a single one-bit code, or an
       empty distance tree when the block has no length/distance pairs. */
    if (a && !(lit->count[1] == 1 && lit->count[0] == nl - 1))
        return -1;
    if (d && !(dist->count[1] == 1 && dist->count[0] == nd - 1) && dist->count[0] != nd)
        return -1;
    return 0;
}
static int inflate(png_state *s, u32 size)
{
    const u8 *p = s->w->compressed;
    if (size < 6 || (p[0] & 15) != 8 || (p[0] >> 4) > 7 || (((u32)p[0] << 8) | p[1]) % 31 ||
        (p[1] & 32))
        return -1;
    s->window_limit = 1u << ((p[0] >> 4) + 8);
    s->a = 1;
    s->b = 0;
    bitstream b = {p, 2, size - 4, 0, 0, 0};
    u32 final;
    static const u16 lb[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                               31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
    static const u8 le[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                              2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    static const u16 db[30] = {1,    2,    3,    4,    5,    7,    9,    13,    17,    25,
                               33,   49,   65,   97,   129,  193,  257,  385,   513,   769,
                               1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    do
    {
        final = bits(&b, 1);
        u32 type = bits(&b, 2);
        if (b.bad || type == 3)
            return -1;
        if (!type)
        {
            b.bits = b.count = 0;
            u32 len = bits(&b, 16), inv = bits(&b, 16);
            if (b.bad || (len ^ inv) != 65535 || len > b.end - b.pos)
                return -1;
            while (len--)
                if (emit(s, b.p[b.pos++]))
                    return -1;
            continue;
        }
        huffman lit, dist;
        if (trees(&b, type, &lit, &dist))
            return -1;
        for (;;)
        {
            int v = symbol(&b, &lit);
            if (v < 0 || v > 285)
                return -1;
            if (v < 256)
            {
                if (emit(s, (u32)v))
                    return -1;
                continue;
            }
            if (v == 256)
                break;
            u32 i = (u32)v - 257, len = lb[i] + bits(&b, le[i]);
            int ds = symbol(&b, &dist);
            if (ds < 0 || ds >= 30)
                return -1;
            u32 d = (u32)ds, extra = d < 4 ? 0 : d / 2 - 1, back = db[d] + bits(&b, extra);
            if (b.bad || back > s->produced || back > s->window_limit ||
                len > s->expected - s->produced)
                return -1;
            while (len--)
                if (emit(s, s->w->window[(s->produced - back) & 32767]))
                    return -1;
        }
    } while (!final);
    return (!b.bad && b.pos == b.end && s->produced == s->expected && s->y == s->sh &&
            s->next_y == s->fith && ((s->b << 16) | s->a) == be32(p + size - 4))
               ? 0
               : -1;
}
int png_render_rgb565(const u8 *file, u32 size, u16 *dst, u32 width, u32 height, void *workspace,
                      u32 work_bytes)
{
    if (!file || !dst || !workspace || work_bytes < sizeof(png_work) || !width || !height ||
        width > PNG_MAX_DIM || height > PNG_MAX_DIM)
        return -1;
    png_state s = {0};
    s.w = workspace;
    s.dst = dst;
    s.dw = width;
    s.dh = height;
    u32 packed;
    if (parse(&s, file, size, &packed))
        return -2;
    /* Fit, without stretching or cropping. Native resolution is preserved
       whenever the source already fits in the target. */
    s.fitw = s.sw;
    s.fith = s.sh;
    if (s.fitw > width || s.fith > height)
    {
        if (width * s.sh <= height * s.sw)
        {
            s.fitw = width;
            s.fith = width * s.sh / s.sw;
            if (!s.fith)
                s.fith = 1;
        }
        else
        {
            s.fith = height;
            s.fitw = height * s.sw / s.sh;
            if (!s.fitw)
                s.fitw = 1;
        }
    }
    s.left = (width - s.fitw) / 2;
    s.top = (height - s.fith) / 2;
    for (u32 i = 0; i < width * height; i++)
        dst[i] = 0xffff;
    return inflate(&s, packed) ? -3 : 0;
}
