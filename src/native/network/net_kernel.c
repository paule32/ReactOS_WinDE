#include "network.h"
#include "net.h"
#include "../../drivers/network/rtl8139.h"
/* All adapters have independent NIC, DMA, IPv4, ARP and TCP state. One
 * selected interface for configuration, route-based choice for traffic. */
#define MAX_ADAPTERS105 2u
typedef struct
{
    net_state net;
    rtl8139 nic;
    int enabled, echo_socket;
    u32 status, dhcp_suppressed121;
    rede_route105 saved_routes231[8];
} adapter105;
static rtl8139 legacy_nic105;
static u32 legacy_status105;
static adapter105 *adapters105[MAX_ADAPTERS105];
static u32 count105, selected105;
static const rtl_service105 *driver105;
static net_state *egress231(u32);
static net_state *ping_nic231, *dns_nic231;
static void restore_routes231(adapter105 *a);
static void promote231(void);
static u8 receive[NET_FRAME], echo[NET_UDP_MAX];
static adapter105 *current105(void)
{
    return count105 ? adapters105[selected105] : 0;
}
net_state *native_net_state(void)
{
    adapter105 *a = current105();
    return a && a->enabled ? &a->net : 0;
}
/* One active IPv4 default route for the system. Ordinary, more specific
 * routes remain per-adapter. All checks run in the serialized native owner,
 * not in the PE application or the interchangeable network.kmod. */
static u32 default_gateway121(const adapter105 *a)
{
    if (!a || !a->enabled || a->net.state != NET_BOUND)
        return 0;
    const net_state *n = &a->net;
    for (unsigned i = 0; i < 8; i++)
        if (n->routes105[i].gateway && !n->routes105[i].mask && !n->routes105[i].ip)
            return n->routes105[i].gateway;
    return n->gateway;
}
static u32 other_gateway121(const adapter105 *a, u32 *gateway)
{
    *gateway = 0;
    for (u32 i = 0; i < count105; i++)
        if (adapters105[i] != a)
        {
            u32 g = default_gateway121(adapters105[i]);
            if (g)
            {
                *gateway = g;
                return i + 1;
            }
        }
    return 0;
}
static void dhcp_gateway121(adapter105 *a)
{
    u32 other;
    a->dhcp_suppressed121 = 0;
    if (a->net.gateway && other_gateway121(a, &other))
    {
        a->dhcp_suppressed121 = a->net.gateway;
        a->net.gateway = 0;
    }
}
static void reply121(rede_net70 *r, int result)
{
    r->result = result;
    r->length = 0;
    r->reserved[0] = N92_ACK0;
    r->reserved[1] = N92_ACK1;
}
static void nic_values121(adapter105 *a, rede_net70 *r)
{
    net_state *n = &a->net;
    r->state = n->state;
    r->ip = n->state == NET_BOUND ? n->ip : 0;
    r->mask = n->state == NET_BOUND ? n->mask : 0;
    r->gateway = default_gateway121(a);
    r->dns = n->dns_override231 ? n->dns_override231 : n->dns;
    r->port = (n->static105 ? N105_STATIC : 0) | (n->released105 ? N105_RELEASED : 0) |
              (n->state == NET_BOUND && a->dhcp_suppressed121 ? N121_DHCP_SUPPRESSED : 0);
    r->local = other_gateway121(a, &r->rtt);
}
static int nic_request121(rede_net70 *r)
{
    reply121(r, N70_ERROR);
    r->local = r->rtt = 0;
    if (r->handle > 1)
        return 0;
    if (r->peer >= count105 || !adapters105[r->peer]->enabled)
    {
        r->result = N70_OFFLINE;
        return 0;
    }
    adapter105 *a = adapters105[r->peer];
    net_state *n = &a->net;
    if (!r->handle)
    {
        nic_values121(a, r);
        r->result = N70_OK;
        return 0;
    }
    r->local = other_gateway121(a, &r->rtt);
    if (r->gateway && r->local)
    {
        r->result = N121_GATEWAY_CONFLICT;
        return 0;
    }
    /* An unchanged Apply is a no-op, so a DHCP lease or TCP session is not
  * needlessly torn down. A real edit uses the existing static-IP API. */
    if (n->state == NET_BOUND && n->ip == r->ip && n->mask == r->mask &&
        default_gateway121(a) == r->gateway)
    {
        nic_values121(a, r);
        r->result = N70_OK;
        return 0;
    }
    /* Snapshot effective resolver configuration, including GUI DNS overrides.
  * The existing config operation resets the resolver's transport/cache. */
    u32 primary = n->dns, secondary = n->dns_secondary113;
    rede_net70 dns = {0};
    dns.version = REDE_NET70_ABI;
    dns.op = N113_DNS_CONTROL;
    if (!net_request92(n, &dns) && dns.result == N70_OK && dns.reserved[0] == N92_ACK0 &&
        dns.reserved[1] == N92_ACK1 && dns.length == sizeof(rede_dns113))
    {
        rede_dns113 d;
        for (unsigned i = 0; i < sizeof d; i++)
            ((u8 *)&d)[i] = dns.data[i];
        primary = d.primary;
        secondary = d.secondary;
    }
    rede_net70 q = {0};
    q.version = REDE_NET70_ABI;
    q.op = N105_CONFIG;
    q.handle = 1;
    q.ip = r->ip;
    q.mask = r->mask;
    q.gateway = r->gateway;
    q.dns = primary;
    if (net_request92(n, &q) || q.reserved[0] != N92_ACK0 || q.reserved[1] != N92_ACK1)
        return 0;
    if (q.result)
    {
        r->result = q.result;
        return 0;
    }
    n->dns_secondary113 = secondary == primary ? 0 : secondary;
    a->dhcp_suppressed121 = 0;
    nic_values121(a, r);
    r->result = N70_OK;
    return 0;
}
/* New GUI-only complete configuration, no mutation before validation. */
static int dns_address159(u32 ip)
{
    return !ip || ((ip >> 24) > 0 && (ip >> 24) < 224 && (ip >> 24) != 127);
}
static int nic_request159(rede_net70 *r)
{
    reply121(r, N70_ERROR);
    r->local = r->rtt = 0;
    if (r->handle > 2)
        return 0;
    if (r->peer >= count105 || !adapters105[r->peer]->enabled)
    {
        r->result = N70_OFFLINE;
        return 0;
    }
    adapter105 *a = adapters105[r->peer];
    net_state *n = &a->net;
    if (r->handle == 1)
    {
        u32 primary = r->dns, secondary = r->ttl;
        if (!dns_address159(primary) || !dns_address159(secondary) || (!primary && secondary) ||
            (primary && primary == r->ip) ||
            (secondary && (secondary == primary || secondary == r->ip)))
            return 0;
        r->local = other_gateway121(a, &r->rtt);
        if (r->gateway && r->local)
        {
            r->result = N121_GATEWAY_CONFLICT;
            return 0;
        }
        if (!n->static105 || n->ip != r->ip || n->mask != r->mask ||
            default_gateway121(a) != r->gateway ||
            (n->dns_override231 ? n->dns_override231 : n->dns) != primary ||
            (n->dns_override231 ? n->dns_backup231 : n->dns_secondary113) != secondary)
        {
            rede_net70 q = {0};
            q.version = REDE_NET70_ABI;
            q.op = N105_CONFIG;
            q.handle = 1;
            q.ip = r->ip;
            q.mask = r->mask;
            q.gateway = r->gateway;
            q.dns = primary;
            if (net_request92(n, &q) || q.result || q.reserved[0] != N92_ACK0 ||
                q.reserved[1] != N92_ACK1)
                return 0;
            n->dns_secondary113 = secondary;
            a->dhcp_suppressed121 = 0;
        }
    }
    else if (r->handle == 2 && (n->static105 || n->released105))
    {
        rede_net70 q = {0};
        q.version = REDE_NET70_ABI;
        q.op = N105_CONFIG;
        q.handle = 2;
        if (net_request92(n, &q) || q.result || q.reserved[0] != N92_ACK0 ||
            q.reserved[1] != N92_ACK1)
            return 0;
        a->dhcp_suppressed121 = 0;
    }
    nic_values121(a, r);
    r->ttl = n->dns_override231 ? n->dns_backup231 : n->dns_secondary113;
    r->result = N70_OK;
    return 0;
}
static void log(const char *s)
{
    while (*s)
    {
        u8 c = (u8)*s++;
        __asm__ volatile("outb %0,$0xe9" ::"a"(c));
    }
}
static void decimal(u32 n)
{
    char b[10];
    u32 i = 0;
    do
    {
        b[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i)
    {
        u8 c = (u8)b[--i];
        __asm__ volatile("outb %0,$0xe9" ::"a"(c));
    }
}
static void address(u32 ip)
{
    for (u32 i = 0; i < 4; i++)
    {
        decimal((ip >> (24 - 8 * i)) & 255);
        if (i != 3)
            log(".");
    }
    log("\n");
}
static int tx(void *ctx, const u8 *f, u32 n)
{
    adapter105 *a = ctx;
    return driver105 ? driver105->send(&a->nic, f, n) : rtl8139_send(&a->nic, f, n);
}
static void event(void *ctx, int e, u32 n)
{
    adapter105 *a = ctx;
    switch (e)
    {
    case NET_EV_BOUND:
        dhcp_gateway121(a);
        restore_routes231(a);
        if (a->dhcp_suppressed121)
            log("NET121 DHCP DEFAULT GATEWAY SUPPRESSED\n");
        log("NET30 DHCP BOUND ");
        address(n);
        log("NET30 GATEWAY ");
        address(a->net.gateway);
        log("NET30 DNS ");
        address(a->net.dns);
        break;
    case NET_EV_GATEWAY:
        log("NET30 ARP GATEWAY OK\n");
        break;
    case NET_EV_PING:
        log("NET30 ICMP ECHO REPLY\n");
        break;
    case NET_EV_LOST:
        log("NET30 DHCP REACQUIRE\n");
        break;
    default:
        break;
    }
}
static u32 failure105(int r)
{
    log(r == -1   ? "NET30 RTL8139 NOT FOUND\n"
        : r == -2 ? "NET30 DMA RAM UNAVAILABLE\n"
        : r == -4 ? "NET92 RTL8139 INVALID IO BAR\n"
                  : "NET30 RTL8139 INIT ERROR\n");
    return r == -1 ? N92_NIC_MISSING : r == -2 ? N92_NIC_DMA : r == -4 ? N92_NIC_BAR : N92_NIC_INIT;
}
int native_net_start(u32 now)
{
    (void)now;
    count105 = selected105 = 0;
    ping_nic231 = dns_nic231 = 0;
    legacy_nic105.pci = 0xffffffffu;
    legacy_status105 = failure105(-2);
    return -2;
}
int native_net_start105(u32 now, u32 (*alloc)(u32), int (*release)(u32, u32))
{
    if (!alloc || !release)
        return native_net_start(now);
    const u32 pages =
        (RTL105_DMA_BYTES + sizeof(adapter105) + sizeof(net_capture105) + 4095u) / 4096u;
    u32 after = 0xffffffffu;
    count105 = selected105 = 0;
    ping_nic231 = dns_nic231 = 0;
    legacy_status105 = N92_NIC_MISSING;
    legacy_nic105.pci = 0xffffffffu;
    while (count105 < MAX_ADAPTERS105)
    {
        u32 pci = 0xffffffffu, bar = 0;
        int r = rtl8139_next105(after, &pci, &bar);
        if (r)
        {
            if (!count105 && legacy_status105 == N92_NIC_MISSING)
            {
                legacy_nic105.pci = pci;
                legacy_nic105.bar = bar;
                legacy_status105 = failure105(r);
                return r;
            }
            break;
        }
        after = pci;
        u32 mem = alloc(pages);
        if (!mem)
        {
            if (!count105)
                legacy_status105 = failure105(-2);
            break;
        }
        adapter105 *a = (adapter105 *)(uintptr_t)(mem + RTL105_DMA_BYTES);
        a->nic = (rtl8139){0};
        r = rtl8139_init_at105(&a->nic, pci, bar, mem);
        if (r)
        {
            legacy_status105 = failure105(r);
            legacy_nic105 = a->nic;
            release(mem, pages);
            continue;
        }
        net_init(&a->net, a->nic.mac, tx, event, a, now);
        a->net.egress231 = egress231;
        for (unsigned j = 0; j < 8; j++)
            a->saved_routes231[j] = (rede_route105){0};
        a->echo_socket = net_udp_bind(&a->net, 7000);
        a->enabled = 1;
        a->status = N92_NIC_READY;
        a->dhcp_suppressed121 = 0;
        log("NET30 RTL8139 READY\n");
        a->net.capture105 = (net_capture105 *)(a + 1);
        a->net.capture105->count = 0;
        a->net.capture105->enabled = 0;
        adapters105[count105++] = a;
    }
    return count105 ? 0 : -1;
}
int native_net_poll(u32 now)
{
    int live = 0;
    for (u32 i = 0; i < count105; i++)
    {
        adapter105 *a = adapters105[i];
        if (!a->enabled)
            continue;
        net_state *n = &a->net;
        n->now = now;
        for (u32 j = 0; j < 16; j++)
        {
            u32 len;
            int r = driver105 ? driver105->recv(&a->nic, receive, sizeof receive, &len)
                              : rtl8139_recv(&a->nic, receive, sizeof receive, &len);
            if (!r)
                break;
            if (r == -2)
            {
                a->enabled = 0;
                a->net.state = NET_DOWN;
                a->status = N92_NIC_LOST;
                log("NET30 DEVICE ERROR\n");
                break;
            }
            if (r == 1)
                net_input92(n, receive, len);
        }
        if (!a->enabled)
            continue;
        live = 1;
        net_tick92(n, now);
        if (a->echo_socket > 0 && n->state == NET_BOUND)
        {
            u32 peer;
            u16 port;
            int len = net_udp_recv(n, a->echo_socket, &peer, &port, echo, sizeof echo);
            if (len >= 0 && ((peer ^ n->ip) & n->mask) == 0 &&
                !net_udp_send(n, a->echo_socket, peer, port, echo, (u32)len))
                log("NET30 UDP ECHO OK\n");
        }
    }
    promote231();
    return live ? 0 : -1;
}
/* For new IPv4 flows choose the NIC by local address, longest
 * connected/static route, then the single default route. Loopback is
 * delivered to an actual local listener; prefer the selected interface. */
static int bound127(unsigned i)
{
    return i < count105 && adapters105[i]->enabled && adapters105[i]->net.state == NET_BOUND;
}
static int listening127(net_state *n, u32 port)
{
    for (unsigned j = 0; j < NET_TCP_LISTEN71; j++)
        if (n->listen71[j] && n->listen71[j] == port)
            return 1;
    return 0;
}
static int adapter127(u32 ip, u32 port)
{
    if (ip == 0x7f000001u)
    {
        if (bound127(selected105) && listening127(&adapters105[selected105]->net, port))
            return (int)selected105;
        for (unsigned i = 0; i < count105; i++)
            if (bound127(i) && listening127(&adapters105[i]->net, port))
                return (int)i;
        if (bound127(selected105))
            return (int)selected105;
        for (unsigned i = 0; i < count105; i++)
            if (bound127(i))
                return (int)i;
        return -1;
    }
    for (unsigned i = 0; i < count105; i++)
        if (bound127(i) && adapters105[i]->net.ip == ip)
            return (int)i;
    int best = -1;
    u32 mask = 0;
    for (unsigned i = 0; i < count105; i++)
        if (bound127(i))
        {
            net_state *n = &adapters105[i]->net;
            if (!((ip ^ n->ip) & n->mask) &&
                (best < 0 || n->mask > mask || (n->mask == mask && i == selected105)))
            {
                best = (int)i;
                mask = n->mask;
            }
            for (unsigned j = 0; j < 8; j++)
                if (n->routes105[j].gateway && (ip & n->routes105[j].mask) == n->routes105[j].ip &&
                    (best < 0 || n->routes105[j].mask > mask ||
                     (n->routes105[j].mask == mask && i == selected105)))
                {
                    best = (int)i;
                    mask = n->routes105[j].mask;
                }
            if (best < 0 && default_gateway121(adapters105[i]))
                best = (int)i;
        }
    return best;
}
#include "routing231.inc"
/* TCP handles include their owning adapter. The supervisor validates the
 * complete handle against the calling process on all subsequent requests. */
int native_net_request70(rede_net70 *r)
{
    adapter105 *a = current105();
    if (!r || r->version != REDE_NET70_ABI || r->length > REDE_NET70_DATA)
        return -1;
    if (r->op >= N231_UDP_OPEN && r->op <= N231_UDP_CLOSE)
        return datagram231(r);
    if (r->op == N231_PROFILE)
        return profile231(r);
    if (r->op == N121_NIC_CONFIG || r->op == N159_NIC_CONFIG)
    {
        int rc = r->op == N121_NIC_CONFIG ? nic_request121(r) : nic_request159(r);
        if (!rc && !r->result && r->handle)
            restore_routes231(adapters105[r->peer]);
        return rc;
    }
    if ((r->op >= N70_PING_START && r->op <= N70_PING_CANCEL) ||
        (r->op >= N70_DNS_START && r->op <= N70_DNS_CANCEL))
        return diagnostic_request231(r);
    if ((r->op == N70_INFO || r->op == N105_STATS) && r->state == N231_DEST)
        return net_request92(egress231(r->peer), r);
    if ((r->op == N70_INFO || (r->op == N113_DNS_CONTROL && !r->handle)) &&
        r->state == N231_RESOLVER)
    {
        net_state *owner = resolver231(r->peer);
        int rc = net_request92(owner, r);
        /* NSLOOKUP measures deltas across retries. The primary and secondary
         * DNS servers can be reached through different adapters. */
        if (!rc && !r->result && r->op == N113_DNS_CONTROL && r->length == sizeof(rede_dns113))
        {
            rede_dns113 d;
            for (unsigned j = 0; j < sizeof d; j++)
                ((u8 *)&d)[j] = r->data[j];
            for (unsigned i = 0; i < count105; i++)
            {
                net_state *n = &adapters105[i]->net;
                if (n == owner)
                    continue;
                d.wire_rx += n->dns_wire_rx113;
                d.wire_drop += n->dns_wire_drop113;
                d.wire_checksum += n->dns_wire_checksum113;
                d.wire_oversize += n->dns_wire_oversize113;
            }
            for (unsigned j = 0; j < sizeof d; j++)
                r->data[j] = ((u8 *)&d)[j];
        }
        return rc;
    }
    if ((r->op == N105_ROUTE || r->op == N105_ARP) && !r->handle && r->local)
    {
        if (r->local > count105 || !adapters105[r->local - 1]->enabled)
        {
            reply121(r, N70_OFFLINE);
            return 0;
        }
        return net_request92(&adapters105[r->local - 1]->net, r);
    }
    if (r->op == N105_ADAPTERS && r->version == REDE_NET70_ABI && r->length <= REDE_NET70_DATA)
    {
        r->result = N70_ERROR;
        r->reserved[0] = N92_ACK0;
        r->reserved[1] = N92_ACK1;
        r->length = 0;
        if (r->handle == 1)
        {
            if (r->peer >= count105 || !adapters105[r->peer]->enabled)
                return 0;
            rede_net70 q = {0};
            q.version = REDE_NET70_ABI;
            q.op = N70_RESET;
            net_request92(native_net_state(), &q);
            selected105 = r->peer;
        }
        else if (!r->handle)
        {
            for (u32 i = 0; i < count105; i++)
            {
                adapter105 *b = adapters105[i];
                if (b->enabled)
                    r->now = b->net.now;
                rede_adapter105 v = {i,
                                     b->nic.pci,
                                     b->status,
                                     b->net.state,
                                     b->net.ip,
                                     b->net.mask,
                                     default_gateway121(b),
                                     b->net.dns_override231 ? b->net.dns_override231 : b->net.dns,
                                     b->nic.dma,
                                     {0},
                                     {0}};
                for (u32 j = 0; j < 6; j++)
                    v.mac[j] = b->nic.mac[j];
                for (u32 j = 0; j < sizeof v; j++)
                    r->data[r->length++] = ((u8 *)&v)[j];
            }
        }
        else
            return 0;
        r->state = selected105;
        r->local = driver105 != 0;
        r->result = 0;
        return 0;
    }
    if (r->op == N127_TCP_DIAG)
    {
        reply121(r, N70_OFFLINE);
        if (r->peer >= count105)
            return 0;
        adapter105 *b = adapters105[r->peer];
        net_state *n = &b->net;
        rede_tcp127 d = {n->syn_rx127,
                         n->synack_tx127,
                         n->wire_established127,
                         n->no_listener127,
                         n->bad_tcp127,
                         n->local_connect127,
                         n->local_refused127,
                         n->accept_count127,
                         n->route_wait127,
                         n->timeout127,
                         n->rx,
                         n->tx_count,
                         n->dropped,
                         b->nic.errors};
        r->ip = n->ip;
        r->length = sizeof d;
        for (unsigned j = 0; j < sizeof d; j++)
            r->data[j] = ((u8 *)&d)[j];
        r->result = N70_OK;
        return 0;
    }
    if (r->op == N105_STATS && (r->handle >> 16))
    {
        u32 tag = r->handle >> 16;
        r->handle &= 65535u;
        return net_request92(
            tag <= count105 && adapters105[tag - 1]->enabled ? &adapters105[tag - 1]->net : 0, r);
    }
    if (r->op == N70_TCP_CONNECT && !r->handle)
    {
        int i = adapter127(r->peer, r->port);
        if (i < 0)
        {
            reply121(r, N127_NO_ROUTE);
            return 0;
        }
        r->handle = ((u32)i + 1) << 16;
    }
    if (r->op == N70_RESET && count105)
    {
        ping_nic231 = dns_nic231 = 0;
        for (u32 i = 0; i < count105; i++)
        {
            net_state *n = &adapters105[i]->net;
            for (unsigned j = 0; j < NET_SOCKETS; j++)
                if (n->sockets[j].target231)
                    net_udp_close(n, (int)j + 1);
            net_request92(n, r);
        }
        return 0;
    }
    if (r->op >= N70_TCP_CONNECT && r->op <= N70_TCP_ABORT && r->handle > 65535u)
    {
        u32 tag = r->handle >> 16;
        r->handle &= 65535u;
        a = tag <= count105 ? adapters105[tag - 1] : 0;
        int rc = net_request92(a && (a->enabled || r->op == N70_TCP_ABORT) ? &a->net : 0, r);
        if (!rc && !r->result &&
            (r->op == N70_TCP_LISTEN || r->op == N70_TCP_ACCEPT || r->op == N70_TCP_CONNECT))
            r->handle |= tag << 16;
        return rc;
    }
    /* The legacy IPCONFIG and ROUTE commands cannot bypass the policy. */
    if (a && a->enabled && r->handle == 1 && r->gateway &&
        (r->op == N105_CONFIG || (r->op == N105_ROUTE && !r->ip && !r->mask)))
    {
        r->local = other_gateway121(a, &r->rtt);
        if (r->local || (r->op == N105_ROUTE && a->net.gateway))
        {
            reply121(r, N121_GATEWAY_CONFLICT);
            return 0;
        }
    }
    int rc = net_request92(native_net_state(), r);
    if (!rc && a && r->result == N70_OK && r->op == N105_CONFIG)
    {
        a->dhcp_suppressed121 = 0;
        restore_routes231(a);
    }
    if (!rc && a && !r->result && r->op == N105_ROUTE && r->handle)
        for (unsigned i = 0; i < 8; i++)
            a->saved_routes231[i] = (rede_route105){a->net.routes105[i].ip,
                a->net.routes105[i].mask, a->net.routes105[i].gateway};
    if (!rc && r->op == N70_INFO)
    {
        rtl8139 *d = a ? &a->nic : &legacy_nic105;
        r->handle = a ? a->status : legacy_status105;
        r->gateway = default_gateway121(a);
        rede_net_diag92 v = {N92_DIAG_VERSION, r->handle ? d->pci : N92_PCI_NONE, d->bar, d->errors,
                             (u32)net_module_active92()};
        r->length = sizeof v;
        for (u32 i = 0; i < sizeof v; i++)
            r->data[i] = ((const u8 *)&v)[i];
    }
    return rc;
}
int native_net_bind92(const net_service91 *s)
{
    return net_bind92(s, native_net_state());
}
int native_net_bind_driver105(const rtl_service105 *s)
{
    if (s && (s->size < sizeof(*s) || s->abi != RTL105_SERVICE_ABI ||
              s->version != RTL105_SERVICE_VERSION || s->state_size != sizeof(rtl8139) ||
              !s->send || !s->recv || !s->next || !s->init))
        return -1;
    driver105 = s;
    return 0;
}
