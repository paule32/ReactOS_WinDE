#include <assert.h>
#include "../src/drivers/video/virtgpu288_dma.h"
static _Alignas(4096) unsigned char mem[2][4096];
static unsigned allocated,freed,selected,status=11,enabled[2],notified,stuck;
static int alloc(void *c,unsigned n,vg288_dma *m){(void)c;assert(n==4096);unsigned i=allocated++%2;*m=(vg288_dma){mem[i],0x1000+i*4096,n};return 0;}
static void release(void *c,vg288_dma *m){(void)c;(void)m;freed++;}
static unsigned rd(void *c,unsigned o,unsigned w){(void)c;(void)w;switch(o){case 20:return status;case 18:return 2;case 24:return 8;case 28:return enabled[selected];case 30:return selected;default:return 0;}}
static void wr(void *c,unsigned o,unsigned w,unsigned v){(void)c;(void)w;if(o==20){if(v||!stuck)status=v;if(!status)enabled[0]=enabled[1]=0;}if(o==22)selected=v;if(o==28)enabled[selected]=v;}
static void kick(void *c,unsigned o,unsigned w,unsigned v){(void)c;assert(o==4&&w==2&&v==1);notified++;}
int main(void){vg288_device d={0};vg288_ops ops={0,alloc,release};virtgpu286_io io={0,rd,wr},notify={0,0,kick};assert(!vg288_start(&d,&ops,&io,8,4,64));assert(status==15&&d.state==1&&enabled[0]&&enabled[1]);assert(!vg288_notify(&d,&notify,64,1)&&notified==1);stuck=1;assert(vg288_stop(&d,&ops,&io)==-4&&freed==0&&d.state==2);stuck=0;assert(!vg288_stop(&d,&ops,&io)&&freed==2&&!d.state);status=11;assert(vg288_start(&d,&ops,&io,8,4,2)==-3&&freed==4&&!d.state);return 0;}
