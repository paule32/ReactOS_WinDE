#include <assert.h>
#include "../src/drivers/video/video_monitor293.h"
int main(void){
 vm293_monitor m[2]={{0,0,800,600,0,0,1},{-1024,-100,1024,768,1,0,0}};
 vm293_rect b,r={-20,10,20,50};
 assert(sizeof(vm293_monitor)==28);
 assert(!vm293_bounds(m,2,&b)&&b.left==-1024&&b.top==-100&&b.right==800&&b.bottom==668);
 assert(vm293_clip(m,r,&b)==1&&b.left==0&&b.right==20);
 assert(vm293_clip(m+1,r,&b)==1&&b.left==-20&&b.right==0);
 m[1].adapter=0;assert(vm293_bounds(m,2,&b)==-1);
 m[1].adapter=1;m[1].x=INT32_MAX;assert(vm293_bounds(m,2,&b)==-1);
 return 0;
}
