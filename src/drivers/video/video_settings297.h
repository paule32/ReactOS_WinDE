#ifndef VIDEO_SETTINGS297_H
#define VIDEO_SETTINGS297_H
#include "video_monitor293.h"
#define VS297_MAGIC 0x37395356u
typedef struct { uint32_t magic,version,count,bpp; vm293_monitor monitors[VM293_MAX]; } vs297_config;
typedef struct { vs297_config active,pending; uint32_t started,timeout,trial; } vs297_session;
static inline int vs297_valid(const vs297_config *c) {
 vm293_rect b;
 if(!c||c->magic!=VS297_MAGIC||c->version!=1||(c->bpp!=16&&c->bpp!=24&&c->bpp!=32)||vm293_bounds(c->monitors,c->count,&b))return 0;
 for(unsigned i=0;i<c->count;i++)if(c->monitors[i].width>4096||c->monitors[i].height>2160)return 0;
 return 1;
}
static inline int vs297_primary(vs297_config *c,unsigned index) {
 if(!vs297_valid(c)||index>=c->count)return -1;
 vs297_config next=*c;
 for(unsigned i=0;i<c->count;i++) {
  int64_t x=(int64_t)c->monitors[i].x-c->monitors[index].x,y=(int64_t)c->monitors[i].y-c->monitors[index].y;
  if(x<INT32_MIN||x>INT32_MAX||y<INT32_MIN||y>INT32_MAX)return -1;
  next.monitors[i].x=(int32_t)x;next.monitors[i].y=(int32_t)y;next.monitors[i].flags=i==index;
 }
 if(!vs297_valid(&next))return -1;
 *c=next;return 0;
}
/* Logical preview only: no hardware programming or persistent writes. */
static inline int vs297_begin(vs297_session *s,const vs297_config *c,uint32_t now,uint32_t timeout) {
 if(!s||s->trial||!vs297_valid(&s->active)||!vs297_valid(c)||!timeout||timeout>6000)return -1;
 s->pending=*c;s->started=now;s->timeout=timeout;s->trial=1;return 0;
}
static inline int vs297_cancel(vs297_session *s) {
 if(!s||!s->trial)return -1;
 s->pending=s->active;s->trial=0;return 0;
}
static inline int vs297_poll(vs297_session *s,uint32_t now) {
 if(!s||!s->trial)return 0;
 if(now-s->started<s->timeout)return 0;
 vs297_cancel(s);return 1;
}
static inline int vs297_confirm(vs297_session *s,uint32_t now) {
 if(!s||!s->trial||vs297_poll(s,now)||!vs297_valid(&s->pending))return -1;
 s->active=s->pending;s->trial=0;return 0;
}
#endif
