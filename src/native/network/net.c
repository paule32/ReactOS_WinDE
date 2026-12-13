#include "net.h"
/* One diagnostic ICMP request, serviced by the existing idle network poll. */
static u32 ping_deadline, ping_peer, ping_timeout;
static int ping_phase;
#ifdef REDE_NET105_MINIMAL
static net_state *dns_wire231;
static u32 dns_deadline, dns_server231;
static u16 dns_id;
static int dns_socket, dns_phase;
static char dns_host[254];
#endif
static int due70(u32 a, u32 b)
{
    return (int32_t)(a - b) >= 0;
}
static int valid70(u32 ip)
{
    return ip && ip != 0xffffffffu && (ip >> 24) > 0 && (ip >> 24) < 224 &&
           ((ip >> 24) != 127 || ip == 0x7f000001u);
}
static void cancel70(net_state *s)
{
    if (s)
        net_ping_cancel(s);
    ping_phase = 0;
    ping_peer = 0;
}
#ifdef REDE_NET105_MINIMAL
static void dns_cancel70(net_state *s)
{
    (void)s;
    if (dns_wire231 && dns_socket > 0)
        net_udp_close(dns_wire231, dns_socket);
    dns_wire231 = 0;
    dns_socket = dns_phase = 0;
}
static int dns70(net_state *s, rede_net70 *r)
{
    if (r->op == N70_DNS_CANCEL)
    {
        dns_cancel70(s);
        return 0;
    }
    if (!s || s->state != NET_BOUND || (!s->dns && !s->dns_override231))
    {
        dns_cancel70(s);
        return N70_OFFLINE;
    }
    u8 q[272];
    if (r->op == N70_DNS_START)
    {
        if (dns_phase || r->peer || r->state || !r->length || r->length >= sizeof dns_host)
            return N70_ERROR;
        for (u32 i = 0; i < r->length; i++)
        {
            if (!r->data[i])
                return N70_ERROR;
            dns_host[i] = (char)r->data[i];
        }
        dns_host[r->length] = 0;
        dns_server231 = s->dns_override231 ? s->dns_override231 : s->dns;
        dns_id = (u16)(s->now ^ s->xid ^ s->ident);
        if (net_dns_query(q, sizeof q, dns_id, dns_host) < 0)
            return N70_ERROR;
        for (unsigned i = 0; i < 8; i++)
        {
            int h = net_udp_open231(s, dns_server231, (u16)(49152u + ((s->now + i) & 0x3fffu)), &dns_wire231);
            if (h > 0)
            {
                dns_socket = h;
                break;
            }
        }
        if (!dns_socket)
            return N70_ERROR;
        dns_phase = 1;
        dns_deadline = s->now + 300;
        return 0;
    }
    if (!dns_phase)
        return N70_ERROR;
    int qn = net_dns_query(q, sizeof q, dns_id, dns_host);
    if (qn < 0 || due70(s->now, dns_deadline))
    {
        dns_cancel70(s);
        return N70_TIMEOUT;
    }
    if (dns_phase == 1)
    {
        int rc = net_udp_send(dns_wire231, dns_socket, dns_server231, 53, q, (u32)qn);
        if (!rc)
        {
            dns_phase = 2;
            dns_deadline = s->now + 300;
        }
        else if (rc != -2)
        {
            dns_cancel70(s);
            return N70_ERROR;
        }
    }
    else
    {
        u8 b[NET_UDP_MAX];
        u32 peer, ip;
        u16 port;
        int n = net_udp_recv(dns_wire231, dns_socket, &peer, &port, b, sizeof b);
        if (n >= qn && peer == dns_server231 && port == 53)
        {
            int match = 1;
            for (int i = 12; i < qn; i++)
            {
                u8 a = b[i], v = q[i];
                if (a >= 'A' && a <= 'Z')
                    a += 32;
                if (v >= 'A' && v <= 'Z')
                    v += 32;
                if (a != v)
                {
                    match = 0;
                    break;
                }
            }
            if (match && !net_dns_answer(b, (u32)n, dns_id, &ip) && valid70(ip) &&
                (ip >> 24) != 127)
            {
                r->peer = ip;
                r->state = N113_DNS_REPLY;
                r->dns = dns_server231;
                dns_cancel70(s);
                return 0;
            }
        }
    }
    return N70_AGAIN;
}
#else
#include "dns.inc"
#endif
int net_request70(net_state *s, rede_net70 *r)
{
    if (!r || r->version != REDE_NET70_ABI || r->length > REDE_NET70_DATA)
        return -1;
    r->result = N70_ERROR;
    r->reserved[0] = N92_ACK0;
    r->reserved[1] = N92_ACK1;
    if (r->op == N70_INFO)
    {
        r->length = 0;
        r->ip = r->mask = r->gateway = r->dns = r->now = r->state = 0;
        r->handle = s ? N92_NIC_READY : N92_NIC_UNKNOWN;
        r->port = r->local = r->peer = r->rtt = r->ttl = 0;
        for (unsigned i = 0; i < 6; i++)
            r->mac[i] = 0;
        if (s)
        {
            r->now = s->now;
            r->state = s->state;
            r->port = s->diag_tx_count;
            r->local = s->diag_rx_count;
            r->peer = s->rx;
            r->rtt = s->tx_count;
            r->ttl = s->dropped;
            for (unsigned i = 0; i < 6; i++)
                r->mac[i] = s->mac[i];
            if (s->state == NET_BOUND)
            {
                r->ip = s->ip;
                r->mask = s->mask;
                r->gateway = s->gateway;
                r->dns = s->dns_override231 ? s->dns_override231 : s->dns;
            }
        }
        r->result = s ? N70_OK : N70_OFFLINE;
        return 0;
    }
    /* IPv4 configuration is also available on the native fallback. */
    if (r->op == N105_CONFIG)
    {
        if (!s)
        {
            r->result = N70_OFFLINE;
            return 0;
        }
        r->length = 0;
        if (r->handle > 2)
            return 0;
        if (r->handle == 1)
        {
            if (net_config105(s, r->ip, r->mask, r->gateway, r->dns))
                return 0;
            s->dns_override231 = s->dns_backup231 = 0;
        }
        else
            r->state = (u32)net_dhcp105(s, r->handle == 2);
        cancel70(s);
        dns_cancel70(s);
        r->result = N70_OK;
        return 0;
    }
    if (r->op == N105_STATS)
    {
        if (!s)
        {
            r->result = N70_OFFLINE;
            return 0;
        }
        r->length = 0;
        r->state = (s->static105 ? N105_STATIC : 0) | (s->released105 ? N105_RELEASED : 0);
        r->ip = s->ip;
        r->dns = s->dns_override231 ? s->dns_override231 : s->dns;
        r->port = s->diag_seq;
        r->peer = s->diag_peer;
        r->ttl = s->diag_ttl;
        r->rtt = s->diag_rtt;
        r->local = s->diag_hop;
        const unsigned end = 1 + NET_TCP_EXTRA71 + NET_TCP_LISTEN71 + NET_SOCKETS;
        unsigned i = r->handle;
        if (i > end)
            return 0;
        while (i < end && r->length + 24 <= sizeof r->data)
        {
            u32 a[6];
            if (i <= NET_TCP_EXTRA71)
            {
                net_tcp *t = i ? &s->tcp_extra71[i - 1] : &s->tcp;
                a[0] = 1;
                a[1] = i;
                a[2] = t->state;
                a[3] = t->local;
                a[4] = t->peer;
                a[5] = t->remote;
            }
            else if (i <= NET_TCP_EXTRA71 + NET_TCP_LISTEN71)
            {
                unsigned k = i - 1 - NET_TCP_EXTRA71;
                a[0] = 3;
                a[1] = k;
                a[2] = s->listen71[k] != 0;
                a[3] = s->listen71[k];
                a[4] = a[5] = 0;
            }
            else
            {
                unsigned k = i - 1 - NET_TCP_EXTRA71 - NET_TCP_LISTEN71;
                net_socket *t = &s->sockets[k];
                a[0] = 2;
                a[1] = k;
                a[2] = t->port != 0;
                a[3] = t->port;
                a[4] = t->peer;
                a[5] = t->peer_port;
            }
            i++;
            if (!a[2])
                continue;
            for (unsigned j = 0; j < sizeof a; j++)
                r->data[r->length++] = ((u8 *)a)[j];
        }
        r->handle = i < end ? i : 0;
        r->result = N70_OK;
        return 0;
    }

 #ifndef REDE_NET105_MINIMAL
    if (r->op == N113_DNS_CONTROL)
    {
        r->result = dns_control113(s, r);
        return 0;
    }
    if (r->op >= N105_ARP && r->op <= N105_CAPTURE)
    {
        if (!s)
        {
            r->result = N70_OFFLINE;
            return 0;
        }
        r->length = 0;
        switch (r->op)
        {
        case N105_ARP:
            if (r->handle == 1)
            {
                for (unsigned i = 0; i < NET_ARP_SLOTS; i++)
                    s->arp[i].ip = 0;
            }
            else if (r->handle == 0)
            {
                for (unsigned i = 0; i < NET_ARP_SLOTS; i++)
                    if (s->arp[i].ip && !due70(s->now, s->arp[i].expires))
                    {
                        rede_arp105 a = {0};
                        a.ip = s->arp[i].ip;
                        a.expires = s->arp[i].expires - s->now;
                        for (unsigned j = 0; j < 6; j++)
                            a.mac[j] = s->arp[i].mac[j];
                        for (unsigned j = 0; j < sizeof a; j++)
                            r->data[r->length++] = ((u8 *)&a)[j];
                    }
            }
            else
                return 0;
            break;
        case N105_ROUTE:
            if (r->handle)
            {
                if (r->handle > 2 || net_route105(s, r->ip, r->mask, r->gateway, r->handle == 2))
                    return 0;
            }
            else
            {
                r->ip = s->ip;
                r->mask = s->mask;
                r->gateway = s->gateway;
                r->state = s->state;
                for (unsigned i = 0; i < 8; i++)
                    if (s->routes105[i].gateway)
                    {
                        rede_route105 a = {s->routes105[i].ip, s->routes105[i].mask,
                                           s->routes105[i].gateway};
                        for (unsigned j = 0; j < sizeof a; j++)
                            r->data[r->length++] = ((u8 *)&a)[j];
                    }
            }
            break;

        case N105_CAPTURE:
        {
            net_capture105 *c = s->capture105;
            if (!c)
                return 0;
            if (r->handle == 1)
            {
                c->count = 0;
                c->enabled = 1;
            }
            else if (r->handle == 2)
            {
                c->enabled = 0;
            }
            else if (!r->handle)
            {
                r->state = c->count;
                r->local = c->enabled;
            }
            else if (r->handle == 3 && !c->enabled && r->peer < c->count &&
                     r->port < c->len[r->peer])
            {
                r->now = c->time[r->peer];
                r->local = c->len[r->peer];
                u32 n = r->local - r->port;
                if (n > sizeof r->data)
                    n = sizeof r->data;
                for (u32 i = 0; i < n; i++)
                    r->data[i] = c->frames[r->peer][r->port + i];
                r->length = n;
            }
            else
                return 0;
            break;
        }
        }
        r->result = 0;
        return 0;
    }
#endif
    if (r->op == N70_RESET)
    {
        cancel70(s);
        dns_cancel70(s);
        if (s)
        {
            for (unsigned i = 1; i <= NET_TCP_EXTRA71; i++)
                net_tcp_abort71(s, (int)i);
            for (unsigned i = 0; i < NET_TCP_LISTEN71; i++)
                net_tcp_abort71(s, (int)i + 0x101);
        }
        r->result = 0;
        return 0;
    }
    if (r->op >= N70_DNS_START && r->op <= N70_DNS_CANCEL)
    {
        r->result = dns70(s, r);
        return 0;
    }
    if (r->op >= N70_TCP_CONNECT && r->op <= N70_TCP_ABORT)
    {
        if (!s || (s->state != NET_BOUND && r->op != N70_TCP_ABORT))
        {
            r->result = N70_OFFLINE;
            return 0;
        }
        if (r->port > 65535 || r->local > 65535 || r->handle > 0x100u + NET_TCP_LISTEN71)
            return 0;
        int h = (int)r->handle, rc = -1;
        switch (r->op)
        {
        case N70_TCP_CONNECT:
            if (r->local)
                rc = net_tcp_connect71(s, (u16)r->local, r->peer, (u16)r->port);
            else
                for (unsigned i = 0; i < 16; i++)
                {
                    rc = net_tcp_connect71(s,
                                           (u16)(49152u + ((s->now + s->sequence71 + i) & 0x3fffu)),
                                           r->peer, (u16)r->port);
                    if (rc != -1)
                        break;
                }
            if (rc > 0)
            {
                r->handle = (u32)rc;
                rc = 0;
            }
            break;
        case N70_TCP_LISTEN:
            rc = net_tcp_listen71(s, (u16)r->port);
            if (rc > 0)
            {
                r->handle = (u32)rc;
                rc = 0;
            }
            break;
        case N70_TCP_ACCEPT:
        {
            u16 port;
            rc = net_tcp_accept71(s, h, &r->peer, &port);
            if (rc > 0)
            {
                r->handle = (u32)rc;
                r->port = port;
                rc = 0;
            }
            break;
        }
        case N70_TCP_STATUS:
            rc = net_tcp_status71(s, h);
            if (rc >= 0)
            {
                r->state = (u32)rc;
                rc = 0;
            }
            break;
        case N70_TCP_SEND:
            rc = net_tcp_send71(s, h, r->data, r->length);
            break;
        case N70_TCP_RECV:
            rc = net_tcp_recv71(s, h, r->data, r->length);
            break;
        case N70_TCP_CLOSE:
            rc = net_tcp_close71(s, h);
            break;
        case N70_TCP_ABORT:
            rc = net_tcp_abort71(s, h);
            break;
        }
        r->result = rc;
        return 0;
    }
    if (r->op == N70_PING_CANCEL)
    {
        cancel70(s);
        r->result = 0;
        return 0;
    }
    if (r->op == N70_PING_START)
    {
#ifdef REDE_NET105_MINIMAL
        if (r->state & N105_TRACE)
            return 0;
#endif
        if (ping_phase || !valid70(r->peer) || r->ttl > 255 || r->rtt > 6000)
            return 0;
        if (r->peer == 0x7f000001u || (s && s->state == NET_BOUND && s->ip == r->peer))
        {
            ping_peer = r->peer;
            ping_phase = 3;
            r->result = 0;
            return 0;
        }
        if (!s || s->state != NET_BOUND)
        {
            r->result = N70_OFFLINE;
            return 0;
        }
        net_ping_cancel(s);
        s->diag_out_ttl = (u8)r->ttl;
        s->diag_trace = (r->state & N105_TRACE) != 0;
        s->diag_hop = s->diag_ttl = s->diag_rtt = 0;
        ping_timeout = r->rtt ? r->rtt : 100;
        s->diag_limit = ping_timeout;
        ping_peer = r->peer;
        ping_phase = 1;
        ping_deadline = s->now + 300;
        r->result = 0;
        return 0;
    }
    if (r->op == N70_PING_POLL)
    {
        r->peer = ping_peer;
        r->ttl = r->rtt = 0;
        r->state = ping_phase == 2 ? N92_SENT : 0;
        if (!ping_phase)
            return 0;
        if (ping_phase == 3)
        {
            if (ping_peer != 0x7f000001u && (!s || s->state != NET_BOUND || s->ip != ping_peer))
            {
                cancel70(s);
                r->result = N70_OFFLINE;
                return 0;
            }
            r->ttl = 64;
            r->state = N92_SENT | N92_REPLY | N92_LOCAL;
            r->result = 0;
            cancel70(s);
            return 0;
        }
        if (!s || s->state != NET_BOUND)
        {
            cancel70(s);
            r->result = N70_OFFLINE;
            return 0;
        }
        if (ping_phase == 1)
        {
            int rc = net_ping_query(s, ping_peer);
            if (!rc)
            {
                ping_phase = 2;
                r->state = N92_SENT;
                ping_deadline = s->now + ping_timeout;
            }
            else if (rc != -2 || due70(s->now, ping_deadline))
            {
                cancel70(s);
                r->result = rc == -2 ? N70_TIMEOUT : N70_ERROR;
                return 0;
            }
        }
        else
        {
            u8 ttl;
            if (net_ping_result_for(s, ping_peer, &r->rtt, &ttl))
            {
                r->ttl = ttl;
                r->state = N92_SENT | (s->diag_hop ? N105_HOP : N92_REPLY);
                r->ip = s->diag_hop ? s->diag_hop : ping_peer;
                r->result = 0;
                cancel70(s);
                return 0;
            }
            if (due70(s->now, ping_deadline))
            {
                cancel70(s);
                r->result = N70_TIMEOUT;
                return 0;
            }
        }
        r->result = N70_AGAIN;
        return 0;
    }
    return 0;
}
