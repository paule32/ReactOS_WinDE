#ifndef REDE_MANAGER91_H
#define REDE_MANAGER91_H
#include "pe32.h"
#define KMOD_MAX 32
#define KMOD_DEPS 8
/* Serialized calls at passive level; backend must quiesce callbacks before stop. */
typedef struct
{
    const char *name;
    const char *deps[KMOD_DEPS];
    int (*start)(void *);
    int (*stop)(void *);
    void *ctx;
    unsigned refs, pins, state, owners;
} kmod91;
typedef struct
{
    kmod91 slots[KMOD_MAX];
    unsigned count;
} kmod_manager91;
int kmod_register91(kmod_manager91 *, const kmod91 *);
int kmod_find91(const kmod_manager91 *, const char *);
int kmod_load91(kmod_manager91 *, unsigned);
int kmod_unload91(kmod_manager91 *, unsigned);
int kmod_pin91(kmod_manager91 *, unsigned);
int kmod_unpin91(kmod_manager91 *, unsigned);
#endif
