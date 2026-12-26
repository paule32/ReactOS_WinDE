#include <assert.h>
#include "../src/drivers/video/vmware276_stop.h"
static unsigned mem[1024], calls, unmaps; static int dr,ur;
static int disable(const vmware267_info *m,unsigned n){assert(m&&n==100000);calls++;return dr;}
static int unmap(void){unmaps++;return ur;}
int main(void){
 vmware267_info m={0};m.size=sizeof(m);
 vmware267_service s={0};s.size=sizeof(s);s.abi=VMWARE267_ABI;s.disable_fifo=disable;
 vmware274_mapping o={0,unmap};vmware274_binding b={mem,4096,1};
 dr=-3;assert(vmware276_stop(&b,&o,&s,&m)==-4&&b.state==2&&!unmaps);
 assert(vmware276_stop(&b,&o,&s,&m)==-1&&calls==1);
 b=(vmware274_binding){mem,4096,1};dr=0;ur=-1;assert(vmware276_stop(&b,&o,&s,&m)==-4&&b.state==2&&unmaps==1);
 b=(vmware274_binding){mem,4096,1};ur=0;assert(!vmware276_stop(&b,&o,&s,&m)&&!b.state&&!b.fifo&&!b.bytes&&unmaps==2);
 return 0;
}
