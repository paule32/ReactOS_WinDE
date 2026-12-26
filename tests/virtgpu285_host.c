#include <assert.h>
#include <string.h>
#include "../src/drivers/video/virtgpu285.h"
int main(void) {
 unsigned char p[256]={0}; p[0]=0xf4;p[1]=0x1a;p[2]=0x50;p[3]=0x10;p[6]=16;p[11]=3;p[52]=64;
 for(unsigned i=0;i<4;i++){unsigned k=64+i*20;p[k]=9;p[k+1]=i==3?0:k+20;p[k+2]=20;p[k+3]=i+1;p[k+8]=i*64;p[k+12]=64;}
 p[100]=4; virtgpu285_info r={0};r.size=sizeof(r);assert(!virtgpu285_probe(p,256,&r));assert(r.notify.notify_multiplier==4);p[125]=64;assert(virtgpu285_probe(p,256,&r));p[125]=0;p[66]=15;assert(virtgpu285_probe(p,256,&r));p[66]=20;p[16]=1;assert(virtgpu285_probe(p,256,&r));
 unsigned a,b,c;assert(!virtgpu285_features(1,&a,&b)&&a==0&&b==1);assert(virtgpu285_features(0,&a,&b));assert(!virtgpu285_queue(256,&a,&b,&c)&&a==4096&&b==516&&c==2052);assert(virtgpu285_queue(3,&a,&b,&c));return 0;
}
