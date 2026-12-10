#include "../../common/sha25675.h"
/* Private integrity API, not an SSH implementation or Windows CryptoAPI. */
__declspec(dllexport) int RedeSha256(const void *p, uint32_t n, uint8_t *out)
{
    if (!out || (!p && n))
        return -1;
    sha256_sum75(p, n, out);
    return 0;
}
__declspec(dllexport) int RedeHmacSha256(const void *k, uint32_t kn, const void *p, uint32_t n,
                                         uint8_t *out)
{
    if (!out || (!k && kn) || (!p && n))
        return -1;
    hmac_sha25675(k, kn, p, n, out);
    return 0;
}
