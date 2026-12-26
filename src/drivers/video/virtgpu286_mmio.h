#ifndef VIRTGPU286_MMIO_H
#define VIRTGPU286_MMIO_H
#include "virtgpu285.h"
/* Caller owns a quiesced PCI device and has validated/mapped its BARs. */
static inline int virtgpu286_region(const virtgpu285_region *r,unsigned base,unsigned bytes,unsigned *physical) {
 if(!r||!physical||!base||!bytes||!r->length||r->bar>5||base>0xffffffffu-bytes||r->offset>bytes||r->length>bytes-r->offset) return -1;
 *physical=base+r->offset;return 0;
}
typedef struct { void *ctx; unsigned (*read)(void *,unsigned,unsigned); void (*write)(void *,unsigned,unsigned,unsigned); } virtgpu286_io;
/* Common configuration offsets; width is in bytes. No DRIVER_OK before queues. */
static inline int virtgpu286_reset(const virtgpu286_io *io,unsigned budget) {
 if(!io||!io->read||!io->write||!budget||budget>100000u) return -1;
 io->write(io->ctx,20,1,0);
 while(budget--) if(io->read(io->ctx,20,1)==0) return 0;
 return -2;
}
static inline int virtgpu286_negotiate(const virtgpu286_io *io,unsigned budget) {
 unsigned lo,hi;
 int rc=virtgpu286_reset(io,budget);if(rc) return rc;
 io->write(io->ctx,20,1,1);io->write(io->ctx,20,1,3);
 io->write(io->ctx,0,4,1);
 if(virtgpu285_features(io->read(io->ctx,4,4),&lo,&hi)) goto fail;
 io->write(io->ctx,8,4,0);io->write(io->ctx,12,4,lo);
 io->write(io->ctx,8,4,1);io->write(io->ctx,12,4,hi);
 io->write(io->ctx,20,1,11);
 if(io->read(io->ctx,20,1)!=11) goto fail;
 return 0;
fail:
 io->write(io->ctx,20,1,io->read(io->ctx,20,1)|128u);return -3;
}
/* Native x86 MMIO adapter; caller supplies aligned, uncached common config. */
static inline unsigned virtgpu286_read(void *ctx,unsigned off,unsigned width) {
 volatile unsigned char *p=(volatile unsigned char *)ctx+off;
 return width==1?*p:width==2?*(volatile unsigned short *)p:*(volatile unsigned *)p;
}
static inline void virtgpu286_write(void *ctx,unsigned off,unsigned width,unsigned value) {
 volatile unsigned char *p=(volatile unsigned char *)ctx+off;
 if(width==1)*p=(unsigned char)value;else if(width==2)*(volatile unsigned short *)p=(unsigned short)value;else *(volatile unsigned *)p=value;
}
#endif
