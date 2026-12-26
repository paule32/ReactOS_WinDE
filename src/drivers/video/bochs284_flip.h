#ifndef BOCHS284_FLIP_H
#define BOCHS284_FLIP_H
#include "bochs264.h"
/* Packed RGB565, vertically stacked pages. No mapping or allocation here. */
static inline int bochs284_layout(const bochs264_mode *m,unsigned vram,unsigned pages,unsigned *pitch,unsigned *span) {
    if(!m || m->size!=sizeof(*m) || !pitch || !span || pages<2 || pages>3 ||
       m->bpp!=16 || (m->enable&0x41)!=0x41 || !m->width || !m->height ||
       m->width>4096 || m->height>2160 || m->virtual_width<m->width ||
       m->virtual_width>4096 || m->x || m->virtual_height<m->height*pages ||
       m->y%m->height || m->y/m->height>=pages) return -1;
    unsigned p=m->virtual_width*2, s=p*m->height;
    if(vram/s<pages) return -1;
    *pitch=p; *span=s; return 0;
}
typedef struct { unsigned pages,front,back,third; } bochs284_buffers;
static inline int bochs284_init(bochs284_buffers *b,unsigned pages,unsigned front) {
    if(!b || pages<2 || pages>3 || front>=pages) return -1;
    b->pages=pages; b->front=front; b->back=(front+1)%pages; b->third=pages==3?(front+2)%pages:~0u; return 0;
}
/* Call only after a confirmed hardware flip. */
static inline void bochs284_commit(bochs284_buffers *b) {
    unsigned old=b->front; b->front=b->back;
    if(b->pages==3) { b->back=b->third; b->third=old; } else b->back=old;
}
#endif
