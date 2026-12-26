#ifndef VMWARE279_PRESENT_H
#define VMWARE279_PRESENT_H
#include "vmware274_activate.h"
typedef struct { unsigned x,y,w,h; } vmware279_rect;
/* Caller serializes FIFO and mode changes, verifies live framebuffer mapping,
 * and completes CPU framebuffer writes before notifying the device. */
static inline int vmware279_present(vmware274_binding *b,const vmware267_service *s,
 const vmware267_info *m,unsigned physical,unsigned pitch,unsigned width,unsigned height,
 const vmware279_rect *r,unsigned count) {
 if(!b||b->state!=1||!b->fifo||!s||s->size!=sizeof(*s)||s->abi!=VMWARE267_ABI||!s->update||!s->sync||!m||m->size!=sizeof(*m)||!m->enable||m->bpp!=16||!width||!height||width>0x7fffffffu||width!=m->width||height!=m->height||pitch!=m->pitch||pitch<width*2||m->fb_offset>m->vram||m->framebuffer>0xffffffffu-m->fb_offset||physical!=m->framebuffer+m->fb_offset||height>(m->vram-m->fb_offset)/pitch||height>m->fb_bytes/pitch||b->bytes!=m->fifo_bytes||!r||!count||count>256) return -1;
 for(unsigned i=0;i<count;i++) if(!r[i].w||!r[i].h||r[i].x>=width||r[i].y>=height||r[i].w>width-r[i].x||r[i].h>height-r[i].y) return -1;
 __asm__ volatile("":::"memory");
 for(unsigned i=0;i<count;i++) {
  int rc=s->update(b->fifo,b->bytes,m,r[i].x,r[i].y,r[i].w,r[i].h);
  if(rc==-2) { if(s->sync(m,100000u)) goto quarantine; rc=s->update(b->fifo,b->bytes,m,r[i].x,r[i].y,r[i].w,r[i].h); }
  if(rc) goto quarantine;
 }
 if(s->sync(m,100000u)) goto quarantine;
 return 0;
quarantine: b->state=2; return -4;
}
#endif
