#include "network.h"
#include "../../drivers/network/rtl8139.h"
/* Independent of the native FAT32 mount result. Called only from boot/idle. */
static net_state net;
static rtl8139 nic;
static u8 receive[NET_FRAME];
static int enabled,echo_socket;
net_state *native_net_state(void){return enabled?&net:0;}
static u8 echo[NET_UDP_MAX];
static void log(const char*s){while(*s){u8 c=(u8)*s++;__asm__ volatile("outb %0,$0xe9"::"a"(c));}}
static void decimal(u32 n){char b[10];u32 i=0;do{b[i++]=(char)('0'+n%10);n/=10;}while(n);while(i){u8 c=(u8)b[--i];__asm__ volatile("outb %0,$0xe9"::"a"(c));}}
static void address(u32 ip){for(u32 i=0;i<4;i++){decimal((ip>>(24-8*i))&255);if(i!=3)log(".");}log("\n");}
static int tx(void*ctx,const u8*f,u32 n){return rtl8139_send(ctx,f,n);}
static void event(void*ctx,int e,u32 n){(void)ctx;switch(e){case NET_EV_BOUND:log("NET30 DHCP BOUND ");address(n);log("NET30 GATEWAY ");address(net.gateway);log("NET30 DNS ");address(net.dns);break;case NET_EV_GATEWAY:log("NET30 ARP GATEWAY OK\n");break;case NET_EV_PING:log("NET30 ICMP ECHO REPLY\n");break;case NET_EV_LOST:log("NET30 DHCP REACQUIRE\n");break;default:break;}}
int native_net_start(u32 now){enabled=0;int r=rtl8139_init(&nic,(const u32*)(uintptr_t)0x4000);if(r){log(r==-1?"NET30 RTL8139 NOT FOUND\n":r==-2?"NET30 DMA RAM UNAVAILABLE\n":"NET30 RTL8139 INIT ERROR\n");return r;}net_init(&net,nic.mac,tx,event,&nic,now);echo_socket=net_udp_bind(&net,7000);enabled=1;log("NET30 RTL8139 READY\n");return 0;}
int native_net_poll(u32 now){if(!enabled)return -1;net.now=now;/* Finite receive budget keeps PS/2, shell and Registry responsive. */for(u32 i=0;i<16;i++){u32 n;int r=rtl8139_recv(&nic,receive,sizeof receive,&n);if(!r)break;if(r==-2){enabled=0;log("NET30 DEVICE ERROR\n");return -1;}if(r==1)net_input(&net,receive,n);}net_tick(&net,now);/* Small diagnostic echo endpoint. Only an explicitly configured QEMU
 * network exposes it; same-subnet unicast, no amplification. */if(echo_socket>0&&net.state==NET_BOUND){u32 peer;u16 port;int n=net_udp_recv(&net,echo_socket,&peer,&port,echo,sizeof echo);if(n>=0&&((peer^net.ip)&net.mask)==0){int r=net_udp_send(&net,echo_socket,peer,port,echo,(u32)n);if(!r)log("NET30 UDP ECHO OK\n");/* On ARP miss drop this datagram; host test retries. */}}return 0;}

#include "net70.h"
int native_net_request70(rede_net70*r){return net_request70(native_net_state(),r);}
