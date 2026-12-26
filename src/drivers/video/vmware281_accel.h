#ifndef VMWARE281_ACCEL_H
#define VMWARE281_ACCEL_H
#include "vmware279_present.h"
/* Optional acceleration of an already committed software operation.
 * Caller owns FIFO, verifies live mode, and supplies matching CPU buffers.
 * Copy is only safe before CPU scanout writes, while source is unchanged.
 * On any error caller must repaint from authoritative backbuffer. */
static inline int vmware281_accel(vmware274_binding *b,const vmware267_service *s,
 const vmware267_info *m,unsigned op,unsigned color,unsigned sx,unsigned sy,
 unsigned x,unsigned y,unsigned w,unsigned h) {
 if(!b||b->state!=1||!b->fifo||!s||s->size!=sizeof(*s)||s->abi!=VMWARE267_ABI||!s->sync||!m||m->size!=sizeof(*m)||!m->enable||m->bpp!=16||b->bytes!=m->fifo_bytes||!w||!h||x>=m->width||y>=m->height||w>m->width-x||h>m->height-y) return -1;
 if(op==2) { if(!(m->caps&1u)||!s->fill||color>65535u) return -1; }
 else if(op==3) { if(!(m->caps&2u)||!s->copy||sx>=m->width||sy>=m->height||w>m->width-sx||h>m->height-sy) return -1; }
 else return -1;
 if(s->sync(m,100000u)) goto fail;
 int rc=op==2?s->fill(b->fifo,b->bytes,m,color,x,y,w,h):s->copy(b->fifo,b->bytes,m,sx,sy,x,y,w,h);
 if(rc||s->sync(m,100000u)) goto fail;
 return 0;
fail: b->state=2; return -4;
}
#endif
