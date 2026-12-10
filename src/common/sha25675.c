/* SHA-256 compression and padding as specified in FIPS 180-4; HMAC per
 * RFC 2104. Project implementation for integrity/hash experiments, NOT
 * an audited SSH cryptographic library. No entropy or encryption here. */
#include "sha25675.h"
static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
static uint32_t rr(uint32_t x, unsigned n)
{
    return (x >> n) | (x << (32 - n));
}
static void wipe(void *p, size_t n)
{
    volatile uint8_t *b = p;
    while (n--)
        *b++ = 0;
}
static uint32_t be(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}
static void store(uint8_t *p, uint32_t x)
{
    p[0] = (uint8_t)(x >> 24);
    p[1] = (uint8_t)(x >> 16);
    p[2] = (uint8_t)(x >> 8);
    p[3] = (uint8_t)x;
}
static void compress(sha25675 *s)
{
    uint32_t w[64];
    for (unsigned i = 0; i < 16; i++)
        w[i] = be(s->block + i * 4);
    for (unsigned i = 16; i < 64; i++)
    {
        uint32_t x = w[i - 15], y = w[i - 2];
        w[i] = w[i - 16] + (rr(x, 7) ^ rr(x, 18) ^ (x >> 3)) + w[i - 7] +
               (rr(y, 17) ^ rr(y, 19) ^ (y >> 10));
    }
    uint32_t a = s->h[0], b = s->h[1], c = s->h[2], d = s->h[3], e = s->h[4], f = s->h[5],
             g = s->h[6], h = s->h[7];
    for (unsigned i = 0; i < 64; i++)
    {
        uint32_t t = h + (rr(e, 6) ^ rr(e, 11) ^ rr(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i],
                 u = (rr(a, 2) ^ rr(a, 13) ^ rr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g;
        g = f;
        f = e;
        e = d + t;
        d = c;
        c = b;
        b = a;
        a = t + u;
    }
    s->h[0] += a;
    s->h[1] += b;
    s->h[2] += c;
    s->h[3] += d;
    s->h[4] += e;
    s->h[5] += f;
    s->h[6] += g;
    s->h[7] += h;
    wipe(w, sizeof w);
}
void sha256_init75(sha25675 *s)
{
    static const uint32_t init[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                     0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    for (unsigned i = 0; i < 8; i++)
        s->h[i] = init[i];
    s->bytes_lo = s->bytes_hi = s->used = 0;
}
void sha256_update75(sha25675 *s, const void *p, size_t n)
{
    const uint8_t *b = p;
    while (n)
    {
        unsigned k = 64 - s->used;
        if (n < k)
            k = (unsigned)n;
        for (unsigned i = 0; i < k; i++)
            s->block[s->used + i] = b[i];
        s->used += k;
        uint32_t old = s->bytes_lo;
        s->bytes_lo += k;
        if (s->bytes_lo < old)
            s->bytes_hi++;
        b += k;
        n -= k;
        if (s->used == 64)
        {
            compress(s);
            s->used = 0;
        }
    }
}
void sha256_final75(sha25675 *s, uint8_t out[32])
{
    uint32_t hi = (s->bytes_hi << 3) | (s->bytes_lo >> 29), lo = s->bytes_lo << 3;
    s->block[s->used++] = 0x80;
    if (s->used > 56)
    {
        while (s->used < 64)
            s->block[s->used++] = 0;
        compress(s);
        s->used = 0;
    }
    while (s->used < 56)
        s->block[s->used++] = 0;
    store(s->block + 56, hi);
    store(s->block + 60, lo);
    compress(s);
    for (unsigned i = 0; i < 8; i++)
        store(out + 4 * i, s->h[i]);
    wipe(s, sizeof *s);
}
void sha256_sum75(const void *p, size_t n, uint8_t out[32])
{
    sha25675 s;
    sha256_init75(&s);
    sha256_update75(&s, p, n);
    sha256_final75(&s, out);
}
void hmac_sha25675(const void *k, size_t kn, const void *p, size_t n, uint8_t out[32])
{
    uint8_t key[64] = {0}, inner[32];
    sha25675 s;
    if (kn > 64)
        sha256_sum75(k, kn, key);
    else
        for (size_t i = 0; i < kn; i++)
            key[i] = ((const uint8_t *)k)[i];
    for (unsigned i = 0; i < 64; i++)
        key[i] ^= 0x36;
    sha256_init75(&s);
    sha256_update75(&s, key, 64);
    sha256_update75(&s, p, n);
    sha256_final75(&s, inner);
    for (unsigned i = 0; i < 64; i++)
        key[i] ^= 0x36 ^ 0x5c;
    sha256_init75(&s);
    sha256_update75(&s, key, 64);
    sha256_update75(&s, inner, 32);
    sha256_final75(&s, out);
    wipe(key, sizeof key);
    wipe(inner, sizeof inner);
}
