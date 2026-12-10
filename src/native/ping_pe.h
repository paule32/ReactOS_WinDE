#ifndef REDE_PING_PE30_H
#define REDE_PING_PE30_H
#include "console.h"
#include "../apps/ping/ping_api.h"
/* Fixed-base single-section PE32 loader. Compare the entire file against
 * the trusted program built with this kernel, before mapping/executing. */
int ping_pe_map(const u8 *file, u32 size, const u8 *trusted, u32 trusted_size, u8 *image,
                u32 capacity);
int ping_pe_install(fat32 *, const u8 *, u32);
int ping_pe_read(fat32 *, u8 *, u32, u32 *);
#ifdef REDE_PING_PE
int con_ping_exe(con_state *, fat32 *, const char *);
int native_ping_install(fat32 *);
#endif
#endif
