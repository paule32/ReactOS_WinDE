#include <assert.h>
#include "../src/drivers/video/virtgpu287_queue.h"
int main(void) {
 unsigned regs[16]={0};virtgpu286_io io={regs,virtgpu286_read,virtgpu286_write};
 virtgpu286_write(regs,20,1,11);virtgpu286_write(regs,18,2,2);virtgpu286_write(regs,24,2,8);virtgpu286_write(regs,30,2,3);
 vg287_layout q={0x1000,0x2000,0x3000,8,0};assert(!vg287_setup(&io,0,&q,4,64));assert(q.notify==12);assert(virtgpu286_read(regs,30,2)==3);assert(vg287_setup(&io,0,&q,4,64)==-2);
 vg287_desc d[8]={0};unsigned short a[10]={0};unsigned used[17]={0};assert(!vg287_submit(d,a,8,0x4000,24,0x5000,32,0));assert(a[1]==1&&d[1].flags==2);assert(vg287_submit(d,a,8,0x4000,24,0x5000,32,0)==-1);assert(vg287_wait((volatile unsigned short *)used,8,0,32,1)==-2);used[0]=1u<<16;used[2]=24;assert(!vg287_wait((volatile unsigned short *)used,8,0,32,1));used[1]=1;assert(vg287_wait((volatile unsigned short *)used,8,0,32,1)==-3);return 0;
}
