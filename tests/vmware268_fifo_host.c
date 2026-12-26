#include <assert.h>
#include "../src/drivers/video/vmware268_fifo.h"
int main(void) {
 unsigned f[16]={16,64,16,16}, c[]={1,2,3,4,5};
 assert(vmware268_submit(f,64,c,5)==0 && f[2]==36 && f[4]==1 && f[8]==5);
 f[2]=60; f[3]=40;
 assert(vmware268_submit(f,64,c,5)==0 && f[2]==32 && f[15]==1 && f[4]==2 && f[7]==5);
 assert(vmware268_submit(f,64,c,5)==-2 && f[2]==32);
 f[3]=41; assert(vmware268_submit(f,64,c,5)==-1 && f[2]==32);
 return 0;
}
