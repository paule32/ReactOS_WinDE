#ifndef REDE_DISPLAY350_H
#define REDE_DISPLAY350_H
#include "../../drivers/video/video_settings297.h"
/* The settings are a preference, not the current hardware mode. The
 * compositor still requires the boot BIOS mode. */
#define DISPLAY350_BYTES 464u
_Static_assert(sizeof(vs297_config)==DISPLAY350_BYTES,"graphics config ABI");
static inline vs297_config display350_default(void) {
    vs297_config c={0};
    c.magic=VS297_MAGIC;c.version=1;c.count=1;c.bpp=16;
    c.monitors[0]=(vm293_monitor){0,0,800,600,~0u,0,1};
    return c;
}
static inline int display350_move(vs297_config *c,unsigned i,int dx,int dy) {
    if(!vs297_valid(c)||i>=c->count||c->monitors[i].flags)return -1;
    int64_t x=(int64_t)c->monitors[i].x+dx,y=(int64_t)c->monitors[i].y+dy;
    if(x<INT32_MIN||x>INT32_MAX||y<INT32_MIN||y>INT32_MAX)return -1;
    vs297_config t=*c;t.monitors[i].x=(int32_t)x;t.monitors[i].y=(int32_t)y;
    if(!vs297_valid(&t))return -1;
    *c=t;return 0;
}
static const unsigned display355_modes[][2] = {
    {640,480},{800,600},{1024,768},{1280,720},{1280,1024},
    {1600,900},{1920,1080},{2560,1440},{3840,2160}
};
enum { D355_MODE_COUNT = sizeof display355_modes / sizeof display355_modes[0] };

static inline unsigned display355_mode_index(const vm293_monitor *m)
{
    for (unsigned j=0; j<D355_MODE_COUNT; ++j)
        if (m->width==display355_modes[j][0] && m->height==display355_modes[j][1])
            return j;
    return D355_MODE_COUNT;
}

static inline int display355_set_mode(vs297_config *c,unsigned i,unsigned mode)
{
    if (!vs297_valid(c) || i>=c->count || mode>=D355_MODE_COUNT) return -1;
    vs297_config t=*c;
    t.monitors[i].width=display355_modes[mode][0];
    t.monitors[i].height=display355_modes[mode][1];
    if (!vs297_valid(&t)) return -1;
    *c=t;
    return 0;
}

static inline int display350_resolution(vs297_config *c,unsigned i)
{
    if (!vs297_valid(c) || i>=c->count) return -1;
    unsigned j=display355_mode_index(&c->monitors[i]);
    return display355_set_mode(c,i,j>=D355_MODE_COUNT?0:(j+1)%D355_MODE_COUNT);
}
#endif
