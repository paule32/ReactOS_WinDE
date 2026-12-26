#include <assert.h>
#include "../src/drivers/video/vmware269_fifo.h"
#include "../src/drivers/video/vmware268_fifo.h"
int main(void) {
 unsigned f[16]={0},c[]={1,0,0,1,1};
 assert(vmware269_prepare(f,60)==-1 && f[0]==0);
 assert(vmware269_prepare(f,65)==-1 && f[0]==0);
 assert(vmware269_prepare(f,64)==0);
 assert(f[0]==16 && f[1]==64 && f[2]==16 && f[3]==16);
 assert(vmware268_submit(f,64,c,5)==0 && f[2]==36);
 return 0;
}
