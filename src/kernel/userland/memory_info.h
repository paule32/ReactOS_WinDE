#ifndef REDE_MEMORY_INFO_H
#define REDE_MEMORY_INFO_H
#include "shared.h"
#include "../../userland/shell32/memory.h"
/* PMM total/free refer to allocatable pages after boot reservations. The
 * supplied bitmap covers the managed 256 MiB physical address range. */
int ul_memory_info142(const ul_processes *, const ul_shared50 *, const ul8 *, ul32, ul32,
                      rede_memory *);
#endif
