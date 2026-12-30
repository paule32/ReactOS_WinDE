#ifndef REDE_VIDEO_MODES351_H
#define REDE_VIDEO_MODES351_H
#include <stdint.h>
/* Guest ABI: no hardware addresses, kernel pointers or callback pointers. */
#define V351_ABI 2u
#define V351_MAX 16u
#define V351_BIOS 1u
#define V351_BOCHS 2u
#define V351_SWITCH 1u
#define V351_RGB565 1u
#define V351_BGR24 2u
#define V351_XRGB8888 3u
#define V351_TICKS_PER_SECOND 100u
#define V351_TIMEOUT (20u * V351_TICKS_PER_SECOND)
enum { V351_IDLE, V351_TRIAL, V351_FAULT };
enum { V351_OK, V351_SAME, V351_UNAVAILABLE, V351_INVALID, V351_STALE,
       V351_UNSUPPORTED, V351_BUSY, V351_NOT_OWNER, V351_APPLY_FAILED,
       V351_CANCELLED, V351_EXPIRED, V351_CONFIRMED, V351_RECOVERY_FAILED,
       V351_LOST, V351_CONFIRMED_UNSAVED, V351_RESTORED, V351_SAVED_MODE_UNAVAILABLE,
       V351_DEFAULT_RESTORED, V351_DEFAULT_UNSAVED, V351_DEFAULT_UNAVAILABLE };
typedef struct {
    uint32_t id,width,height,bpp,pitch,format;
} video351_mode;
typedef struct {
    uint32_t size,abi,backend,flags,count,active,adapter,scanout;
    video351_mode modes[V351_MAX];
    char monitor_name[16];
} video351_catalog;
typedef struct {
    video351_catalog catalog;
    uint32_t generation,state,token,owned,remaining,last;
} video351_view;
_Static_assert(sizeof(video351_mode)==24,"mode ABI");
_Static_assert(sizeof(video351_catalog)==432,"catalog ABI");
_Static_assert(sizeof(video351_view)==456,"view ABI");
static inline int v351_mode_valid(const video351_mode *m) {
    if(!m->id||!m->width||m->width>4096||!m->height||m->height>2160)return 0;
    if(!((m->bpp==16&&m->format==V351_RGB565)||(m->bpp==24&&m->format==V351_BGR24)||
         (m->bpp==32&&m->format==V351_XRGB8888)))return 0;
    return m->pitch>=m->width*(m->bpp/8)&&m->pitch<=0xffffffffu/m->height;
}
static inline int v351_mode_eq(const video351_mode *a,const video351_mode *b) {
    return a->id==b->id&&a->width==b->width&&a->height==b->height&&a->bpp==b->bpp&&
           a->pitch==b->pitch&&a->format==b->format;
}
static inline int v351_catalog_valid(const video351_catalog *c) {
    if(!c||c->size!=sizeof *c||c->abi!=V351_ABI||!c->backend||
       c->flags&~V351_SWITCH||!c->count||c->count>V351_MAX||c->active>=c->count||
       c->scanout>=16)return 0;
    for(unsigned i=0;i<c->count;i++){
        if(!v351_mode_valid(&c->modes[i]))return 0;
        /* The ABI has no refresh-rate selector: each geometry/depth is unique. */
        for(unsigned j=0;j<i;j++)if(c->modes[i].id==c->modes[j].id||
            (c->modes[i].width==c->modes[j].width&&c->modes[i].height==c->modes[j].height&&
             c->modes[i].bpp==c->modes[j].bpp))return 0;
    }
    return 1;
}
#endif
