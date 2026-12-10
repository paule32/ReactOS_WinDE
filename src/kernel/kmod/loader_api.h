#ifndef REDE_LOADER_API91_H
#define REDE_LOADER_API91_H
#include "pe32.h"
#include "../userland/dll.h"
#define KMOD_SERVICE_PE32 1u
#define KMOD_KERNEL_ABI91 0x00010000u
/* Calls are serialized. The broker owns a pin while a service is borrowed. */
typedef struct
{
    uint32_t size, abi;
    void *ctx;
    int (*publish)(void *, unsigned, unsigned, const void *);
    int (*withdraw)(void *, unsigned, unsigned);
} kmod_kernel_api91;
typedef struct
{
    uint32_t size, abi;
    int (*inspect)(const void *, size_t, struct pe_info *);
    int (*map)(const void *, size_t, void *, size_t, uint32_t);
    int (*user_parse)(const ul8 *, ul32, ul_pe *);
    int (*user_map)(const ul8 *, ul32, const ul_pe *, ul8 *, ul32, ul32);
    int (*user_bind)(ul_modules *, const ul_pe *, ul8 *, ul32 *);
    int (*user_export)(const ul_module *, const char *, ul32, ul32 *);
} pe_service91;
#endif
