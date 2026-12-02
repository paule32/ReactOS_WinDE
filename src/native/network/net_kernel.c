#include "network.h"
#include "net70.h"
#include "../../drivers/network/rtl8139.h"
/* All adapters have independent NIC, DMA, IPv4, ARP and TCP state. One
 * application-selected interface is used by the serialized Ring-3 API. */
#define MAX_ADAPTERS105 2u
typedef struct {net_state net;rtl8139 nic;int enabled,echo_socket;u32 status;} adapter105;
static adapter105 legacy105;
static adapter105*adapters105[MAX_ADAPTERS105];
static u32 count105,selected105;
static const rtl_service105*driver105;
static u8 receive[NET_FRAME],echo[NET_UDP_MAX];
static adapter105*current105(void){return count105?adapters105[selected105]:&legacy105;}
net_state *native_net_state(void){adapter105*a=current105();return a->enabled?&a->net:0;}
static void log(const char*s){while(*s){u8 c=(u8)*s++;__asm__ volatile("outb %0,$0xe9"::"a"(c));}}
static void decimal(u32 n){char b[10];u32 i=0;do{b[i++]=(char)('0'+n%10);n/=10;}while(n);while(i){u8 c=(u8)b[--i];__asm__ volatile("outb %0,$0xe9"::"a"(c));}}
static void address(u32 ip){for(u32 i=0;i<4;i++){decimal((ip>>(24-8*i))&255);if(i!=3)log(".");}log("\n");}
static int tx(void*ctx,const u8*f,u32 n){adapter105*a=ctx;return driver105?driver105->send(&a->nic,f,n):rtl8139_send(&a->nic,f,n);}
static void event(void*ctx,int e,u32 n){adapter105*a=ctx;switch(e){case NET_EV_BOUND:log("NET30 DHCP BOUND ");address(n);log("NET30 GATEWAY ");address(a->net.gateway);log("NET30 DNS ");address(a->net.dns);break;case NET_EV_GATEWAY:log("NET30 ARP GATEWAY OK\n");break;case NET_EV_PING:log("NET30 ICMP ECHO REPLY\n");break;case NET_EV_LOST:log("NET30 DHCP REACQUIRE\n");break;default:break;}}
static int start105(adapter105*a,int r,u32 now){a->enabled=0;if(r){a->status=r==-1?N92_NIC_MISSING:r==-2?N92_NIC_DMA:r==-4?N92_NIC_BAR:N92_NIC_INIT;log(r==-1?"NET30 RTL8139 NOT FOUND\n":r==-2?"NET30 DMA RAM UNAVAILABLE\n":r==-4?"NET92 RTL8139 INVALID IO BAR\n":"NET30 RTL8139 INIT ERROR\n");return r;}net_init(&a->net,a->nic.mac,tx,event,a,now);a->echo_socket=net_udp_bind(&a->net,7000);a->enabled=1;a->status=N92_NIC_READY;log("NET30 RTL8139 READY\n");return 0;}
int native_net_start(u32 now){count105=selected105=0;legacy105.nic.pci=0xffffffffu;return start105(&legacy105,-2,now);}
int native_net_start105(u32 now,u32(*alloc)(u32),int(*release)(u32,u32)){
 if(!alloc||!release)return native_net_start(now);
 const u32 pages=(RTL105_DMA_BYTES+sizeof(adapter105)+sizeof(net_capture105)+4095u)/4096u;
 u32 after=0xffffffffu;count105=selected105=0;legacy105.status=N92_NIC_MISSING;legacy105.nic.pci=0xffffffffu;
 while(count105<MAX_ADAPTERS105){u32 pci,bar;int r=rtl8139_next105(after,&pci,&bar);if(r){if(!count105&&legacy105.status==N92_NIC_MISSING){legacy105.nic.pci=pci;legacy105.nic.bar=bar;return start105(&legacy105,r,now);}break;}after=pci;
  u32 mem=alloc(pages);if(!mem){if(!count105)return start105(&legacy105,-2,now);break;}
  adapter105*a=(adapter105*)(uintptr_t)(mem+RTL105_DMA_BYTES);*a=(adapter105){0};
  r=rtl8139_init_at105(&a->nic,pci,bar,mem);if(start105(a,r,now)){legacy105.status=a->status;legacy105.nic.pci=pci;legacy105.nic.bar=bar;release(mem,pages);continue;}
  a->net.capture105=(net_capture105*)(a+1);a->net.capture105->count=0;a->net.capture105->enabled=0;adapters105[count105++]=a;
 }
 return count105?0:-1;
}
int native_net_poll(u32 now){int live=0;for(u32 i=0;i<(count105?count105:1);i++){adapter105*a=count105?adapters105[i]:&legacy105;if(!a->enabled)continue;net_state*n=&a->net;n->now=now;for(u32 j=0;j<16;j++){u32 len;int r=driver105?driver105->recv(&a->nic,receive,sizeof receive,&len):rtl8139_recv(&a->nic,receive,sizeof receive,&len);if(!r)break;if(r==-2){a->enabled=0;a->status=N92_NIC_LOST;log("NET30 DEVICE ERROR\n");break;}if(r==1)net_input92(n,receive,len);}if(!a->enabled)continue;live=1;net_tick92(n,now);if(a->echo_socket>0&&n->state==NET_BOUND){u32 peer;u16 port;int len=net_udp_recv(n,a->echo_socket,&peer,&port,echo,sizeof echo);if(len>=0&&((peer^n->ip)&n->mask)==0&&!net_udp_send(n,a->echo_socket,peer,port,echo,(u32)len))log("NET30 UDP ECHO OK\n");}}return live?0:-1;}
int native_net_request70(rede_net70*r){adapter105*a=current105();if(r&&r->op==N105_ADAPTERS&&r->version==REDE_NET70_ABI&&r->length<=REDE_NET70_DATA){r->result=N70_ERROR;r->reserved[0]=N92_ACK0;r->reserved[1]=N92_ACK1;r->length=0;if(r->handle==1){if(r->peer>=count105||!adapters105[r->peer]->enabled)return 0;rede_net70 q={0};q.version=REDE_NET70_ABI;q.op=N70_RESET;net_request92(native_net_state(),&q);selected105=r->peer;}else if(!r->handle){for(u32 i=0;i<(count105?count105:1);i++){adapter105*b=count105?adapters105[i]:&legacy105;rede_adapter105 d={i,b->nic.pci,b->status,b->net.state,b->net.ip,b->net.mask,b->net.gateway,b->net.dns,b->nic.dma,{0},{0}};for(u32 j=0;j<6;j++)d.mac[j]=b->nic.mac[j];for(u32 j=0;j<sizeof d;j++)r->data[r->length++]=((u8*)&d)[j];}}else return 0;r->state=selected105;r->local=driver105!=0;r->result=0;return 0;}
 int rc=net_request92(native_net_state(),r);if(!rc&&r->op==N70_INFO){r->handle=a->status;rede_net_diag92 d={N92_DIAG_VERSION,a->status?a->nic.pci:N92_PCI_NONE,a->nic.bar,a->nic.errors,(u32)net_module_active92()};r->length=sizeof d;for(u32 i=0;i<sizeof d;i++)r->data[i]=((const u8*)&d)[i];}return rc;}
int native_net_bind92(const net_service91*s){return net_bind92(s,native_net_state());}
int native_net_bind_driver105(const rtl_service105*s){if(s&&(s->size<sizeof(*s)||s->abi!=RTL105_SERVICE_ABI||s->version!=RTL105_SERVICE_VERSION||s->state_size!=sizeof(rtl8139)||!s->send||!s->recv||!s->next||!s->init))return -1;driver105=s;return 0;}
