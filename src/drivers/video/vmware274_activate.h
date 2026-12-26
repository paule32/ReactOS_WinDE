#ifndef VMWARE274_ACTIVATE_H
#define VMWARE274_ACTIVATE_H
#include "vmware267.h"
#include "vmware271_bar.h"
/* Kernel-owned transaction. Caller holds broker reference and exclusive device
 * ownership, has obtained BAR mask offline, and serializes all operations.
 * Mapping callbacks must enforce physical ownership and uncached alias checks. */
typedef struct {
 volatile unsigned *fifo;
 unsigned bytes, state;
} vmware274_binding;
typedef struct {
 volatile unsigned *(*map)(unsigned physical,unsigned bytes);
 int (*unmap)(void);
} vmware274_mapping;
/* state 0 idle, 1 active, 2 quarantined (do not unmap or unload). */
static inline int vmware274_activate(vmware274_binding *b,const vmware274_mapping *ops,
 const vmware267_service *s,const vmware267_info *m,unsigned bar,unsigned mask) {
 if(!b||b->state||b->fifo||!ops||!ops->map||!ops->unmap||!s||s->size!=sizeof(*s)||s->abi!=VMWARE267_ABI||!s->initialize_fifo||!s->sync||!m||m->size!=sizeof(*m)||m->id!=0x90000002u||!m->enable||(m->caps&0x8000u)||vmware271_bar(bar,mask,m->fifo,m->fifo_bytes)) return -1;
 b->fifo=ops->map(m->fifo,m->fifo_bytes);
 if(!b->fifo) return -2;
 b->bytes=m->fifo_bytes;
 b->state=2;
 int rc=s->initialize_fifo(b->fifo,b->bytes,m);
 /* -1/-2 are guaranteed pre-write failures by ABI 4. */
 if(rc==-1||rc==-2) {
  if(ops->unmap()) return -4;
  b->fifo=0; b->bytes=0; b->state=0; return -3;
 }
 if(rc||s->sync(m,100000u)) return -4;
 b->state=1; return 0;
}
#endif
