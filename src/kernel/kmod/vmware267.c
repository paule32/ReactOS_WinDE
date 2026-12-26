#include "loader_api.h"
#include "../../drivers/video/vmware267.h"
static unsigned in(unsigned p) { unsigned v; __asm__ volatile("inl %1,%0":"=a"(v):"d"((unsigned short)p)); return v; }
static void out(unsigned p,unsigned v) { __asm__ volatile("outl %0,%1"::"a"(v),"d"((unsigned short)p)); }
static unsigned rd(unsigned p,unsigned r) { out(p,r); return in(p+1); }
static int probe(unsigned ids,unsigned bar,vmware267_info *m) {
 if(ids!=0x040515adu || !(bar&1) || (bar&~3u)>0xfff0u || !(bar&~3u) || !m || m->size!=sizeof(*m)) return -1;
 unsigned p=bar&~3u,f; __asm__ volatile("pushfl; popl %0; cli":"=r"(f)::"memory");
 unsigned old=in(p),id=rd(p,0); int rc=-2;
 if(id==0x90000002u) {
  m->id=id; m->io=p; m->enable=rd(p,1); m->width=rd(p,2); m->height=rd(p,3); m->bpp=rd(p,7); m->pitch=rd(p,12);
  m->framebuffer=rd(p,13); m->fb_offset=rd(p,14); m->vram=rd(p,15); m->fb_bytes=rd(p,16); m->caps=rd(p,17); m->fifo=rd(p,18); m->fifo_bytes=rd(p,19);
  if(m->framebuffer && m->vram && m->fifo && m->fifo_bytes>=16 && m->vram<=0xffffffffu-m->framebuffer && m->fifo_bytes<=0xffffffffu-m->fifo) rc=0;
 }
 out(p,old); __asm__ volatile("pushl %0; popfl"::"r"(f):"memory","cc"); return rc;
}
#include "../../drivers/video/vmware268_fifo.h"
static int rect(const vmware267_info *m,unsigned x,unsigned y,unsigned w,unsigned h) {
 return m && m->size==sizeof(*m) && m->id==0x90000002u && m->enable && w && h && x<m->width && y<m->height && w<=m->width-x && h<=m->height-y;
}
static int update(volatile unsigned *f,unsigned b,const vmware267_info *m,unsigned x,unsigned y,unsigned w,unsigned h) {
 if(!rect(m,x,y,w,h)||b>m->fifo_bytes) return -1;
 unsigned c[]={1,x,y,w,h}; return vmware268_submit(f,b,c,5);
}
static int fill(volatile unsigned *f,unsigned b,const vmware267_info *m,unsigned color,unsigned x,unsigned y,unsigned w,unsigned h) {
 if(!rect(m,x,y,w,h)||b>m->fifo_bytes||!(m->caps&1u)) return -1;
 unsigned c[]={2,color,x,y,w,h}; return vmware268_submit(f,b,c,6);
}
static int copy(volatile unsigned *f,unsigned b,const vmware267_info *m,unsigned sx,unsigned sy,unsigned dx,unsigned dy,unsigned w,unsigned h) {
 if(!rect(m,sx,sy,w,h)||!rect(m,dx,dy,w,h)||b>m->fifo_bytes||!(m->caps&2u)) return -1;
 unsigned c[]={3,sx,sy,dx,dy,w,h}; return vmware268_submit(f,b,c,7);
}
#include "../../drivers/video/vmware269_fifo.h"
static int valid_device(const vmware267_info *m) {
 return m && m->size==sizeof(*m) && m->id==0x90000002u && m->io && m->io<=0xfff0u && !(m->io&3u);
}
/* Caller serializes access, owns the device and supplies uncached mapping.
 * Do not reset a configured FIFO or negotiate extended FIFO here. */
static int initialize_fifo(volatile unsigned *fifo,unsigned bytes,const vmware267_info *m) {
 if(!valid_device(m)||!fifo||bytes!=m->fifo_bytes||bytes<64||(bytes&3u)) return -1;
 unsigned p=m->io,f; __asm__ volatile("pushfl; popl %0; cli":"=r"(f)::"memory");
 unsigned old=in(p); int rc=-2;
 if(rd(p,0)==m->id && rd(p,1) && !(rd(p,17)&0x8000u) && rd(p,18)==m->fifo && rd(p,19)==bytes && !rd(p,20) && !rd(p,22)) {
  if(!vmware269_prepare(fifo,bytes)) { out(p,20); out(p+1,1); rc=rd(p,20)==1?0:-3; }
 }
 out(p,old); __asm__ volatile("pushl %0; popfl"::"r"(f):"memory","cc"); return rc;
}
/* Poll budget, not wall-clock timeout. No unbounded busy loop. */
static int sync(const vmware267_info *m,unsigned budget) {
 if(!valid_device(m)||!budget||budget>100000u) return -1;
 unsigned p=m->io,f; __asm__ volatile("pushfl; popl %0; cli":"=r"(f)::"memory");
 unsigned old=in(p); int rc=-2;
 if(rd(p,0)==m->id && rd(p,20)==1) {
  out(p,21); out(p+1,1); rc=-3;
  while(budget--) { if(!rd(p,22)) { rc=0; break; } }
 }
 out(p,old); __asm__ volatile("pushl %0; popfl"::"r"(f):"memory","cc"); return rc;
}
/* Only for a FIFO initialized and exclusively owned by this driver. */
static int disable_fifo(const vmware267_info *m,unsigned budget) {
 if(!valid_device(m)||!budget||budget>100000u) return -1;
 unsigned p=m->io,f; __asm__ volatile("pushfl; popl %0; cli":"=r"(f)::"memory");
 unsigned old=in(p); int rc=-2;
 if(rd(p,0)==m->id && rd(p,18)==m->fifo && rd(p,19)==m->fifo_bytes && rd(p,20)==1) {
  out(p,21); out(p+1,1); rc=-3;
  while(budget--) { if(!rd(p,22)) { out(p,20); out(p+1,0); if(!rd(p,20)&&!rd(p,22)) rc=0; break; } }
 }
 out(p,old); __asm__ volatile("pushl %0; popfl"::"r"(f):"memory","cc"); return rc;
}
#include "../../drivers/video/vmware282_cursor.h"
#include "../../drivers/video/vmware283_cursor.h"
static void wr(unsigned p,unsigned r,unsigned v) { out(p,r); out(p+1,v); }
static int cursor_position(const vmware267_info *m,unsigned x,unsigned y,unsigned visible) {
 if(!valid_device(m)||!vmware283_valid(m,x,y,visible)) return -1;
 unsigned p=m->io,f; __asm__ volatile("pushfl; popl %0; cli":"=r"(f)::"memory");
 unsigned old=in(p); int rc=vmware283_apply(m,x,y,visible,rd,wr);
 out(p,old); __asm__ volatile("pushl %0; popfl"::"r"(f):"memory","cc"); return rc;
}
static const vmware267_service service={sizeof(service),VMWARE267_ABI,probe,update,fill,copy,initialize_fifo,sync,disable_fifo,vmware282_define,cursor_position};
static const kmod_kernel_api91 *kernel; static unsigned self;
int KmodInitialize(const kmod_kernel_api91 *api,unsigned handle) {
 if(!api||api->size<sizeof(*api)||api->abi!=KMOD_KERNEL_ABI91||!api->publish||!api->withdraw||kernel) return -1;
 if(api->publish(api->ctx,handle,VMWARE267_SERVICE,&service)) return -1;
 kernel=api; self=handle; return 0;
}
int KmodShutdown(void) { if(!kernel||kernel->withdraw(kernel->ctx,self,VMWARE267_SERVICE)) return -1; kernel=0; return 0; }
