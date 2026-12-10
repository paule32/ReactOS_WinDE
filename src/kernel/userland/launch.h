#ifndef REDE_LAUNCH45_H
#define REDE_LAUNCH45_H
#include "platform.h"
/* Explicit dependency list, dependency-first, no DllMain. Mappings belong
 * exclusively to the process and are reclaimed by process41 on reap.
 * This prepares an address space; it does not switch CR3 or execute code.
 * `name` is the PE import name, `path` is an uppercase packed FAT path. */
typedef struct
{
    const char *name;
    const char *path;
    ul32 base;
} ul_dependency45;
ul_process *ul_fat_spawn_linked(ul_processes *, fat32 *, const char *, ul32,
                                const ul_dependency45 *, ul32);
#endif
