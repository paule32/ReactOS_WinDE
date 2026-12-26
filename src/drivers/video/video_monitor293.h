#ifndef VIDEO_MONITOR293_H
#define VIDEO_MONITOR293_H
#include <stdint.h>
#define VM293_MAX 16u
typedef struct { int32_t x,y; uint32_t width,height,adapter,scanout,flags; } vm293_monitor;
typedef struct { int32_t left,top,right,bottom; } vm293_rect;
/* Logical topology only. No framebuffer ownership is implied. */
static inline int vm293_bounds(const vm293_monitor *m,unsigned n,vm293_rect *out) {
 if(!m||!out||!n||n>VM293_MAX) return -1;
 vm293_rect b={0}; unsigned primary=0;
 for(unsigned i=0;i<n;i++) {
  int64_t r=(int64_t)m[i].x+m[i].width,t=(int64_t)m[i].y+m[i].height;
  if(!m[i].width||!m[i].height||r>INT32_MAX||t>INT32_MAX||m[i].scanout>=16||m[i].flags>1) return -1;
  primary+=m[i].flags;
  if(m[i].flags&&(m[i].x||m[i].y)) return -1;
  for(unsigned j=0;j<i;j++) if(m[i].adapter==m[j].adapter&&m[i].scanout==m[j].scanout) return -1;
  if(!i||m[i].x<b.left)b.left=m[i].x;
  if(!i||m[i].y<b.top)b.top=m[i].y;
  if(!i||r>b.right)b.right=(int32_t)r;
  if(!i||t>b.bottom)b.bottom=(int32_t)t;
 }
 if(primary!=1)return -1;
 *out=b;return 0;
}
static inline int vm293_clip(const vm293_monitor *m,vm293_rect r,vm293_rect *out) {
 if(!m||!out||!m->width||!m->height||r.left>=r.right||r.top>=r.bottom)return -1;
 int64_t right=(int64_t)m->x+m->width,bottom=(int64_t)m->y+m->height;
 if(right>INT32_MAX||bottom>INT32_MAX)return -1;
 if(r.left<m->x)r.left=m->x;
 if(r.top<m->y)r.top=m->y;
 if(r.right>right)r.right=(int32_t)right;
 if(r.bottom>bottom)r.bottom=(int32_t)bottom;
 if(r.left>=r.right||r.top>=r.bottom)return 0;
 *out=r;return 1;
}
#endif
