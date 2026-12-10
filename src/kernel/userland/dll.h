#ifndef REDE_DLL42_H
#define REDE_DLL42_H
#include "process.h"
#define UL_MODULE_LIMIT 16
#define UL_MODULE_NAME 64
/* Per-process registry. Caller owns the backing images and must retain them
   until unload. All dependencies must already be registered. No DllMain. */
typedef struct
{
    char name[UL_MODULE_NAME];
    ul_pe pe;
    ul8 *image;
    ul32 base, refs, deps;
} ul_module;
typedef struct
{
    ul_module slots[UL_MODULE_LIMIT];
} ul_modules;
void ul_modules_init(ul_modules *);
ul_module *ul_module_get(ul_modules *, const char *);
ul_module *ul_module_load(ul_modules *, const char *, const ul8 *, ul32, ul8 *, ul32, ul32);
int ul_module_free(ul_modules *, ul_module *);
int ul_module_export(const ul_module *, const char *, ul32, ul32 *);
/* Bind imports of a mapped image against registered DLLs. Returned mask pins
   dependencies; release via ul_module_unbind. Failure leaves no pins, but
   image may be partially patched and must be discarded. */
int ul_module_bind(ul_modules *, const ul_pe *, ul8 *, ul32 *);
void ul_module_unbind(ul_modules *, ul32);
#endif
