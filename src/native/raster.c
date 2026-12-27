#include "native.h"
/* Bounded TrueType outline decoder and 4x4 coverage rasterizer.
   Hint instructions are skipped. The caller supplies the workspace. */
static u32 be16(const u8 *p)
{
    return (u32)p[0] * 256 + p[1];
}
static int signed16(const u8 *p)
{
    return (int)(int16_t)be16(p);
}
static int readpart(ttf *f, u32 base, u32 len, u32 *at, u8 *b, u32 n)
{
    if (*at > len || n > len - *at || f->read(f->ctx, base + *at, b, n))
        return -1;
    *at += n;
    return 0;
}
static int edge(raster_work *w, int x, int y, int xx, int yy)
{
    if (y == yy)
        return 0;
    if (w->edges >= RASTER_EDGES)
        return -1;
    w->edge[w->edges++] = (raster_edge){x, y, xx, yy};
    return 0;
}
static int curve(raster_work *w, int x, int y, int cx, int cy, int ex, int ey)
{
    for (int i = 1; i <= 8; i++)
    {
        int j = 8 - i, nx = (j * j * x + 2 * j * i * cx + i * i * ex) / 64,
            ny = (j * j * y + 2 * j * i * cy + i * i * ey) / 64;
        if (edge(w, i == 1 ? x : w->lastx, i == 1 ? y : w->lasty, nx, ny))
            return -1;
        w->lastx = nx;
        w->lasty = ny;
    }
    return 0;
}
typedef struct { int xx, xy, yx, yy, dx, dy; } transform;
typedef struct { int xmin, ymax; unsigned px, remaining; } raster_state;

/* F2Dot14 values and outline coordinates can be supplied by a font file.
 * Widen the products before combining them, then bound the transformed points. */
static int linear(int a, int x, int b, int y)
{
    return (int)(((int64_t)a * x + (int64_t)b * y) >> 14);
}

static int simple_edges(ttf *f, u32 base, u32 len, unsigned cont,
                        const transform *t, const raster_state *state, raster_work *w)
{
    u32 at = 10, n;
    u8 b[2];
    for (u32 i = 0; i < cont; i++)
    {
        if (readpart(f, base, len, &at, b, 2))
            return -1;
        w->ends[i] = (u16)be16(b);
        if (i && w->ends[i] <= w->ends[i - 1])
            return -1;
    }
    n = (u32)w->ends[cont - 1] + 1;
    if (n > RASTER_POINTS || readpart(f, base, len, &at, b, 2))
        return -1;
    u32 ins = be16(b);
    if (ins > len - at)
        return -1;
    at += ins;
    for (u32 i = 0; i < n;)
    {
        if (readpart(f, base, len, &at, b, 1))
            return -1;
        u8 flag = b[0];
        u32 run = 1;
        if (flag & 8)
        {
            if (readpart(f, base, len, &at, b, 1))
                return -1;
            run += (u32)b[0];
        }
        if (run > n - i)
            return -1;
        while (run--)
            w->flags[i++] = flag;
    }
    for (int axis = 0; axis < 2; axis++)
    {
        int v = 0;
        u8 shortbit = (u8)(2 << axis), same = (u8)(16 << axis);
        for (u32 i = 0; i < n; i++)
        {
            u8 flag = w->flags[i];
            int d = 0;
            if (flag & shortbit)
            {
                if (readpart(f, base, len, &at, b, 1))
                    return -1;
                d = (flag & same) ? b[0] : -(int)b[0];
            }
            else if (!(flag & same))
            {
                if (readpart(f, base, len, &at, b, 2))
                    return -1;
                d = signed16(b);
            }
            v += d;
            if (v < -32768 || v > 32767)
                return -1;
            if (axis)
                w->y[i] = v;
            else
                w->x[i] = v;
        }
    }
    for (u32 i = 0; i < n; i++)
    {
        int x = w->x[i], y = w->y[i];
        int sx = linear(t->xx, x, t->xy, y) + t->dx;
        int sy = linear(t->yx, x, t->yy, y) + t->dy;
        int px = (sx - state->xmin) * (int)state->px * 4 / (int)f->units;
        int py = (state->ymax - sy) * (int)state->px * 4 / (int)f->units;
        if (px < -2048 || px > 2048 || py < -2048 || py > 2048)
            return -1;
        w->x[i] = px;
        w->y[i] = py;
    }
    u32 first = 0;
    for (u32 k = 0; k < cont; k++)
    {
        u32 last = w->ends[k], i = first;
        int sx, sy;
        if (w->flags[first] & 1)
        {
            sx = w->x[first];
            sy = w->y[first];
            i++;
        }
        else if (w->flags[last] & 1)
        {
            sx = w->x[last];
            sy = w->y[last];
            last--;
        }
        else
        {
            sx = (w->x[first] + w->x[last]) / 2;
            sy = (w->y[first] + w->y[last]) / 2;
        }
        int x = sx, y = sy;
        while (i <= last)
        {
            int ex = w->x[i], ey = w->y[i];
            if (w->flags[i] & 1)
            {
                if (edge(w, x, y, ex, ey))
                    return -1;
                x = ex;
                y = ey;
                i++;
            }
            else
            {
                int cx = ex, cy = ey;
                i++;
                if (i > last)
                {
                    ex = sx;
                    ey = sy;
                }
                else if (w->flags[i] & 1)
                {
                    ex = w->x[i];
                    ey = w->y[i];
                    i++;
                }
                else
                {
                    ex = (cx + w->x[i]) / 2;
                    ey = (cy + w->y[i]) / 2;
                }
                if (curve(w, x, y, cx, cy, ex, ey))
                    return -1;
                x = ex;
                y = ey;
            }
        }
        if (edge(w, x, y, sx, sy))
            return -1;
        first = (u32)w->ends[k] + 1;
    }
    return 0;
}

static int glyph_edges(ttf *f, u32 glyph, unsigned depth, const transform *t,
                       raster_state *state, raster_work *w)
{
    u32 base, len, at = 0;
    u8 b[10];
    if (depth > 8 || !state->remaining || ttf_outline(f, glyph, &base, &len))
        return -1;
    state->remaining--;
    if (!len)
        return 0;
    if (readpart(f, base, len, &at, b, sizeof b))
        return -1;
    int count = signed16(b);
    if (count > RASTER_CONTOURS || count < -1)
        return -1;
    if (count >= 0)
        return count ? simple_edges(f, base, len, (unsigned)count, t, state, w) : 0;

    /* Common composite glyphs, including accented Latin letters, position
     * components by an XY offset. Point-number attachments fall back. */
    unsigned flags;
    do
    {
        if (readpart(f, base, len, &at, b, 4))
            return -1;
        flags = be16(b);
        unsigned child = be16(b + 2), words = flags & 1;
        if (!(flags & 2) || readpart(f, base, len, &at, b, words ? 4 : 2))
            return -1;
        int dx = words ? signed16(b) : (int)(int8_t)b[0];
        int dy = words ? signed16(b + 2) : (int)(int8_t)b[1];
        transform part = {16384, 0, 0, 16384, dx, dy};
        if (flags & 0x0080)
        {
            if (readpart(f, base, len, &at, b, 8))
                return -1;
            part.xx = signed16(b);
            part.yx = signed16(b + 2);
            part.xy = signed16(b + 4);
            part.yy = signed16(b + 6);
        }
        else if (flags & (0x0008 | 0x0040))
        {
            if (readpart(f, base, len, &at, b, flags & 0x0040 ? 4 : 2))
                return -1;
            part.xx = signed16(b);
            part.yy = flags & 0x0040 ? signed16(b + 2) : part.xx;
        }
        if (flags & 0x0800)
        {
            dx = linear(part.xx, part.dx, part.xy, part.dy);
            dy = linear(part.yx, part.dx, part.yy, part.dy);
        }
        transform next = {
            linear(t->xx, part.xx, t->xy, part.yx), linear(t->xx, part.xy, t->xy, part.yy),
            linear(t->yx, part.xx, t->yy, part.yx), linear(t->yx, part.xy, t->yy, part.yy),
            linear(t->xx, dx, t->xy, dy) + t->dx, linear(t->yx, dx, t->yy, dy) + t->dy
        };
        if (next.xx < -65536 || next.xx > 65536 || next.xy < -65536 || next.xy > 65536 ||
            next.yx < -65536 || next.yx > 65536 || next.yy < -65536 || next.yy > 65536 ||
            next.dx < -131072 || next.dx > 131072 || next.dy < -131072 || next.dy > 131072 ||
            glyph_edges(f, child, depth + 1, &next, state, w))
            return -1;
    } while (flags & 0x0020);
    return 0;
}

int ttf_raster_simple(ttf *f, u32 glyph, u32 px, u8 *out, u32 width, u32 height, raster_work *w)
{
    int box[4];
    if (!px || px > 128 || !width || !height || width > 256 || height > 256 || !f->units ||
        ttf_bounds(f, glyph, box))
        return -1;
    for (u32 i = 0; i < width * height; i++)
        out[i] = 0;
    w->edges = 0;
    raster_state state = {box[0], box[3], px, 64};
    const transform identity = {16384, 0, 0, 16384, 0, 0};
    if (glyph_edges(f, glyph, 0, &identity, &state, w))
        return -1;
    /* Accumulate winding transitions once per subscanline, rather than testing
   every edge for every sample. Exact same sample positions and strict edges. */
    int delta[1025];
    for (u32 y = 0; y < height; y++)
    {
        for (u32 sy = 0; sy < 4; sy++)
        {
            u32 samples = width * 4;
            int yy = (int)y * 8 + (int)sy * 2 + 1;
            for (u32 j = 0; j <= samples; j++)
                delta[j] = 0;
            for (u32 k = 0; k < w->edges; k++)
            {
                raster_edge e = w->edge[k];
                int ax = e.x * 2, ay = e.y * 2, bx = e.xx * 2, by = e.yy * 2, sign = 1;
                if (ay > by)
                {
                    int t = ax;
                    ax = bx;
                    bx = t;
                    t = ay;
                    ay = by;
                    by = t;
                    sign = -1;
                }
                if (yy < ay || yy >= by)
                    continue;
                /* The edge contributes on the left of its intersection. */
                int num = (bx - ax) * (yy - ay) + ax * (by - ay);
                int den = by - ay;
                u32 lo = 0, hi = samples;
                while (lo < hi)
                {
                    u32 m = lo + (hi - lo) / 2;
                    if (((int)m * 2 + 1) * den < num)
                        lo = m + 1;
                    else
                        hi = m;
                }
                if (lo)
                {
                    delta[0] += sign;
                    delta[lo] -= sign;
                }
            }
            int wind = 0;
            for (u32 j = 0; j < samples; j++)
            {
                wind += delta[j];
                if (wind)
                    out[y * width + j / 4]++;
            }
        }
        for (u32 x = 0; x < width; x++)
            out[y * width + x] = (u8)(((u32)out[y * width + x] * 255 + 8) / 16);
    }
    return 0;
}
