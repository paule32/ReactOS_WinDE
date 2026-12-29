#ifndef REDE_DOS21_287_H
#define REDE_DOS21_287_H
#include <stdint.h>
#if defined(__i386__) && defined(_WIN32) && defined(REDE_SHELL54)
#include "../userland/shell32/abi.h"
#define REDE_DOS21_USE_DLL 1
#endif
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
#ifdef REDE_DOS21_USE_DLL
    REDE_DOS21_REGS call={.eax=DOS21_ID287};
    return RedeDosInt21(&call)&&call.eax==DOS21_MAGIC287?call.ebx:0;
#elif defined(__i386__) && defined(_WIN32)
    uint32_t a=DOS21_ID287,b=0;
    __asm__ volatile("int $0x21" : "+a"(a), "+b"(b) : : "cc", "memory");
    return a==DOS21_MAGIC287?b:0;
#else
    return 0;
#endif
}
static inline unsigned dos21_probe287(const char *path)
{
#ifdef REDE_DOS21_USE_DLL
    REDE_DOS21_REGS call={.eax=DOS21_PROBE287,.edx=(uint32_t)(uintptr_t)path};
    if(!RedeDosInt21(&call))return 0;
    return call.eax==DOS21_WIN32_PE287||call.eax==DOS21_DOS32_PE287?call.eax:0;
#elif defined(__i386__) && defined(_WIN32)
    uint32_t a=DOS21_PROBE287;
    __asm__ volatile("int $0x21" : "+a"(a) : "d"(path) : "cc", "memory");
    return a==DOS21_WIN32_PE287||a==DOS21_DOS32_PE287?a:0;
#else
    (void)path;return 0;
#endif
}
#endif
