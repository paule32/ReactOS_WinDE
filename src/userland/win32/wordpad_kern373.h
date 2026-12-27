#ifndef REDE_WORDPAD_KERN373_H
#define REDE_WORDPAD_KERN373_H

#include "../../native/native.h"

#define WP_KERN_LOOKUPS 64u
typedef struct
{
    u32 kern_offset, kern_size, gpos_offset, gpos_size;
    u32 lookup[WP_KERN_LOOKUPS]; /* File offsets relative to the start of GPOS. */
    unsigned count;
} wp_kerning;

/* Horizontal, design-unit advance adjustments for adjacent glyphs. */
void wp_kerning_init(wp_kerning *, const ttf *);
int wp_kerning_pair(const wp_kerning *, const ttf *, unsigned left, unsigned right);
#endif
