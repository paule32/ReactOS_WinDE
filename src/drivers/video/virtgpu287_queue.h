#ifndef VIRTGPU287_QUEUE_H
#define VIRTGPU287_QUEUE_H
#include "virtgpu286_mmio.h"
/* Caller owns device and pinned, zeroed, nonoverlapping DMA regions.
 * Single outstanding two-descriptor request per queue; no EVENT_IDX. */
typedef struct { unsigned lo,hi,len; unsigned short flags,next; } vg287_desc;
typedef struct { unsigned desc,avail,used,n,notify; } vg287_layout;
static inline int vg287_range(unsigned a,unsigned n,unsigned align) {return a && !(a&(align-1)) && n && a<=0xffffffffu-n;}
static inline int vg287_overlap(unsigned a,unsigned n,unsigned b,unsigned m) {return a<b+m && b<a+n;}
static inline int vg287_setup(const virtgpu286_io *io, unsigned index, vg287_layout *q,unsigned multiplier,unsigned notify_bytes) {
 unsigned d,a,u,off;
 if(!io||!io->read||!io->write||!q||index>1||q->n<2||virtgpu285_queue(q->n,&d,&a,&u)||!vg287_range(q->desc,d,16)||!vg287_range(q->avail,a,2)||!vg287_range(q->used,u,4)||vg287_overlap(q->desc,d,q->avail,a)||vg287_overlap(q->desc,d,q->used,u)||vg287_overlap(q->avail,a,q->used,u)) return -1;
 if(io->read(io->ctx,20,1)!=11||io->read(io->ctx,18,2)<=index) return -2;
 io->write(io->ctx,22,2,index);
 if(io->read(io->ctx,28,2)||io->read(io->ctx,24,2)<q->n) return -2;
 off=io->read(io->ctx,30,2);
 if(multiplier && off>0xffffffffu/multiplier) return -1;
 off*=multiplier;if((off&1)||notify_bytes<2||off>notify_bytes-2) return -1;
 io->write(io->ctx,24,2,q->n);io->write(io->ctx,26,2,65535);
 io->write(io->ctx,32,4,q->desc);io->write(io->ctx,36,4,0);
 io->write(io->ctx,40,4,q->avail);io->write(io->ctx,44,4,0);
 io->write(io->ctx,48,4,q->used);io->write(io->ctx,52,4,0);
 __sync_synchronize();io->write(io->ctx,28,2,1);
 if(io->read(io->ctx,28,2)!=1) return -3;
 q->notify=off;return 0;
}
/* Caller must reset device successfully before releasing DMA after errors. */
static inline int vg287_submit(volatile vg287_desc *d,volatile unsigned short *a,unsigned n,unsigned req,unsigned reqbytes,unsigned resp,unsigned respbytes,unsigned short completed) {
 if(!d||!a||n<2||n>32768||(n&(n-1))||!vg287_range(req,reqbytes,1)||!vg287_range(resp,respbytes,1)||vg287_overlap(req,reqbytes,resp,respbytes)||a[1]!=completed) return -1;
 d[0]=(vg287_desc){req,0,reqbytes,1,1};d[1]=(vg287_desc){resp,0,respbytes,2,0};
 a[2+(completed&(n-1))]=0;__sync_synchronize();a[1]=(unsigned short)(completed+1);__sync_synchronize();return 0;
}
static inline int vg287_wait(volatile unsigned short *used,unsigned n,unsigned short completed,unsigned maxbytes,unsigned budget) {
 if(!used||n<2||n>32768||(n&(n-1))||!budget||budget>100000u) return -1;
 while(budget--) {unsigned short idx=used[1];if(idx==completed) continue; if(idx!=(unsigned short)(completed+1)) return -3;__sync_synchronize();volatile unsigned *entry=(volatile unsigned *)(used+2)+2*(completed&(n-1));return entry[0]==0&&entry[1]<=maxbytes?0:-3;}return -2;
}
#endif
