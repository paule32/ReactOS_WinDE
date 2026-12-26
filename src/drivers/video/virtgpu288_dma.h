#ifndef VIRTGPU288_DMA_H
#define VIRTGPU288_DMA_H
#include "virtgpu287_queue.h"
/* Allocator contract: pinned, contiguous, coherent DMA below 4 GiB;
 * exclusive device ownership and serialized calls required. */
typedef struct { void *cpu; unsigned phys,bytes; } vg288_dma;
typedef struct { void *ctx; int (*alloc)(void *,unsigned,vg288_dma *); void (*release)(void *,vg288_dma *); } vg288_ops;
typedef struct { vg288_dma mem[2]; vg287_layout q[2]; unsigned state; } vg288_device;
/* state: 0 idle, 1 active, 2 quarantined/initializing. */
static inline int vg288_stop(vg288_device *d,const vg288_ops *ops,const virtgpu286_io *io) {
 if(!d||!ops||!ops->release||!d->state) return -1;
 d->state=2;
 if(virtgpu286_reset(io,100000)) return -4;
 for(unsigned i=0;i<2;i++) {if(d->mem[i].cpu) ops->release(ops->ctx,&d->mem[i]);d->mem[i]=(vg288_dma){0};d->q[i]=(vg287_layout){0};}
 d->state=0;return 0;
}
static inline int vg288_start(vg288_device *d,const vg288_ops *ops,const virtgpu286_io *io,unsigned n,unsigned multiplier,unsigned notify_bytes) {
 unsigned ds,as,us;
 if(!d||d->state||!ops||!ops->alloc||!ops->release||!io||!io->read||!io->write||n<2||virtgpu285_queue(n,&ds,&as,&us)||io->read(io->ctx,20,1)!=11) return -1;
 unsigned uoff=(ds+as+3)&~3u,bytes=(uoff+us+4095)&~4095u;
 d->state=2;
 for(unsigned i=0;i<2;i++) {
  vg288_dma *m=&d->mem[i];
  if(ops->alloc(ops->ctx,bytes,m)||!m->cpu||m->bytes<bytes||!vg287_range(m->phys,m->bytes,4096)||((__UINTPTR_TYPE__)m->cpu&4095)) goto fail;
  if(i&&vg287_overlap(m->phys,m->bytes,d->mem[0].phys,d->mem[0].bytes)) goto fail;
  for(unsigned j=0;j<bytes;j++) ((volatile unsigned char *)m->cpu)[j]=0;
  d->q[i]=(vg287_layout){m->phys,m->phys+ds,m->phys+uoff,n,0};
 }
 for(unsigned i=0;i<2;i++) if(vg287_setup(io,i,&d->q[i],multiplier,notify_bytes)) goto fail;
 __sync_synchronize();io->write(io->ctx,20,1,15);
 if(io->read(io->ctx,20,1)!=15) goto fail;
 d->state=1;return 0;
fail: return vg288_stop(d,ops,io)?-4:-3;
}
static inline int vg288_notify(const vg288_device *d,const virtgpu286_io *notify,unsigned bytes,unsigned index) {
 if(!d||d->state!=1||!notify||!notify->write||index>1||bytes<2||d->q[index].notify>bytes-2||(d->q[index].notify&1)) return -1;
 __sync_synchronize();notify->write(notify->ctx,d->q[index].notify,2,index);return 0;
}
#endif
