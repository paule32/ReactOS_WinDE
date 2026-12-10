#ifndef REDE_PNG_H
#define REDE_PNG_H
#include "../native.h"
/* Bounded, non-interlaced PNG -> packed RGB565, white matte, aspect fit.
 * Caller owns the buffers; destination may be modified on failure.
 * Publish only on success. No allocation, libc, or global mutable data. */
#define PNG_MAX_FILE (128u*1024u-8u)
#define PNG_MAX_DIM 2048u
#define PNG_WORK_BYTES (192u*1024u)
int png_render_rgb565(const u8 *file, u32 size, u16 *dst, u32 width, u32 height, void *workspace,
                      u32 work_bytes);
#endif
