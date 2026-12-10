#ifndef REDE_WM_GEOMETRY91_H
#define REDE_WM_GEOMETRY91_H
#include <stdint.h>
enum
{
    WM91_LEFT = 1,
    WM91_RIGHT = 2,
    WM91_TOP = 4,
    WM91_BOTTOM = 8
};
/* Pixel coordinates relative to the window; same exclusive bounds as frame30.asm. */
unsigned wm_caption91(uint32_t w, uint32_t h, uint32_t x, uint32_t y);
unsigned wm_edges91(uint32_t w, uint32_t h, uint32_t x, uint32_t y);
#endif
