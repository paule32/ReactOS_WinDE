#include <assert.h>
#include "../src/drivers/video/qxl300_draw.h"
int main(void){
 qxl300_surface a={1,4,4,8,32},b={2,4,4,8,32};qxl300_plan p;unsigned short d[16]={0},s[16];
 for(unsigned i=0;i<16;i++)s[i]=(unsigned short)i;
 assert(qxl300_plan_draw(1,&a,0,(qxl300_rect){-2,-2,2,2},0,0,0xffff,&p)==1);
 assert(!qxl300_software(&p,&a,d,0,0));assert(d[0]==65535&&d[5]==65535&&d[2]==0);
 assert(qxl300_plan_draw(2,&a,&b,(qxl300_rect){-1,0,3,4},0,0,0,&p)==1);assert(p.source.left==1);
 assert(!qxl300_software(&p,&a,d,&b,s));assert(d[0]==1&&d[2]==3);
 for(unsigned i=0;i<16;i++)d[i]=(unsigned short)i;
 assert(qxl300_plan_draw(3,&a,&a,(qxl300_rect){1,1,4,4},0,0,0,&p)==1);
 assert(!qxl300_software(&p,&a,d,&a,d));assert(d[5]==0&&d[15]==10);
 assert(qxl300_plan_draw(3,&a,&b,(qxl300_rect){0,0,2,2},0,0,0,&p)==-1);
 assert(qxl300_plan_draw(1,&a,0,(qxl300_rect){5,5,6,6},0,0,0,&p)==0);
 a.bytes=1;assert(!qxl300_surface_ok(&a));return 0;
}
