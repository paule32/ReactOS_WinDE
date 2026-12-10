#ifndef REDE_SHA25675_H
#define REDE_SHA25675_H
#include <stdint.h>
#include <stddef.h>
typedef struct
{
    uint32_t h[8], bytes_lo, bytes_hi, used;
    uint8_t block[64];
} sha25675;
void sha256_init75(sha25675 *);
void sha256_update75(sha25675 *, const void *, size_t);
void sha256_final75(sha25675 *, uint8_t[32]);
void sha256_sum75(const void *, size_t, uint8_t[32]);
void hmac_sha25675(const void *, size_t, const void *, size_t, uint8_t[32]);
#endif
