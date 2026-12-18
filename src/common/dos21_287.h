#ifndef REDE_DOS21_287_H
#define REDE_DOS21_287_H
#include <stdint.h>
#define DOS21_MARK287 0x21373238u
#define DOS21_ID287 0x0000fedaU
#define DOS21_PROBE287 0x0000fedbU
#define DOS21_MAGIC287 0x45444552u /* REDE, little endian */
#define DOS21_TEXT287 1u
#define DOS21_GUI287 2u
#define DOS21_OTHER287 3u
#define DOS21_WIN32_PE287 2u
#define DOS21_DOS32_PE287 3u
/* Protected-mode flat ABI. Not a real-mode MS-DOS interrupt emulator. */
static inline unsigned dos21_environment287(void)
{
#if defined(__i386__) && defined(_WIN32)
    uint32_t a=DOS21_ID287,b=0;
    __asm__ volatile("int $0x21" : "+a"(a), "+b"(b) : : "cc", "memory");
    return a==DOS21_MAGIC287?b:0;
#else
    return 0;
#endif
}
static inline unsigned dos21_probe287(const char *path)
{
#if defined(__i386__) && defined(_WIN32)
    uint32_t a=DOS21_PROBE287;
    __asm__ volatile("int $0x21" : "+a"(a) : "d"(path) : "cc", "memory");
    return a==DOS21_WIN32_PE287||a==DOS21_DOS32_PE287?a:0;
#else
    (void)path;return 0;
#endif
}
#endif
