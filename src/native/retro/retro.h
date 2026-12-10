#ifndef REDE_RETRO30_H
#define REDE_RETRO30_H
#include "../native.h"
/* Packed 800x600 RGB565; the 4096-byte ROM contains 512 eight-byte glyphs. */
int retro_c64_draw(const u8 *rom, u16 *surface, volatile u16 *fb, u32 pitch);
int retro_wb_start(u16 *surface, volatile u16 *fb, u32 pitch, const u8 *chars, const u8 *rows,
                   u32 free_pages);
void retro_wb_mouse(int dx, int dy, u32 buttons, u32 ticks);
void retro_wb_key(u32 scan, u32 ascii, u32 flags);
void *retro_wb_exchange174(unsigned op);
unsigned retro_c64_pcm(const int16_t **samples);
void retro_c64_bind_storage(int (*io)(int,const char *,u8 *,u32,u32 *));
#endif
