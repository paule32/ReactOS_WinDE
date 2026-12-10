#ifndef REDE_SHARED50_H
#define REDE_SHARED50_H
#include "platform.h"
#define UL_SHARED_LIMIT 128u
/* One cache per physical allocator. All mappings that may share pages must
 * use `platform`; the original allocator must not free shared pages directly.
 * Single CPU, serialized, inactive address spaces only. */
typedef struct
{
    ul32 phys, hash, refs;
} ul_shared_page50;
typedef struct
{
    ul_platform43 original, platform;
    ul_backend backend;
    ul_shared_page50 pages[UL_SHARED_LIMIT];
} ul_shared50;
int ul_shared_init50(ul_shared50 *, const ul_platform43 *);
/* Share exact, already relocated/bound, read-only executable DLL pages.
 * Writable pages (including IAT if writable) stay private. Returns count
 * of replaced private pages; allocation failure is only a cache miss. */
ul32 ul_share_module50(ul_shared50 *, ul32, const ul_pe *, ul32);
#endif
