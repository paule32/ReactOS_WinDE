#include <assert.h>
#include "../src/drivers/video/video_settings297.h"
int main(void){
 vs297_config c={.magic=VS297_MAGIC,.version=1,.count=2,.bpp=16,.monitors={{0,0,800,600,0,0,1},{-1024,0,1024,768,0,1,0}}};
 assert(vs297_valid(&c));vs297_session s={.active=c};
 assert(!vs297_primary(&c,1));assert(c.monitors[0].x==1024&&c.monitors[1].x==0&&c.monitors[1].flags==1);
 assert(!vs297_begin(&s,&c,0xfffffff0u,1500));assert(!vs297_poll(&s,10));assert(vs297_poll(&s,1484));assert(s.active.monitors[0].flags==1);
 assert(!vs297_begin(&s,&c,100,1500));assert(!vs297_confirm(&s,200));assert(s.active.monitors[1].flags==1);
 c.bpp=8;assert(!vs297_valid(&c));assert(vs297_begin(&s,&c,0,1500));c.bpp=32;c.monitors[0].width=4097;assert(!vs297_valid(&c));return 0;
}
