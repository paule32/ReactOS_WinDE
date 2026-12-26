#ifndef VIRTGPU290_FRAME_H
#define VIRTGPU290_FRAME_H
#include "virtgpu288_dma.h"
#include "virtgpu289_2d.h"
/* Exclusive serialized owner; all DMA blocks pinned until confirmed reset.
 * One resource per context, ID reserved by caller for entire lifetime. */
typedef struct { unsigned id,width,height,state; } vg290_resource;
static inline int vg290_convert(const unsigned short *src,unsigned srcbytes,unsigned pitch,unsigned *dst,unsigned dstbytes,unsigned w,unsigned h,vg289_rect r) {
 if(!src||!dst||!w||!h||w>0xffffffffu/4/h||pitch<w*2u||(pitch&1)||pitch>srcbytes/h||dstbytes<w*h*4u||!vg289_rect_ok(r,w,h)) return -1;
 for(unsigned y=r.y;y<r.y+r.h;y++) for(unsigned x=r.x;x<r.x+r.w;x++) {
 unsigned p=src[y*(pitch/2)+x],a=(p>>11)&31,b=(p>>5)&63,c=p&31;
 dst[y*w+x]=((a<<3|a>>2)<<16)|((b<<2|b>>4)<<8)|(c<<3|c>>2);
 } return 0;
}
static inline int vg290_execute(vg288_device *d,const virtgpu286_io *notify,unsigned notifybytes,vg288_dma req,vg288_dma resp,const vg289_cmd *cmd,unsigned bytes,unsigned short *completed,unsigned *actual) {
 if(!d||d->state!=1||!cmd||!completed||!actual||bytes<24||bytes>sizeof(*cmd)||!req.cpu||!resp.cpu||req.bytes<bytes||resp.bytes<408||!vg287_range(req.phys,req.bytes,4)||!vg287_range(resp.phys,resp.bytes,4)||vg287_overlap(req.phys,req.bytes,resp.phys,resp.bytes)) return -1;
 for(unsigned i=0;i<2;i++) if(vg287_overlap(req.phys,req.bytes,d->mem[i].phys,d->mem[i].bytes)||vg287_overlap(resp.phys,resp.bytes,d->mem[i].phys,d->mem[i].bytes)) return -1;
 vg288_dma m=d->mem[0];vg287_layout q=d->q[0];
 if(!m.cpu||q.desc!=m.phys||q.avail<m.phys||q.used<m.phys||q.avail-m.phys>=m.bytes||q.used-m.phys>=m.bytes) return -1;
 volatile vg287_desc *desc=m.cpu;volatile unsigned short *avail=(volatile unsigned short *)((unsigned char *)m.cpu+q.avail-m.phys),*used=(volatile unsigned short *)((unsigned char *)m.cpu+q.used-m.phys);
 *actual=0;for(unsigned i=0;i<bytes;i++) ((unsigned char *)req.cpu)[i]=((const unsigned char *)cmd)[i];
 for(unsigned i=0;i<resp.bytes;i++) ((unsigned char *)resp.cpu)[i]=0;
 if(vg287_submit(desc,avail,q.n,req.phys,bytes,resp.phys,resp.bytes,*completed)) return -1;
 if(vg288_notify(d,notify,notifybytes,0)||vg287_wait(used,q.n,*completed,resp.bytes,100000)) {d->state=2;return -4;}
 volatile unsigned *entry=(volatile unsigned *)(used+2)+2*(*completed&(q.n-1));*actual=entry[1];++*completed;
 return vg289_response(resp.cpu,*actual,cmd->w[0]);
}
/* Commit only after validated successful response. Unknown completion requires reset. */
static inline int vg290_commit(vg290_resource *r,unsigned op,int result) {
 if(!r||!r->id||result) return -1;
 switch(op) {
 case VG289_CREATE: if(r->state!=0)return -1;r->state=1;break;
 case VG289_ATTACH: if(r->state!=1)return -1;r->state=2;break;
 case VG289_SCANOUT: if(r->state!=2)return -1;r->state=3;break;
 case VG289_DETACH: if(r->state!=2)return -1;r->state=1;break;
 case VG289_UNREF: if(r->state!=1)return -1;r->state=0;break;
 default:return -1;
 }return 0;
}
static inline int vg290_unscan(vg290_resource *r,int result) {if(!r||r->state!=3||result)return -1;r->state=2;return 0;}
#endif
