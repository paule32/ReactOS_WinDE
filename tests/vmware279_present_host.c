#include <assert.h>
#include "../src/drivers/video/vmware279_present.h"
static unsigned calls,syncs,full,fail;
static int update(volatile unsigned *f,unsigned b,const vmware267_info *m,unsigned x,unsigned y,unsigned w,unsigned h) { (void)f;(void)b;(void)m;(void)x;(void)y;(void)w;(void)h;calls++;if(full){full--;return -2;}return 0; }
static int sync(const vmware267_info *m,unsigned budget){(void)m;assert(budget==100000);syncs++;return fail?-1:0;}
int main(void){unsigned fifo[16]={0};vmware274_binding b={fifo,64,1};vmware267_service s={.size=sizeof(s),.abi=VMWARE267_ABI,.update=update,.sync=sync};vmware267_info m={.size=sizeof(m),.enable=1,.bpp=16,.width=800,.height=600,.pitch=1600,.framebuffer=0xe0000000,.vram=0x200000,.fb_bytes=960000,.fifo_bytes=64};vmware279_rect r[]={{0,0,800,1},{0,599,800,1}};
assert(vmware279_present(&b,&s,&m,0xe0000001,1600,800,600,r,2)==-1 && !calls);r[1].y=600;assert(vmware279_present(&b,&s,&m,m.framebuffer,1600,800,600,r,2)==-1&&!calls);r[1].y=599;full=1;assert(!vmware279_present(&b,&s,&m,m.framebuffer,1600,800,600,r,2)&&calls==3&&syncs==2);fail=1;assert(vmware279_present(&b,&s,&m,m.framebuffer,1600,800,600,r,2)==-4&&b.state==2);assert(vmware279_present(&b,&s,&m,m.framebuffer,1600,800,600,r,2)==-1);return 0;}
