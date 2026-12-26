#include <assert.h>
#include "../src/drivers/video/vmware274_activate.h"
static unsigned mem[1024], maps, unmaps; static int irc,src,urc;
static volatile unsigned *map(unsigned p,unsigned n){assert(p==0xe0000000u&&n==4096);maps++;return mem;}
static int unmap(void){unmaps++;return urc;}
static int init(volatile unsigned *p,unsigned n,const vmware267_info *m){assert(p==mem&&n==4096&&m);return irc;}
static int syncfn(const vmware267_info *m,unsigned n){assert(m&&n==100000);return src;}
int main(void){
 vmware267_info m={0};m.size=sizeof(m);m.id=0x90000002u;m.enable=1;m.fifo=0xe0000000u;m.fifo_bytes=4096;
 vmware267_service s={0};s.size=sizeof(s);s.abi=VMWARE267_ABI;s.initialize_fifo=init;s.sync=syncfn;
 vmware274_mapping o={map,unmap};vmware274_binding b={0};
 assert(vmware274_activate(&b,&o,&s,&m,m.fifo,0)==-1&&maps==0);
 irc=-2;assert(vmware274_activate(&b,&o,&s,&m,m.fifo,0xfffff000u)==-3&&unmaps==1&&!b.state);
 irc=0;src=-3;assert(vmware274_activate(&b,&o,&s,&m,m.fifo,0xfffff000u)==-4&&b.state==2&&unmaps==1);
 assert(vmware274_activate(&b,&o,&s,&m,m.fifo,0xfffff000u)==-1);
 b=(vmware274_binding){0};src=0;assert(!vmware274_activate(&b,&o,&s,&m,m.fifo,0xfffff000u)&&b.state==1);
 b=(vmware274_binding){0};irc=-3;assert(vmware274_activate(&b,&o,&s,&m,m.fifo,0xfffff000u)==-4&&b.state==2&&unmaps==1);
 b=(vmware274_binding){0};irc=-2;urc=-1;assert(vmware274_activate(&b,&o,&s,&m,m.fifo,0xfffff000u)==-4&&b.state==2);
 return 0;
}
