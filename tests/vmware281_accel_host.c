#include <assert.h>
#include "../src/drivers/video/vmware281_accel.h"
static unsigned calls,fail;
static int syncfn(const vmware267_info *m,unsigned n){(void)m;assert(n==100000);return fail?-1:0;}
static int fillfn(volatile unsigned *f,unsigned b,const vmware267_info *m,unsigned c,unsigned x,unsigned y,unsigned w,unsigned h){(void)f;(void)b;(void)m;(void)c;(void)x;(void)y;(void)w;(void)h;calls++;return 0;}
static int copyfn(volatile unsigned *f,unsigned b,const vmware267_info *m,unsigned sx,unsigned sy,unsigned x,unsigned y,unsigned w,unsigned h){(void)sx;(void)sy;return fillfn(f,b,m,0,x,y,w,h);}
int main(void){unsigned fifo[16];vmware274_binding b={fifo,64,1};vmware267_service s={.size=sizeof(s),.abi=VMWARE267_ABI,.fill=fillfn,.copy=copyfn,.sync=syncfn};vmware267_info m={.size=sizeof(m),.enable=1,.bpp=16,.width=800,.height=600,.fifo_bytes=64};
#define RUN(op,sx,x) vmware281_accel(&b,&s,&m,op,0,sx,0,x,0,20,20)
assert(RUN(2,0,0)==-1&&!calls);m.caps=3;assert(RUN(3,790,0)==-1&&!calls);assert(RUN(2,0,790)==-1&&!calls);assert(!RUN(2,0,0)&&calls==1);assert(!RUN(3,0,10)&&calls==2);fail=1;assert(RUN(2,0,0)==-4&&b.state==2&&calls==2);return 0;}
