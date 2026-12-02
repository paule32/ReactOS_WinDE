#ifndef REDE_NETWORK_H
#define REDE_NETWORK_H
#include "../native.h"
/* All IPv4 addresses and ports at this private kernel API are host-order
 * numeric values. Wire fields are explicitly big endian. Single idle owner. */
#define NET_MTU 1500u
#define NET_FRAME 1514u
#define NET_UDP_MAX 512u
#define NET_SOCKETS 4u
#define NET_ARP_SLOTS 8u
#define NET_IP(a,b,c,d) (((u32)(a)<<24)|((u32)(b)<<16)|((u32)(c)<<8)|(u32)(d))
enum { NET_DOWN, NET_DISCOVER, NET_REQUEST, NET_BOUND };
enum { NET_EV_BOUND=1, NET_EV_GATEWAY, NET_EV_PING, NET_EV_LOST, NET_EV_UDP };
typedef int (*net_tx_fn)(void *,const u8 *,u32);
typedef void (*net_event_fn)(void *,int,u32);
typedef struct {u32 ip,expires;u8 mac[6];} net_neighbor;
typedef struct {u16 port,peer_port,len;u8 pending;u32 peer;u8 data[NET_UDP_MAX];} net_socket;
enum { TCP_CLOSED, TCP_SYN_SENT, TCP_ESTABLISHED, TCP_FIN_WAIT1,
       TCP_FIN_WAIT2, TCP_CLOSE_WAIT, TCP_LAST_ACK, TCP_CLOSING,
       TCP_TIME_WAIT, TCP_ERROR, TCP_SYN_RECEIVED };
#define NET_TCP_EXTRA71 3u
#define NET_TCP_LISTEN71 3u
typedef struct {
 u32 peer,una,next,rcv,deadline,linger;u16 local,remote,tx_len,rx_len,window;
 u8 state,flags,retries,ack_needed,rx_pending,accept_pending;
 u8 tx_data[NET_UDP_MAX],rx_data[NET_UDP_MAX];
} net_tcp;
typedef struct {
 void *opaque;net_tx_fn tx;net_event_fn event;
 u8 mac[6],state,probe,frame[NET_FRAME];
 u32 ip,mask,gateway,dns,server,offer,xid,now,deadline,lease_end,renew_at,arp_at;
 u32 arp_target,rx,tx_count,dropped;u16 ident,ping_seq;
 net_neighbor arp[NET_ARP_SLOTS];net_socket sockets[NET_SOCKETS];net_tcp tcp;
 net_tcp tcp_extra71[NET_TCP_EXTRA71];u16 listen71[NET_TCP_LISTEN71];u32 sequence71;
 u32 diag_peer,diag_sent,diag_rtt;u16 diag_seq;u8 diag_pending,diag_reply,diag_ttl;
} net_state;
u16 net_checksum(const void*,u32);
void net_init(net_state*,const u8 mac[6],net_tx_fn,net_event_fn,void*,u32 now);
void net_tick(net_state*,u32 now);
int net_input(net_state*,const u8*,u32);
/* Returns 0 on send, -2 when ARP resolution is pending (retry), -1 error. */
int net_udp_bind(net_state*,u16 port);
int net_udp_close(net_state*,int handle);
int net_udp_send(net_state*,int handle,u32 ip,u16 port,const void*,u32);
/* -2 empty, -1 bad handle/buffer, otherwise datagram length (including zero). */
int net_udp_recv(net_state*,int handle,u32*,u16*,void*,u32);
int net_ping(net_state*,u32 ip);
/* Separate diagnostic echo ID and state; does not interfere with DHCP probe. */
int net_ping_query(net_state*,u32 ip);
int net_ping_result(net_state*,u32 *rtt,u8 *ttl);
void net_ping_cancel(net_state*);
/* One experimental active IPv4 TCP stream. Poll/tick drives retransmits.
 * No listen/accept, no out-of-order queue, no congestion control. */
int net_tcp_connect(net_state*,u16 local,u32 peer,u16 remote);
int net_tcp_send(net_state*,const void*,u32);
int net_tcp_recv(net_state*,void*,u32);
int net_tcp_close(net_state*);
int net_tcp_status(const net_state*);
/* Additional bounded streams; legacy TCP APIs retain their own slot.
 * Handles 1..3 denote streams; 0x101..0x103 listeners. -2 means retry. */
int net_tcp_connect71(net_state*,u16,u32,u16);
int net_tcp_listen71(net_state*,u16);
int net_tcp_accept71(net_state*,int,u32*,u16*);
int net_tcp_status71(net_state*,int);
int net_tcp_send71(net_state*,int,const void*,u32);
int net_tcp_recv71(net_state*,int,void*,u32);
int net_tcp_close71(net_state*,int);
int net_tcp_abort71(net_state*,int);
/* DNS A wire helpers; no recursive resolver, use a UDP socket and retry. */
int net_dns_query(u8*,u32,u16,const char*);
int net_dns_answer(const u8*,u32,u16,u32*);
net_state *native_net_state(void);
int native_net_start(u32 now);
int native_net_poll(u32 now);
#endif
