#ifndef VMWARE283_CURSOR_H
#define VMWARE283_CURSOR_H
#include "vmware282_cursor.h"
/* Legacy register path only. Caller owns device, serializes I/O and has
 * synchronized cursor definition before showing ID zero. */
static inline int vmware283_valid(const vmware267_info *m,unsigned x,unsigned y,unsigned visible) {
 return m && m->size==sizeof(*m) && m->id==0x90000002u && m->enable && (m->caps&0x220u)==0x220u && !(m->caps&0x8000u) && visible<=1 && (!visible || (x<m->width && y<m->height));
}
static inline int vmware283_apply(const vmware267_info *m,unsigned x,unsigned y,unsigned visible,unsigned (*rd)(unsigned,unsigned),void (*wr)(unsigned,unsigned,unsigned)) {
 if(!vmware283_valid(m,x,y,visible)||!rd||!wr) return -1;
 unsigned p=m->io;
 if(rd(p,0)!=m->id || !rd(p,1) || rd(p,20)!=1 || (rd(p,17)&0x8220u)!=0x220u || rd(p,18)!=m->fifo || rd(p,19)!=m->fifo_bytes) return -2;
 if(!visible) { wr(p,27,0); return 0; }
 if(rd(p,2)!=m->width || rd(p,3)!=m->height) return -2;
 wr(p,24,0); wr(p,25,x); wr(p,26,y); wr(p,27,1); return 0;
}
#endif
