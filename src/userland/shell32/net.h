#ifndef REDE_NET70_H
#define REDE_NET70_H
#include <stdint.h>
#define REDE_NET70 0x0145u
#define REDE_NET70_ABI 1u
#define REDE_NET70_MAGIC 0x3037544eu
#define REDE_NET70_DATA 512u
/* All numeric IPv4 addresses and ports are host-order. No user pointers. */
enum
{
    N70_INFO = 1,
    N70_PING_START,
    N70_PING_POLL,
    N70_PING_CANCEL,
    N70_TCP_CONNECT,
    N70_TCP_STATUS,
    N70_TCP_SEND,
    N70_TCP_RECV,
    N70_TCP_CLOSE,
    N70_TCP_LISTEN,
    N70_TCP_ACCEPT,
    N70_TCP_ABORT,
    N70_DNS_START,
    N70_DNS_POLL,
    N70_DNS_CANCEL,
    N70_RESET,
    N70_DEVICE78,
    N105_ARP,
    N105_ROUTE,
    N105_CONFIG,
    N105_STATS,
    N105_CAPTURE,
    N105_ADAPTERS,
    N113_DNS_CONTROL,
    N121_NIC_CONFIG,
    N127_TCP_DIAG,
    N159_NIC_CONFIG,
    N231_UDP_OPEN,
    N231_UDP_SEND,
    N231_UDP_RECV,
    N231_UDP_CLOSE,
    N231_PROFILE /* private supervisor/native request, never from ring 3 */
};
#define N231_UDP_TAG 0x8000u /* disjoint from TCP endpoint and listener IDs */
#define N231_DEST 0x52323331u /* INFO/STATS peer = routed destination */
#define N231_RESOLVER 0x44323331u
#define N231_SAVED 0x53323331u
#define N231_VOLATILE 0x56323331u
/* N159_NIC_CONFIG: peer = NIC index, handle 0=query, 1=static, 2=DHCP.
 * dns=primary, ttl=secondary, port reports static/released flags. */
/* N127_TCP_DIAG: peer=adapter index. N105_STATS: optional high word of
 * handle selects adapter index+1; low word is the page cursor. */
#define N127_REFUSED (-15)
#define N127_NO_ROUTE (-16)
#define N127_NO_SLOTS (-17)
typedef struct
{
    uint32_t syn_rx, synack_tx, wire_established, no_listener, bad_tcp, local_connect,
        local_refused, accept_count, route_wait, timeout, ether_rx, ether_tx, ether_drop,
        driver_errors;
} rede_tcp127;
/* N121_NIC_CONFIG: peer = adapter index (0=A, 1=B); handle=0 read,
 * handle=1 apply ip/mask/gateway (0 means no default route). No selection
 * change. Query returns current values, state, port flags, and local=other
 * default-route adapter index+1 (0=none), rtt=its gateway. Apply preserves DNS. */
#define N121_GATEWAY_CONFLICT (-13)
#define N121_CONFIG_BUSY (-14)
#define N121_DHCP_SUPPRESSED 128u
#define N121_NIC_BOUND 3u
/* DNS_START: peer=optional explicit server; state=N113_FORCE_TCP.
 * DNS_POLL: validated result flag, peer=A, dns=server, ttl=seconds.
 * DNS_CONTROL: handle=0 stats,1 cache slot (port=index),2 flush,
 * 3 override primary (ip) and secondary (dns), both zero resets to DHCP. */
#define N113_DNS_REPLY 1u
#define N113_DNS_CACHED 2u
#define N113_DNS_TCP 4u
#define N113_FORCE_TCP 8u
#define N113_BYPASS_CACHE 16u
#define N113_DNS_SLOTS 8u
#define N113_DNS_NXDOMAIN (-5)
#define N113_DNS_SERVFAIL (-6)
#define N113_DNS_REFUSED (-7)
#define N113_DNS_NODATA (-8)
#define N113_DNS_INVALID (-9)
#define N113_DNS_ARP (-10)
#define N113_DNS_TRANSPORT (-11)
#define N113_DNS_OTHER (-12)
typedef struct
{
    uint32_t primary, secondary, server, udp_tx, udp_rx, ignored, tcp_queries, cache_hits,
        arp_waits, attempts, last_rc, rcode, txid, wire_rx, wire_drop, wire_checksum, wire_oversize;
} rede_dns113;
#define N105_HOP 8u
#define N105_TRACE 16u
#define N105_STATIC 32u
#define N105_RELEASED 64u
typedef struct
{
    uint32_t index, pci, status, state, ip, mask, gateway, dns, dma;
    uint8_t mac[6], pad[2];
} rede_adapter105;
typedef struct
{
    uint32_t ip, mask, gateway;
} rede_route105;
/* Three REG_BINARY chunks, keyed by MAC. No lease, socket or pointer data. */
typedef struct
{
    uint8_t mac[6], version, manual;
    uint32_t ip, mask, gateway, dns, secondary, override_dns, override_secondary;
    rede_route105 routes[8];
} rede_profile231;
typedef struct
{
    uint32_t ip, expires;
    uint8_t mac[6], pad[2];
} rede_arp105;
enum
{
    N70_OK = 0,
    N70_ERROR = -1,
    N70_AGAIN = -2,
    N70_TIMEOUT = -3,
    N70_OFFLINE = -4
};
/* Stage 92: response acknowledgement, no change to wire structure size.
 * PING_POLL state: bit 0 submitted, bit 1 validated echo, bit 2 local.
 * INFO handle: adapter status; port/local: diagnostic echo TX/RX counts;
 * peer/rtt/ttl: Ethernet RX/TX/dropped counters. */
#define N92_ACK0 0x92u
#define N92_ACK1 0x6du
#define N92_SENT 1u
#define N92_REPLY 2u
#define N92_LOCAL 4u
#define N92_DIAG_VERSION 1u
#define N92_PCI_NONE 0xffffffffu
/* Optional N70_INFO data; length identifies the extension. */
typedef struct
{
    uint32_t version, pci, io_bar, driver_errors, module_active;
} rede_net_diag92;
enum
{
    N92_NIC_UNKNOWN,
    N92_NIC_READY,
    N92_NIC_MISSING,
    N92_NIC_DMA,
    N92_NIC_INIT,
    N92_NIC_LOST,
    N92_NIC_BAR
};
/* DEVICE78: state bit 0 C mounted, bit 1 C writable, bit 2 D ready,
 * bit 3 USB driver enabled, bit 4 E mounted, bit 5 E writable;
 * length=0, ip=C sectors, peer=E sectors, handle=E media generation. */
typedef struct
{
    uint32_t version, op;
    int32_t result;
    uint32_t ip, mask, gateway, dns, now, peer, port, local, handle, length, rtt, ttl, state;
    uint8_t mac[6], reserved[2];
    uint8_t data[REDE_NET70_DATA];
} rede_net70;
#if defined(_WIN32) && defined(REDE_K32_BUILD)
#define NET70_KAPI __declspec(dllexport)
#elif defined(_WIN32)
#define NET70_KAPI __declspec(dllimport)
#else
#define NET70_KAPI
#endif
NET70_KAPI uint32_t RedeNetCall(rede_net70 *);
#endif
