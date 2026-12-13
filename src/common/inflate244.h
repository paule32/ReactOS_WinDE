/* Freestanding, bounded RFC 1951 decoder. Caller owns both buffers. */
#ifndef REDE_INFLATE244_H
#define REDE_INFLATE244_H
#ifndef DEFLATE_WROTE244
#define DEFLATE_WROTE244(n) ((void)0)
#endif
static int df244_match(unsigned char *out, unsigned *pos, unsigned cap, unsigned d, unsigned n)
{
    unsigned i = *pos;
    if (!d || d > i || n > cap - i)
        return 0;
    while (n--)
    {
        out[i] = out[i - d];
        i++;
        DEFLATE_WROTE244(i);
    }
    *pos = i;
    return 1;
}
/* RFC 1951, canonical Huffman codes in transmission order. */
typedef struct
{
    const unsigned char *p;
    unsigned n, i, bits, buf, err;
} df244_Bits;
static unsigned df244_get(df244_Bits *b, unsigned k)
{
    unsigned v;
    while (b->bits < k)
    {
        if (b->i == b->n)
        {
            b->err = 1;
            return 0;
        }
        b->buf |= (unsigned)b->p[b->i++] << b->bits;
        b->bits += 8;
    }
    v = b->buf & ((1u << k) - 1);
    b->buf >>= k;
    b->bits -= k;
    return v;
}
typedef struct
{
    unsigned short count[16], symbols[288];
} df244_Huff;
static int df244_tree(df244_Huff *h, const unsigned char *lens, unsigned n)
{
    unsigned i, k, off[16];
    int left = 1;
    for (i = 0; i < 16; i++)
        h->count[i] = 0;
    for (i = 0; i < n; i++)
    {
        if (lens[i] > 15)
            return 0;
        h->count[lens[i]]++;
    }
    for (k = 1; k <= 15; k++)
    {
        left = left * 2 - h->count[k];
        if (left < 0)
            return 0;
    }
    off[1] = 0;
    for (k = 1; k < 15; k++)
        off[k + 1] = off[k] + h->count[k];
    for (i = 0; i < n; i++)
        if (lens[i])
            h->symbols[off[lens[i]]++] = (unsigned short)i;
    return 1;
}
static int df244_sym(df244_Bits *b, const df244_Huff *h)
{
    unsigned code = 0, first = 0, index = 0, k, c;
    for (k = 1; k <= 15; k++)
    {
        code |= df244_get(b, 1);
        c = h->count[k];
        if (b->err)
            return -1;
        if (code >= first && code - first < c)
            return h->symbols[index + code - first];
        index += c;
        first = (first + c) << 1;
        code <<= 1;
    }
    return -1;
}
static const unsigned short df244_lb[29] = {3,  4,  5,  6,   7,   8,   9,   10,  11, 13,
                                            15, 17, 19, 23,  27,  31,  35,  43,  51, 59,
                                            67, 83, 99, 115, 131, 163, 195, 227, 258};
static const unsigned char df244_lx[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                           2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const unsigned short df244_db[30] = {
    1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
    193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
static const unsigned char df244_dx[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                                           6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
static const unsigned char df244_order[19] = {16, 17, 18, 0, 8,  7, 9,  6, 10, 5,
                                              11, 4,  12, 3, 13, 2, 14, 1, 15};
static int df244_inflate(const unsigned char *p, unsigned n, unsigned char *o, unsigned cap)
{
    df244_Bits b = {p, n, 0, 0, 0, 0};
    df244_Huff lit, dist; /* Reuse the distance table for the code-length alphabet. */
    unsigned char lens[320], cs[19];
    unsigned j = 0, last, type, k, i, nl, nd, nc, run, v, d;
    int s;
    do
    {
        last = df244_get(&b, 1);
        type = df244_get(&b, 2);
        if (b.err)
            return 0;
        if (type == 0)
        {
            b.buf = 0;
            b.bits = 0;
            k = df244_get(&b, 16);
            v = df244_get(&b, 16);
            if (b.err || (k ^ v) != 65535 || k > cap - j)
                return 0;
            while (k--)
            {
                o[j++] = (unsigned char)df244_get(&b, 8);
                if (b.err)
                    return 0;
                DEFLATE_WROTE244(j);
            }
            if (b.err)
                return 0;
            continue;
        }
        if (type == 1)
        {
            nl = 288;
            nd = 32;
            for (i = 0; i < nl; i++)
                lens[i] = (i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8);
            for (i = 0; i < nd; i++)
                lens[nl + i] = 5;
        }
        else if (type == 2)
        {
            nl = df244_get(&b, 5) + 257;
            nd = df244_get(&b, 5) + 1;
            nc = df244_get(&b, 4) + 4;
            if (b.err || nl > 286)
                return 0;
            for (i = 0; i < 19; i++)
                cs[i] = 0;
            for (i = 0; i < nc; i++)
                cs[df244_order[i]] = (unsigned char)df244_get(&b, 3);
            if (b.err || !df244_tree(&dist, cs, 19))
                return 0;
            for (i = 0; i < nl + nd;)
            {
                s = df244_sym(&b, &dist);
                if (s < 0)
                    return 0;
                if (s < 16)
                {
                    lens[i++] = (unsigned char)s;
                    continue;
                }
                if (s == 16)
                {
                    if (!i)
                        return 0;
                    v = lens[i - 1];
                    run = df244_get(&b, 2) + 3;
                }
                else if (s == 17)
                {
                    v = 0;
                    run = df244_get(&b, 3) + 3;
                }
                else if (s == 18)
                {
                    v = 0;
                    run = df244_get(&b, 7) + 11;
                }
                else
                    return 0;
                if (b.err || run > nl + nd - i)
                    return 0;
                while (run--)
                    lens[i++] = (unsigned char)v;
            }
        }
        else
            return 0;
        if (!lens[256] || !df244_tree(&lit, lens, nl) || !df244_tree(&dist, lens + nl, nd))
            return 0;
        for (;;)
        {
            s = df244_sym(&b, &lit);
            if (s < 0)
                return 0;
            if (s < 256)
            {
                if (j == cap)
                    return 0;
                o[j++] = (unsigned char)s;
                DEFLATE_WROTE244(j);
            }
            else if (s == 256)
                break;
            else
            {
                if (s > 285)
                    return 0;
                s -= 257;
                k = df244_lb[s] + df244_get(&b, df244_lx[s]);
                s = df244_sym(&b, &dist);
                if (s < 0 || s >= 30)
                    return 0;
                d = df244_db[s] + df244_get(&b, df244_dx[s]);
                if (b.err || !df244_match(o, &j, cap, d, k))
                    return 0;
            }
        }
    } while (!last);
    return !b.err && b.i == n && j == cap;
}

#undef DEFLATE_WROTE244
#endif
