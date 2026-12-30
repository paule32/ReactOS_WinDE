#ifndef REDE_FRAME565_H
#define REDE_FRAME565_H

#include "../../include/desktop_geometry.h"
#include "../shell32/heap.h"

enum { REDE_BOOT_FRAME_PIXELS = 800 * 600 };

typedef struct {
    uint16_t *pixels;
    unsigned capacity;
} frame565;

static inline void frame565_release(frame565 *frame)
{
    if (frame->pixels) VirtualFree(frame->pixels,0,MEM_RELEASE);
    *frame=(frame565){0};
}

static inline uint16_t *frame565_pixels(frame565 *frame,uint16_t *boot,unsigned width,unsigned height)
{
    if (!width || width>REDE_DESKTOP_WIDTH || !height || height>REDE_DESKTOP_HEIGHT)
        return 0;
    unsigned pixels=width*height;
    if (pixels<=REDE_BOOT_FRAME_PIXELS) {
        frame565_release(frame);
        return boot;
    }
    if (pixels>frame->capacity) {
        uint16_t *next=VirtualAlloc(0,pixels*sizeof(*next),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        if (!next) return 0;
        frame565_release(frame);
        *frame=(frame565){next,pixels};
    }
    return frame->pixels;
}

#endif
