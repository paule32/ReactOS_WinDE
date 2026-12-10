/* Compiler-generated aggregate initialization can require these primitives
   even in freestanding mode. Host test builds use the host C runtime. */
#ifdef REDE_FREESTANDING
#include <stddef.h>
void *memset(void *dst, int value, size_t n)
{
    volatile unsigned char *p = dst;
    while (n--)
        *p++ = (unsigned char)value;
    return dst;
}
void *memcpy(void *dst, const void *src, size_t n)
{
    volatile unsigned char *p = dst;
    const volatile unsigned char *q = src;
    while (n--)
        *p++ = *q++;
    return dst;
}
void *memmove(void *dst, const void *src, size_t n)
{
    volatile unsigned char *p = dst;
    const volatile unsigned char *q = src;
    if (p < q)
    {
        for (size_t i = 0; i < n; i++)
            p[i] = q[i];
    }
    else
        while (n)
        {
            n--;
            p[n] = q[n];
        }
    return dst;
}
#endif
