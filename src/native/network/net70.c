#include "net70.h"
/* One diagnostic ICMP request, serviced by the existing idle network poll. */
static u32 ping_deadline, ping_peer;
static int ping_phase;
static u32 dns_deadline;static u16 dns_id;static int dns_socket,dns_phase;static char dns_host[254];
static int due70(u32 a,u32 b){return (int32_t)(a-b)>=0;}
static int valid70(u32 ip){return ip&&ip!=0xffffffffu&&(ip>>24)>0&&(ip>>24)<224&&((ip>>24)!=127||ip==0x7f000001u);}
static void cancel70(net_state*s){if(s)net_ping_cancel(s);ping_phase=0;ping_peer=0;}
static void dns_cancel70(net_state*s){if(s&&dns_socket>0)net_udp_close(s,dns_socket);dns_socket=dns_phase=0;}
static int dns70(net_state*s,rede_net70*r){
 if(r->op==N70_DNS_CANCEL){dns_cancel70(s);return 0;}
 if(!s||s->state!=NET_BOUND||!s->dns){dns_cancel70(s);return N70_OFFLINE;}
 u8 q[256];if(r->op==N70_DNS_START){if(dns_phase||!r->length||r->length>=sizeof dns_host)return N70_ERROR;for(u32 i=0;i<r->length;i++){if(!r->data[i])return N70_ERROR;dns_host[i]=(char)r->data[i];}dns_host[r->length]=0;dns_id=(u16)(s->now^s->xid^s->ident);if(net_dns_query(q,sizeof q,dns_id,dns_host)<0)return N70_ERROR;for(unsigned i=0;i<8;i++){int h=net_udp_bind(s,(u16)(49152u+((s->now+i)&0x3fffu)));if(h>0){dns_socket=h;break;}}if(!dns_socket)return N70_ERROR;dns_phase=1;dns_deadline=s->now+300;return 0;}
 if(!dns_phase)return N70_ERROR;
 int qn=net_dns_query(q,sizeof q,dns_id,dns_host);if(qn<0||due70(s->now,dns_deadline)){dns_cancel70(s);return N70_TIMEOUT;}
 if(dns_phase==1){int rc=net_udp_send(s,dns_socket,s->dns,53,q,(u32)qn);if(!rc){dns_phase=2;dns_deadline=s->now+300;}else if(rc!=-2){dns_cancel70(s);return N70_ERROR;}}
 else{u8 b[NET_UDP_MAX];u32 peer,ip;u16 port;int n=net_udp_recv(s,dns_socket,&peer,&port,b,sizeof b);if(n>=qn&&peer==s->dns&&port==53){int match=1;for(int i=12;i<qn;i++){u8 a=b[i],v=q[i];if(a>='A'&&a<='Z')a+=32;if(v>='A'&&v<='Z')v+=32;if(a!=v){match=0;break;}}if(match&&!net_dns_answer(b,(u32)n,dns_id,&ip)&&valid70(ip)&&(ip>>24)!=127){r->peer=ip;dns_cancel70(s);return 0;}}}
 return N70_AGAIN;
}
int net_request70(net_state*s,rede_net70*r){
 if(!r||r->version!=REDE_NET70_ABI||r->length>REDE_NET70_DATA)return -1;
 r->result=N70_ERROR;
 if(r->op==N70_INFO){r->ip=r->mask=r->gateway=r->dns=r->now=r->state=0;for(unsigned i=0;i<6;i++)r->mac[i]=0;if(s){r->now=s->now;r->state=s->state;for(unsigned i=0;i<6;i++)r->mac[i]=s->mac[i];if(s->state==NET_BOUND){r->ip=s->ip;r->mask=s->mask;r->gateway=s->gateway;r->dns=s->dns;}}r->result=s?N70_OK:N70_OFFLINE;return 0;}
 if(r->op==N70_RESET){cancel70(s);dns_cancel70(s);if(s){for(unsigned i=1;i<=NET_TCP_EXTRA71;i++)net_tcp_abort71(s,(int)i);for(unsigned i=0;i<NET_TCP_LISTEN71;i++)net_tcp_abort71(s,(int)i+0x101);}r->result=0;return 0;}
 if(r->op>=N70_DNS_START&&r->op<=N70_DNS_CANCEL){r->result=dns70(s,r);return 0;}
 if(r->op>=N70_TCP_CONNECT&&r->op<=N70_TCP_ABORT){if(!s||s->state!=NET_BOUND){r->result=N70_OFFLINE;return 0;}if(r->port>65535||r->local>65535||r->handle>0x103)return 0;int h=(int)r->handle,rc=-1;switch(r->op){
 case N70_TCP_CONNECT:if(r->local)rc=net_tcp_connect71(s,(u16)r->local,r->peer,(u16)r->port);else for(unsigned i=0;i<16;i++){rc=net_tcp_connect71(s,(u16)(49152u+((s->now+s->sequence71+i)&0x3fffu)),r->peer,(u16)r->port);if(rc>0)break;}if(rc>0){r->handle=(u32)rc;rc=0;}break;
 case N70_TCP_LISTEN:rc=net_tcp_listen71(s,(u16)r->port);if(rc>0){r->handle=(u32)rc;rc=0;}break;
 case N70_TCP_ACCEPT:{u16 port;rc=net_tcp_accept71(s,h,&r->peer,&port);if(rc>0){r->handle=(u32)rc;r->port=port;rc=0;}break;}
 case N70_TCP_STATUS:rc=net_tcp_status71(s,h);if(rc>=0){r->state=(u32)rc;rc=0;}break;
 case N70_TCP_SEND:rc=net_tcp_send71(s,h,r->data,r->length);break;
 case N70_TCP_RECV:rc=net_tcp_recv71(s,h,r->data,r->length);break;
 case N70_TCP_CLOSE:rc=net_tcp_close71(s,h);break;
 case N70_TCP_ABORT:rc=net_tcp_abort71(s,h);break;
 }r->result=rc;return 0;}
 if(r->op==N70_PING_CANCEL){cancel70(s);r->result=0;return 0;}
 if(r->op==N70_PING_START){if(ping_phase||!valid70(r->peer))return 0;if(r->peer==0x7f000001u||(s&&s->state==NET_BOUND&&s->ip==r->peer)){ping_peer=r->peer;ping_phase=3;r->result=0;return 0;}if(!s||s->state!=NET_BOUND){r->result=N70_OFFLINE;return 0;}ping_peer=r->peer;ping_phase=1;ping_deadline=s->now+300;r->result=0;return 0;}
 if(r->op==N70_PING_POLL){r->peer=ping_peer;r->ttl=r->rtt=0;if(!ping_phase)return 0;if(ping_phase==3){r->ttl=64;r->result=0;cancel70(s);return 0;}if(!s||s->state!=NET_BOUND){cancel70(s);r->result=N70_OFFLINE;return 0;}if(ping_phase==1){int rc=net_ping_query(s,ping_peer);if(!rc){ping_phase=2;ping_deadline=s->now+100;}else if(rc!=-2||due70(s->now,ping_deadline)){cancel70(s);r->result=rc==-2?N70_TIMEOUT:N70_ERROR;return 0;}}else{u8 ttl;if(net_ping_result(s,&r->rtt,&ttl)){r->ttl=ttl;r->result=0;cancel70(s);return 0;}if(due70(s->now,ping_deadline)){cancel70(s);r->result=N70_TIMEOUT;return 0;}}r->result=N70_AGAIN;return 0;}
 return 0;
}
