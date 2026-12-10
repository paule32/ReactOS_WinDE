#ifndef REDE_RUNTIME91_H
#define REDE_RUNTIME91_H
#include "module_manager.h"
#define KMOD_NAME91 48
/* Backend owns executable pages and must serialize all calls at passive level.
 * Only trusted boot images may be registered. No filesystem trust is implied. */
typedef struct
{
    void *ctx;
    void *(*alloc)(void *, size_t);
    void (*free)(void *, void *, size_t);
    int (*protect)(void *, void *, size_t, unsigned);
} kmod_memory91;
typedef struct
{
    const void *raw;
    size_t length;
    void *image;
    struct pe_info info;
    char name[KMOD_NAME91];
    char deps[KMOD_DEPS][KMOD_NAME91];
    uint32_t init, stop;
    unsigned version[4];
    kmod_memory91 mem;
    const void *api;
    unsigned handle;
} kmod_image91;
typedef struct
{
    kmod_manager91 manager;
    kmod_image91 images[KMOD_MAX];
    kmod_memory91 memory;
    const void *api;
} kmod_runtime91;
int kmod_image_register91(kmod_runtime91 *, const void *, size_t);
int kmod_command91(kmod_runtime91 *, const char *, const char *, void (*)(void *, const char *),
                   void *);
#endif
