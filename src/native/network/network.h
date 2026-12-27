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
enum
{
    NET_DOWN,
    NET_DISCOVER,
    NET_REQUEST,
    NET_BOUND
};
enum
{
    NET_EV_BOUND = 1,
    NET_EV_GATEWAY,
    NET_EV_PING,
    NET_EV_LOST,
    NET_EV_UDP
};
typedef int (*net_tx_fn)(void *, const u8 *, u32);
typedef void (*net_event_fn)(void *, int, u32);
typedef struct
{
    u32 ip, expires;
    u8 mac[6];
} net_neighbor;
typedef struct
{
    u16 port, peer_port, len;
    u8 pending;
    u32 peer;
    u32 target231;
    u16 remote231;
    u8 data[NET_UDP_MAX];
} net_socket;
enum
{
    TCP_CLOSED,
    TCP_SYN_SENT,
    TCP_ESTABLISHED,
    TCP_FIN_WAIT1,
    TCP_FIN_WAIT2,
    TCP_CLOSE_WAIT,
    TCP_LAST_ACK,
    TCP_CLOSING,
    TCP_TIME_WAIT,
    TCP_ERROR,
    TCP_SYN_RECEIVED
};
#define NET_TCP_EXTRA71 68u
#define NET_TCP_LISTEN71 35u
#define NET_RDP_WINDOW282 (4u * NET_UDP_MAX)
#define NET_TCP_MSS (NET_MTU - 40u)
#define NET_TCP_RX_BUFFER (4u * NET_TCP_MSS)
typedef struct
{
    u32 peer, una, next, rcv, deadline, linger;
    u16 local, remote, tx_len, rx_len, window;
    u8 state, flags, retries, ack_needed, rx_pending, accept_pending;
    u8 local127, pair127; /* local channel, reciprocal slot+1; legacy slot=69 */
    u8 stream282, recovering282, inbound_rx;
    u8 tx_data[NET_RDP_WINDOW282], rx_data[NET_TCP_RX_BUFFER];
} net_tcp;
typedef struct
{
    u8 frames[8][NET_FRAME];
    u32 len[8], time[8], count;
    u8 enabled;
} net_capture105;
typedef struct net_state
{
    void *opaque;
    net_tx_fn tx;
    net_event_fn event;
    u8 mac[6], state, probe, frame[NET_FRAME];
    u32 ip, mask, gateway, dns, server, offer, xid, now, deadline, lease_end, renew_at, arp_at;
    u32 arp_target, rx, tx_count, dropped;
    u16 ident, ping_seq;
    net_neighbor arp[NET_ARP_SLOTS];
    net_socket sockets[NET_SOCKETS];
    net_tcp tcp;
    net_tcp tcp_extra71[NET_TCP_EXTRA71];
    u16 listen71[NET_TCP_LISTEN71];
    u32 sequence71;
    u32 diag_peer, diag_sent, diag_rtt;
    u16 diag_seq;
    u8 diag_pending, diag_reply, diag_ttl;
    u32 diag_tx_count, diag_rx_count;
    u32 diag_limit, diag_hop;
    u8 diag_out_ttl, diag_trace, static105, released105;
    struct
    {
        u32 ip, mask, gateway;
    } routes105[8];
    net_capture105 *capture105;
    u32 dns_secondary113;
    u32 dns_wire_rx113, dns_wire_drop113, dns_wire_checksum113, dns_wire_oversize113;
    u32 syn_rx127, synack_tx127, wire_established127, no_listener127, bad_tcp127;
    u32 local_connect127, local_refused127, accept_count127, route_wait127, timeout127;
    /* The native owner is resident across network.kmod reloads. */
    struct net_state *(*egress231)(u32 peer);
    u32 dns_override231, dns_backup231;
} net_state;
static inline net_state *net_egress231(net_state *origin, u32 peer)
{
    return origin && origin->egress231 ? origin->egress231(peer) : origin;
}
/* Resolve before binding. Send, receive and close use this same interface. */
int net_udp_open231(net_state *origin, u32 peer, u16 local, net_state **owner);
u16 net_checksum(const void *, u32);
void net_init(net_state *, const u8 mac[6], net_tx_fn, net_event_fn, void *, u32 now);
void net_tick(net_state *, u32 now);
int net_input(net_state *, const u8 *, u32);
/* Returns 0 on send, -2 when ARP resolution is pending (retry), -1 error. */
int net_udp_bind(net_state *, u16 port);
int net_udp_close(net_state *, int handle);
int net_udp_send(net_state *, int handle, u32 ip, u16 port, const void *, u32);
/* -2 empty, -1 bad handle/buffer, otherwise datagram length (including zero). */
int net_udp_recv(net_state *, int handle, u32 *, u16 *, void *, u32);
int net_ping(net_state *, u32 ip);
/* Separate diagnostic echo ID and state; does not interfere with DHCP probe. */
int net_ping_query(net_state *, u32 ip);
int net_ping_result(net_state *, u32 *rtt, u8 *ttl);
int net_ping_result_for(net_state *, u32 peer, u32 *rtt, u8 *ttl);
void net_ping_cancel(net_state *);
int net_config105(net_state *, u32, u32, u32, u32);
int net_dhcp105(net_state *, int);
int net_route105(net_state *, u32, u32, u32, int);
/* One experimental active IPv4 TCP stream. Poll/tick drives retransmits.
 * No listen/accept, no out-of-order queue, no congestion control. */
int net_tcp_connect(net_state *, u16 local, u32 peer, u16 remote);
int net_tcp_send(net_state *, const void *, u32);
int net_tcp_recv(net_state *, void *, u32);
int net_tcp_close(net_state *);
int net_tcp_status(const net_state *);
/* Additional bounded streams; legacy TCP APIs retain their own slot.
 * Handles 1..68 denote streams; 0x101..0x123 listeners. -2 means retry. */
/* Internal error values match the Stage127 request ABI. */
#define NET_REFUSED127 (-15)
#define NET_NO_SLOTS127 (-17)
int net_tcp_connect71(net_state *, u16, u32, u16);
int net_tcp_listen71(net_state *, u16);
int net_tcp_accept71(net_state *, int, u32 *, u16 *);
int net_tcp_status71(net_state *, int);
int net_tcp_send71(net_state *, int, const void *, u32);
int net_tcp_recv71(net_state *, int, void *, u32);
int net_tcp_close71(net_state *, int);
int net_tcp_abort71(net_state *, int);
/* DNS A wire helpers; no recursive resolver, use a UDP socket and retry. */
int net_dns_query(u8 *, u32, u16, const char *);
int net_dns_answer(const u8 *, u32, u16, u32 *);
#ifndef REDE_NET105_MINIMAL
/* Positive A, alias-only, truncated, DNS RCODE, no A, or invalid packet. */
#define DNS113_ALIAS 1
#define DNS113_TRUNCATED 2
#define DNS113_NODATA 3
#define DNS113_RCODE_BASE 16
int net_dns_parse113(const u8 *, u32, u16, const char *, u32 *, u32 *, char *);
#endif
net_state *native_net_state(void);
int native_net_start(u32 now);
int native_net_poll(u32 now);
#endif
