#ifndef VIRTGPU298_SCANOUT_H
#define VIRTGPU298_SCANOUT_H
#include "virtgpu290_frame.h"
#include "video_monitor293.h"
/* One exclusive device context, zero initialized. IDs 1..16 reserved for
 * this context; no other resource producer may share these IDs. */
typedef struct { vg289_rect rect; unsigned enabled,flags; } vg298_display;
typedef struct { vg290_resource resource; vg288_dma backing; } vg298_slot;
typedef struct { vg298_slot slots[16]; } vg298_context;
static inline int vg298_displays(const unsigned *response,unsigned used,vg298_display out[16]) {
 if(!out||vg289_response(response,used,VG289_DISPLAY))return -1;
 vg298_display tmp[16];
 for(unsigned i=0;i<16;i++) {
  const unsigned *p=response+6+6*i;
  tmp[i]=(vg298_display){{p[0],p[1],p[2],p[3]},p[4],p[5]};
  if(p[4]>1||(p[4]&&(!p[2]||!p[3]||p[2]>0xffffffffu/4/p[3])))return -1;
 }
 for(unsigned i=0;i<16;i++)out[i]=tmp[i];
 return 0;
}
static inline int vg298_reserve(vg298_context *c,unsigned scan,const vg298_display *display,const vg288_ops *ops) {
 if(!c||scan>=16||!display||display->enabled!=1||!ops||!ops->alloc||!ops->release||c->slots[scan].resource.id)return -1;
 unsigned w=display->rect.w,h=display->rect.h;
 if(!w||!h||w>4096||h>2160)return -1;
 unsigned bytes=(w*h*4+4095)&~4095u; vg288_dma m={0};
 if(ops->alloc(ops->ctx,bytes,&m))return -2;
 if(!m.cpu||m.bytes<bytes||!vg287_range(m.phys,m.bytes,4096)||((__UINTPTR_TYPE__)m.cpu&4095))goto fail;
 for(unsigned i=0;i<16;i++)if(c->slots[i].resource.id&&vg287_overlap(m.phys,m.bytes,c->slots[i].backing.phys,c->slots[i].backing.bytes))goto fail;
 for(unsigned i=0;i<bytes;i++)((unsigned char*)m.cpu)[i]=0;
 c->slots[scan]=(vg298_slot){{scan+1,w,h,0},m};return 0;
fail: ops->release(ops->ctx,&m);return -2;
}
/* Caller must confirm successful UNREF (or device reset) and no pending DMA. */
static inline int vg298_release(vg298_context *c,unsigned scan,const vg288_ops *ops,unsigned confirmed) {
 if(!c||scan>=16||!ops||!ops->release||confirmed!=1||!c->slots[scan].resource.id||c->slots[scan].resource.state)return -1;
 ops->release(ops->ctx,&c->slots[scan].backing);c->slots[scan]=(vg298_slot){0};return 0;
}
static inline int vg298_dirty(const vg298_context *c,unsigned adapter,const vm293_monitor *m,vm293_rect dirty,vg289_rect *local) {
 if(!c||!m||!local||m->adapter!=adapter||m->scanout>=16)return -1;
 const vg290_resource *r=&c->slots[m->scanout].resource;
 if(!r->id||r->width!=m->width||r->height!=m->height)return -1;
 vm293_rect clip;int rc=vm293_clip(m,dirty,&clip);if(rc!=1)return rc;
 *local=(vg289_rect){(unsigned)((int64_t)clip.left-m->x),(unsigned)((int64_t)clip.top-m->y),(unsigned)((int64_t)clip.right-clip.left),(unsigned)((int64_t)clip.bottom-clip.top)};return 1;
}
#endif
