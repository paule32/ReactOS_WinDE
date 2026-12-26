#include <assert.h>
#include "../src/drivers/video/vmware283_cursor.h"
static unsigned regs[32],writes;
static unsigned rd(unsigned p,unsigned r){assert(p==0x1000);return regs[r];}
static void wr(unsigned p,unsigned r,unsigned v){assert(p==0x1000);regs[r]=v;writes++;}
int main(void){vmware267_info m={.size=sizeof(m),.id=0x90000002,.io=0x1000,.enable=1,.caps=0x220,.width=800,.height=600,.fifo=0xe0000000,.fifo_bytes=4096};
regs[0]=m.id;regs[1]=1;regs[2]=800;regs[3]=600;regs[17]=m.caps;regs[18]=m.fifo;regs[19]=m.fifo_bytes;regs[20]=1;
assert(!vmware283_apply(&m,799,599,1,rd,wr));assert(writes==4&&regs[24]==0&&regs[25]==799&&regs[26]==599&&regs[27]==1);
assert(vmware283_apply(&m,800,0,1,rd,wr)==-1&&writes==4);assert(!vmware283_apply(&m,0,0,0,rd,wr)&&regs[27]==0&&writes==5);
regs[17]|=0x8000;assert(vmware283_apply(&m,0,0,1,rd,wr)==-2&&writes==5);return 0;}
