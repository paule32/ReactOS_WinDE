#include <assert.h>
#include "../src/drivers/video/virtgpu286_mmio.h"
typedef struct {unsigned status,offer,sel,features[2],reject,stuck;} mock;
static unsigned rd(void *p,unsigned o,unsigned w){mock *m=p;(void)w;return o==20?m->status:o==4?m->offer:0;}
static void wr(void *p,unsigned o,unsigned w,unsigned v){mock *m=p;(void)w;if(o==20){if(!v&&m->stuck)return;m->status=(v==11&&m->reject)?3:v;}else if(o==8)m->sel=v;else if(o==12)m->features[m->sel]=v;}
int main(void){mock m={0};virtgpu286_io io={&m,rd,wr};unsigned a;virtgpu285_region r={2,32,56,0};assert(!virtgpu286_region(&r,0x1000,4096,&a)&&a==0x1020);assert(virtgpu286_region(&r,0x1000,64,&a));m.offer=1;assert(!virtgpu286_negotiate(&io,10)&&m.status==11&&m.features[0]==0&&m.features[1]==1);m.reject=1;assert(virtgpu286_negotiate(&io,10)==-3&&(m.status&128));m.stuck=1;assert(virtgpu286_negotiate(&io,10)==-2);m.stuck=0;m.offer=0;assert(virtgpu286_negotiate(&io,10)==-3);return 0;}
