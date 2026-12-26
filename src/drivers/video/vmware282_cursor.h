#ifndef VMWARE282_CURSOR_H
#define VMWARE282_CURSOR_H
#include "vmware267.h"
#include "vmware268_fifo.h"
/* Legacy SVGA alpha cursor command. Caller owns and serializes FIFO.
 * ARGB pixels, alpha in high byte. Fixed cursor ID zero. */
#define VMWARE282_ALPHA 0x200u
#define VMWARE282_CURSOR 0x20u
#define VMWARE282_MAX 32u
static inline int vmware282_define(volatile unsigned *f,unsigned bytes,const vmware267_info *m,unsigned w,unsigned h,unsigned hx,unsigned hy,const unsigned *argb,unsigned count) {
 if(!m||m->size!=sizeof(*m)||m->id!=0x90000002u||!m->enable||!(m->caps&VMWARE282_ALPHA)||!(m->caps&VMWARE282_CURSOR)||bytes!=m->fifo_bytes||!argb||!w||!h||w>VMWARE282_MAX||h>VMWARE282_MAX||hx>=w||hy>=h||count!=w*h) return -1;
 unsigned cmd[6+VMWARE282_MAX*VMWARE282_MAX];
 cmd[0]=22;cmd[1]=0;cmd[2]=hx;cmd[3]=hy;cmd[4]=w;cmd[5]=h;
 for(unsigned i=0;i<count;i++) cmd[6+i]=argb[i];
 return vmware268_submit(f,bytes,cmd,6+count);
}
#endif
