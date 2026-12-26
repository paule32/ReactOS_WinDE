#ifndef VMWARE276_STOP_H
#define VMWARE276_STOP_H
#include "vmware274_activate.h"
/* Caller stops all producers and retains exclusive ownership and broker ref. */
static inline int vmware276_stop(vmware274_binding *b,const vmware274_mapping *o,const vmware267_service *s,const vmware267_info *m) {
 if(!b||b->state!=1||!b->fifo||!o||!o->unmap||!s||s->size!=sizeof(*s)||s->abi!=VMWARE267_ABI||!s->disable_fifo||!m||m->size!=sizeof(*m)) return -1;
 b->state=2;
 if(s->disable_fifo(m,100000u)||o->unmap()) return -4;
 b->fifo=0; b->bytes=0; b->state=0; return 0;
}
#endif
