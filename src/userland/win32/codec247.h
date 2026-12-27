/* Image I/O for the cooperative PE32 client. stb is bundled with its
   licenses. The guest supplies memory and callback I/O, no host files.
   One still canvas, RGBA in little-endian memory. */
#include <stddef.h>
#include <stdint.h>
#ifdef _WIN32
#include "../shell32/heap.h"
void *memcpy(void *, const void *, size_t);
void *memmove(void *, const void *, size_t);
void *memset(void *, int, size_t);
int memcmp(const void *, const void *, size_t);
static int abs(int a)
{
    return a < 0 ? -a : a;
}
#define ALLOC247(n) HeapAlloc(GetProcessHeap(), 0, n)
#define FREE247(p) HeapFree(GetProcessHeap(), 0, p)
#define RESIZE247(p, n) HeapReAlloc(GetProcessHeap(), 0, p, n)
int _fltused = 0;
#else
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define ALLOC247(n) malloc(n)
#define FREE247(p) free(p)
#define RESIZE247(p, n) realloc(p, n)
#endif
#define STBI_MALLOC ALLOC247
#define STBI_REALLOC RESIZE247
#define STBI_FREE FREE247
#define STBIW_MALLOC ALLOC247
#define STBIW_REALLOC RESIZE247
#define STBIW_FREE FREE247
#define STBI_NO_STDIO
#define STBI_NO_SIMD
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_THREAD_LOCALS
#define STBI_NO_FAILURE_STRINGS
#ifdef REDE_WALLPAPER_CODEC361
#define STBI_MAX_DIMENSIONS 1920
#else
#define STBI_MAX_DIMENSIONS 1024
#define STBI_ONLY_GIF
#define STBI_ONLY_JPEG
#endif
#define STBI_ASSERT(x) ((void)0)
#define STBIW_ASSERT(x) ((void)0)
#define STBI_ONLY_BMP
#define STBI_ONLY_PNG
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#ifdef REDE_WALLPAPER_CODEC361
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "stb_image247.h"
#ifdef REDE_WALLPAPER_CODEC361
#pragma GCC diagnostic pop
#endif
#ifndef REDE_WALLPAPER_CODEC361
/* Stored DEFLATE blocks bound CPU time and scratch space in the guest. */
static unsigned char *stored247(unsigned char *p, int n, int *out, int quality)
{
    (void)quality;
    unsigned char *v = ALLOC247(n + 16 + 5 * (n / 65535));
    if (!v)
        return 0;
    int i = 0;
    unsigned a = 1, b = 0;
    v[i++] = 120;
    v[i++] = 1;
    while (n)
    {
        int k = n < 65535 ? n : 65535;
        v[i++] = (n == k);
        v[i++] = k;
        v[i++] = k >> 8;
        v[i++] = 255 - (k & 255);
        v[i++] = 255 - (k >> 8);
        n -= k;
        while (k--)
        {
            a += *p;
            if (a >= 65521)
                a -= 65521;
            b += a;
            if (b >= 65521)
                b -= 65521;
            v[i++] = *p++;
        }
    }
    v[i++] = b >> 8;
    v[i++] = b;
    v[i++] = a >> 8;
    v[i++] = a;
    *out = i;
    return v;
}
/* Flat RGBA areas are frequent in drawings. A fixed-Huffman DEFLATE block
   with distance four represents each 258-byte run in thirteen bits. Use
   stored blocks if the literals would increase the file size. */
static unsigned reverse247(unsigned code, int n)
{
    unsigned v = 0;
    while (n--)
    {
        v = (v << 1) | (code & 1);
        code >>= 1;
    }
    return v;
}
static unsigned char *compress247(unsigned char *p, int n, int *out, int quality)
{
    if (n < 260)
        return stored247(p, n, out, quality);
    unsigned char *v = ALLOC247(n + 16);
    if (!v)
        return 0;
    v[0] = 120;
    v[1] = 1;
    unsigned bits = 3, nb = 3, a = 1, b = 0, literal[256];
    for (int c = 0; c < 256; c++)
        literal[c] = c < 144 ? reverse247(48 + c, 8) : reverse247(400 + c - 144, 9);
    int i = 2;
    for (int k = 0; k < n;)
    {
        int run = 0;
        if (k >= 4 && k + 258 <= n)
            while (run < 258 && p[k + run] == p[k + run - 4])
                run++;
        if (run == 258)
        {
            bits |= (reverse247(197, 8) | (24u << 8)) << nb;
            nb += 13;
            k += 258;
        }
        else
        {
            bits |= literal[p[k]] << nb;
            nb += p[k++] < 144 ? 8 : 9;
        }
        while (nb >= 8)
        {
            v[i++] = bits;
            bits >>= 8;
            nb -= 8;
        }
        if (i >= n)
        {
            FREE247(v);
            return stored247(p, n, out, quality);
        }
    }
    nb += 7; /* end of block, symbol 256 */
    v[i++] = bits;
    if (nb > 8)
        v[i++] = bits >> 8;
    for (int j = 0; j < n; j++)
    {
        a += p[j];
        if (a >= 65521)
            a -= 65521;
        b += a;
        if (b >= 65521)
            b -= 65521;
    }
    v[i++] = b >> 8;
    v[i++] = b;
    v[i++] = a >> 8;
    v[i++] = a;
    *out = i;
    return v;
}
#define STBIW_ZLIB_COMPRESS compress247
#define STBI_WRITE_NO_STDIO
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write247.h"
enum
{
    PIC_MAX247 = 800 * 600,
    FILE_MAX247 = 2097152
};
typedef unsigned char byte247;
static unsigned le32pic(const byte247 *p)
{
    return (unsigned)p[0] + ((unsigned)p[1] << 8) + ((unsigned)p[2] << 16) + ((unsigned)p[3] << 24);
}
static void put32pic(byte247 *p, unsigned v)
{
    for (int i = 0; i < 4; i++)
        p[i] = v >> (i * 8);
}
static unsigned *decode247(byte247 *src, int size, int *w, int *h)
{
    byte247 *temp = 0, *mask = 0;
    int mw = 0, mh = 0, ms = 0;
    if (size < 12 || size > FILE_MAX247)
        return 0;
    if (le32pic(src) == 65536)
    {
        int count = src[4] + 256 * src[5], best = 0;
        if (count < 1 || count > (size - 6) / 16)
            return 0;
        byte247 *q = 0;
        for (int i = 0; i < count; i++)
        {
            byte247 *e = src + 6 + 16 * i;
            unsigned n = le32pic(e + 8), off = le32pic(e + 12);
            if (n < 8 || off > (unsigned)size || n > (unsigned)size - off)
                continue;
            int score = (e[0] ? e[0] : 256) * (e[1] ? e[1] : 256) * 64 + e[6];
            if (score > best)
            {
                best = score;
                q = e;
            }
        }
        if (!q)
            return 0;
        size = le32pic(q + 8);
        src += le32pic(q + 12);
        if (size >= 40 && le32pic(src) == 40)
        {
            mw = le32pic(src + 4);
            mh = le32pic(src + 8) / 2;
            int bits = src[14] + 256 * src[15];
            if (mw < 1 || mw > 256 || mh < 1 || mh > 256 || le32pic(src + 16) ||
                !(bits == 1 || bits == 4 || bits == 8 || bits == 24 || bits == 32))
                return 0;
            int colors = bits <= 8 ? (1 << bits) : 0;
            int off = 40 + 4 * colors, end = off + mh * ((mw * bits + 31) / 32 * 4);
            if (size < end)
                return 0;
            ms = (mw + 31) / 32 * 4;
            if (size >= end + mh * ms)
                mask = src + end;
            temp = ALLOC247(end + 14);
            if (!temp)
                return 0;
            memset(temp, 0, 14);
            temp[0] = 'B';
            temp[1] = 'M';
            put32pic(temp + 2, end + 14);
            put32pic(temp + 10, off + 14);
            memcpy(temp + 14, src, end);
            put32pic(temp + 22, mh);
            src = temp;
            size = end + 14;
        }
    }
    int x, y, c;
    unsigned *result = 0;
    if (stbi_info_from_memory(src, size, &x, &y, &c) && x > 0 && y > 0 && x <= 800 && y <= 600)
        result = (unsigned *)stbi_load_from_memory(src, size, &x, &y, &c, 4);
    if (temp)
        FREE247(temp);
    if (result)
    {
        if (x > 800 || y > 600)
        {
            FREE247(result);
            return 0;
        }
        if (mask && x == mw && y == mh)
            for (int j = 0; j < y; j++)
                for (int i = 0; i < x; i++)
                    if (mask[(y - 1 - j) * ms + i / 8] & (128 >> (i & 7)))
                        result[j * x + i] &= 0xffffff;
        *w = x;
        *h = y;
    }
    return result;
}
typedef struct
{
    byte247 *p;
    int n, err;
} Stream247;
static void emit247(void *ctx, void *src, int n)
{
    Stream247 *s = ctx;
    if (n < 0 || n > FILE_MAX247 - s->n)
    {
        s->err = 1;
        return;
    }
    memcpy(s->p + s->n, src, n);
    s->n += n;
}
/* GIF89a. Preserve small palettes exactly, quantize complex pictures to
   RGB332. Reset before code width grows past nine bits. */
static int gif247(byte247 *dst, unsigned *pixels, int w, int h)
{
    unsigned palette[256] = {0};
    int colors = 0, count = w * h, alpha = 0;
    for (int k = 0; k < count; k++)
        if ((pixels[k] >> 24) < 128)
            alpha = 1;
    colors = alpha;
    for (int k = 0; k < count && colors <= 256; k++)
    {
        if ((pixels[k] >> 24) < 128)
            continue;
        unsigned rgb = pixels[k] & 0xffffff;
        int i = alpha;
        while (i < colors && palette[i] != rgb)
            i++;
        if (i == colors)
        {
            if (i < 256)
                palette[i] = rgb;
            colors++;
        }
    }
    if (colors > 256)
        for (int i = 0; i < 256; i++)
            palette[i] =
                ((i >> 5) * 255 / 7) | ((((i >> 2) & 7) * 255 / 7) << 8) | ((i & 3) * 85 << 16);
    memcpy(dst, "GIF89a", 6);
    put32pic(dst + 6, w + (h << 16));
    dst[10] = 247;
    dst[11] = dst[12] = 0;
    int n = 13;
    for (int i = 0; i < 256; i++)
    {
        memcpy(dst + n, palette + i, 3);
        n += 3;
    }
    if (alpha)
    {
        byte247 a[] = {33, 249, 4, 1, 0, 0, 0, 0};
        memcpy(dst + n, a, 8);
        n += 8;
    }
    dst[n++] = 44;
    put32pic(dst + n, 0);
    put32pic(dst + n + 4, w + (h << 16));
    n += 8;
    dst[n++] = 0;
    dst[n++] = 8;
    int block = n++, nb = 0;
    unsigned acc = 0;
    for (int k = 0; k <= count;)
    {
        int clear = k < count && k % 250 == 0;
        for (int step = clear; step >= 0; step--)
        {
            unsigned v = 256;
            if (!step)
            {
                if (k == count)
                {
                    v = 257;
                    k++;
                }
                else
                {
                    unsigned c = pixels[k++];
                    if ((c >> 24) < 128)
                        v = 0;
                    else if (colors > 256)
                    {
                        v = (c & 224) | ((c >> 11) & 28) | ((c >> 22) & 3);
                        if (alpha && !v)
                            v = 1;
                    }
                    else
                    {
                        v = alpha;
                        while (v < 255 && palette[v] != (c & 0xffffff))
                            v++;
                    }
                }
            }
            acc |= v << nb;
            nb += 9;
            while (nb >= 8)
            {
                dst[n++] = acc;
                acc >>= 8;
                nb -= 8;
                if (n - block == 256)
                {
                    dst[block] = 255;
                    block = n++;
                }
            }
        }
    }
    if (nb)
        dst[n++] = acc;
    dst[block] = n - block - 1;
    if (n > block + 1)
        dst[n++] = 0;
    dst[n++] = 59;
    return n;
}
static int encode247(const char *ext, byte247 *dst, unsigned *pixels, int w, int h)
{
    if (!pixels || w < 1 || h < 1 || w > 800 || h > 600)
        return 0;
    Stream247 s = {dst, 0, 0};
    int ok = 0;
    if (*ext == 'G')
        return gif247(dst, pixels, w, h);
    if (*ext == 'B')
    {
        int stride = (w * 3 + 3) & ~3, n = 54 + stride * h;
        memset(dst, 0, 54);
        dst[0] = 'B';
        dst[1] = 'M';
        put32pic(dst + 2, n);
        dst[10] = 54;
        dst[14] = 40;
        put32pic(dst + 18, w);
        put32pic(dst + 22, h);
        dst[26] = 1;
        dst[28] = 24;
        put32pic(dst + 34, n - 54);
        /* Pixel bytes are overwritten below. Clear only the BMP row padding. */
        if (stride != w * 3)
            for (int j = 0; j < h; j++)
                memset(dst + 54 + j * stride + w * 3, 0, stride - w * 3);
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
            {
                unsigned c = pixels[j * w + i];
                byte247 *p = dst + 54 + (h - 1 - j) * stride + i * 3;
                p[0] = c >> 16;
                p[1] = c >> 8;
                p[2] = c;
            }
        return n;
    }
    if (*ext == 'J')
        ok = stbi_write_jpg_to_func(emit247, &s, w, h, 4, pixels, 90);
    else if (*ext == 'P' || *ext == 'I')
    {
        if (*ext == 'I')
        {
            if (w > 256 || h > 256)
                return 0;
            memset(dst, 0, 22);
            dst[2] = dst[4] = dst[10] = 1;
            dst[6] = w;
            dst[7] = h;
            dst[12] = 32;
            dst[18] = 22;
            s.n = 22;
        }
        stbi_write_force_png_filter = 0;
        ok = stbi_write_png_to_func(emit247, &s, w, h, 4, pixels, w * 4);
        if (*ext == 'I')
            put32pic(dst + 14, s.n - 22);
    }
    return ok && !s.err ? s.n : 0;
}

#endif /* REDE_WALLPAPER_CODEC361 */
