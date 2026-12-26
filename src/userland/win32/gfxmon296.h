#ifndef GFXMON296_H
#define GFXMON296_H
#include "../../drivers/video/video_stats292.h"
/* Bounded integer rates avoid freestanding 64-bit division helpers. */
static inline int gfx296_rate(const uint32_t *a,const uint32_t *b,unsigned dt,unsigned *out) {
 unsigned lo=b[0]-a[0],hi=b[1]-a[1]-(b[0]<a[0]);
 if(!dt||hi||lo>42949672u)return -1;
 *out=lo*100u/dt;return 0;
}
#endif
