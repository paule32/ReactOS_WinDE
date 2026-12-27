#include "network.h"
/* Small bounded IPv4 host stack; no packet allocation in the receive path. */
static void zero(void *p, u32 n)
{
    u8 *d = p;
    while (n--)
        *d++ = 0;
}
static void cp(void *p, const void *q, u32 n)
{
    u8 *d = p;
    const u8 *s = q;
    while (n--)
        *d++ = *s++;
}
static int eq(const void *p, const void *q, u32 n)
{
    const u8 *a = p, *b = q;
    while (n--)
        if (*a++ != *b++)
            return 0;
    return 1;
}
static u16 r16(const u8 *p)
{
    return (u16)((u16)p[0] * 256 + p[1]);
}
static u32 r32(const u8 *p)
{
    return ((u32)r16(p) << 16) | r16(p + 2);
}
static void w16(u8 *p, u16 v)
{
    p[0] = (u8)(v >> 8);
    p[1] = (u8)v;
}
static void w32(u8 *p, u32 v)
{
    w16(p, (u16)(v >> 16));
    w16(p + 2, (u16)v);
}
static u32 sum(u32 s, const u8 *p, u32 n)
{
    while (n >= 2)
    {
        s += r16(p);
        p += 2;
        n -= 2;
    }
    if (n)
        s += (u32)*p << 8;
    return s;
}
static u16 finish(u32 s)
{
    while (s >> 16)
        s = (s & 65535) + (s >> 16);
    return (u16)~s;
}
u16 net_checksum(const void *p, u32 n)
{
    return finish(sum(0, p, n));
}
static u16 transport(u32 src, u32 dst, u8 proto, const u8 *p, u32 n)
{
    u32 s = (src >> 16) + (src & 65535) + (dst >> 16) + (dst & 65535) + proto + n;
    return finish(sum(s, p, n));
}
static int due(u32 now, u32 deadline)
{
    return (int32_t)(now - deadline) >= 0;
}
static int unicast(u32 ip)
{
    return ip && ip != 0xffffffffu && (ip >> 24) < 224 && (ip >> 24) != 127 && (ip >> 24) != 0;
}
static int mac_ok(const u8 *m)
{
    static const u8 z[6] = {0};
    return !(m[0] & 1) && !eq(m, z, 6);
}
static const u8 broadcast[6] = {255, 255, 255, 255, 255, 255};
static void event(net_state *s, int e, u32 n)
{
    if (s->event)
        s->event(s->opaque, e, n);
}
static void capture105(net_state *s, const u8 *f, u32 n)
{
    net_capture105 *c = s->capture105;
    if (!c || !c->enabled || c->count >= 8 || !f || n < 14 || n > NET_FRAME)
        return;
    u32 i = c->count++;
    cp(c->frames[i], f, n);
    c->len[i] = n;
    c->time[i] = s->now;
}
static int emit(net_state *s, const u8 *mac, u16 type, u32 bytes)
{
    u8 *f = s->frame;
    if (bytes > NET_MTU)
        return -1;
    cp(f, mac, 6);
    cp(f + 6, s->mac, 6);
    w16(f + 12, type);
    u32 len = bytes + 14;
    if (len < 60)
    {
        zero(f + len, 60 - len);
        len = 60;
    }
    int r = s->tx(s->opaque, f, len);
    if (!r)
    {
        s->tx_count++;
        capture105(s, f, len);
    }
    return r ? -1 : 0;
}
static net_neighbor *lookup(net_state *s, u32 ip)
{
    for (u32 i = 0; i < NET_ARP_SLOTS; i++)
        if (s->arp[i].ip == ip && !due(s->now, s->arp[i].expires))
            return &s->arp[i];
    return 0;
}
static void learn(net_state *s, u32 ip, const u8 *mac)
{
    if (!unicast(ip) || !mac_ok(mac) || ip == s->ip)
        return;
    net_neighbor *n = lookup(s, ip);
    if (!n)
    {
        n = &s->arp[0];
        for (u32 i = 0; i < NET_ARP_SLOTS; i++)
        {
            net_neighbor *c = &s->arp[i];
            if (!c->ip || due(s->now, c->expires))
            {
                n = c;
                break;
            }
            if ((int32_t)(c->expires - n->expires) < 0)
                n = c;
        }
    }
    n->ip = ip;
    n->expires = s->now + 6000;
    cp(n->mac, mac, 6);
}
static int arp_send(net_state *s, u16 op, u32 target, const u8 *mac)
{
    u8 *p = s->frame + 14;
    w16(p, 1);
    w16(p + 2, 0x0800);
    p[4] = 6;
    p[5] = 4;
    w16(p + 6, op);
    cp(p + 8, s->mac, 6);
    w32(p + 14, s->ip);
    if (op == 1)
        zero(p + 18, 6);
    else
        cp(p + 18, mac, 6);
    w32(p + 24, target);
    return emit(s, mac, 0x0806, 28);
}
static int route(net_state *s, u32 ip, u8 mac[6])
{
    if (s->state != NET_BOUND || !unicast(ip) || ip == s->ip)
        return -1;
    u32 next = ((ip ^ s->ip) & s->mask) ? s->gateway : ip;
    u32 best = ((ip ^ s->ip) & s->mask) ? 0 : s->mask;
    for (u32 i = 0; i < 8; i++)
    {
        u32 m = s->routes105[i].mask;
        if (s->routes105[i].gateway && m >= best && (ip & m) == s->routes105[i].ip)
        {
            best = m;
            next = s->routes105[i].gateway;
        }
    }
    if (!next || next == (s->ip | ~s->mask) || next == (s->ip & s->mask))
        return -1;
    net_neighbor *n = lookup(s, next);
    if (n)
    {
        cp(mac, n->mac, 6);
        return 0;
    }
    if (s->arp_target != next || due(s->now, s->arp_at))
    {
        if (!arp_send(s, 1, next, broadcast))
        {
            s->arp_target = next;
            s->arp_at = s->now + 100;
        }
    }
    return -2;
}
/* Payload already assembled at frame+34. Resolve before constructing it. */
static int ip_emit_ttl(net_state *s, const u8 *mac, u32 src, u32 dst, u8 proto, u32 n, u8 ttl)
{
    u8 *p = s->frame + 14;
    if (n > 1480)
        return -1;
    zero(p, 20);
    p[0] = 0x45;
    w16(p + 2, (u16)(20 + n));
    w16(p + 4, ++s->ident);
    w16(p + 6, 0x4000);
    p[8] = ttl;
    p[9] = proto;
    w32(p + 12, src);
    w32(p + 16, dst);
    w16(p + 10, net_checksum(p, 20));
    return emit(s, mac, 0x0800, 20 + n);
}
static int ip_emit(net_state *s, const u8 *mac, u32 src, u32 dst, u8 proto, u32 n)
{
    return ip_emit_ttl(s, mac, src, dst, proto, n, 64);
}
static int udp_emit(net_state *s, const u8 *mac, u32 src, u32 dst, u16 sport, u16 dport, u32 n)
{
    u8 *p = s->frame + 34;
    w16(p, sport);
    w16(p + 2, dport);
    w16(p + 4, (u16)(8 + n));
    w16(p + 6, 0);
    u16 check = transport(src, dst, 17, p, n + 8);
    w16(p + 6, check ? check : 0xffff);
    return ip_emit(s, mac, src, dst, 17, n + 8);
}
/* DHCP initial DORA; renewal uses a fresh DORA at T1, dropping the old
 * address until ACK. Deliberately no guessed/static fallback address. */
static void opt32(u8 *p, u8 tag, u32 v)
{
    p[0] = tag;
    p[1] = 4;
    w32(p + 2, v);
}
static int dhcp_send(net_state *s)
{
    u8 *p = s->frame + 42;
    zero(p, 300);
    p[0] = 1;
    p[1] = 1;
    p[2] = 6;
    w32(p + 4, s->xid);
    w16(p + 10, 0x8000);
    cp(p + 28, s->mac, 6);
    w32(p + 236, 0x63825363);
    u32 n = 240;
    p[n++] = 53;
    p[n++] = 1;
    p[n++] = s->state == NET_DISCOVER ? 1 : 3;
    p[n++] = 61;
    p[n++] = 7;
    p[n++] = 1;
    cp(p + n, s->mac, 6);
    n += 6;
    if (s->state == NET_REQUEST)
    {
        opt32(p + n, 50, s->offer);
        n += 6;
        opt32(p + n, 54, s->server);
        n += 6;
    }
    p[n++] = 55;
    p[n++] = 5;
    p[n++] = 1;
    p[n++] = 3;
    p[n++] = 6;
    p[n++] = 51;
    p[n++] = 58;
    p[n] = 255;
    return udp_emit(s, broadcast, 0, 0xffffffffu, 68, 67, 300);
}
static void discover(net_state *s)
{
    if (s->tcp.state != TCP_CLOSED)
        s->tcp.state = TCP_ERROR;
    for (u32 k = 0; k < NET_TCP_EXTRA71; k++)
        if (s->tcp_extra71[k].state != TCP_CLOSED)
            s->tcp_extra71[k].state = TCP_ERROR;
    s->static105 = s->released105 = 0;
    zero(s->routes105, sizeof s->routes105);
    s->state = NET_DISCOVER;
    s->ip = s->mask = s->gateway = s->dns = s->server = s->offer = s->dns_secondary113 = 0;
    s->probe = 0;
    s->arp_target = 0;
    s->diag_pending = s->diag_reply = 0;
    zero(s->arp, sizeof s->arp);
    for (u32 i = 0; i < NET_SOCKETS; i++)
        s->sockets[i].pending = 0;
    s->xid = (s->xid * 1664525u + 1013904223u) ^ s->now;
    s->deadline = s->now;
}
void net_init(net_state *s, const u8 mac[6], net_tx_fn tx, net_event_fn ev, void *opaque, u32 now)
{
    zero(s, sizeof *s);
    cp(s->mac, mac, 6);
    s->tx = tx;
    s->event = ev;
    s->opaque = opaque;
    s->now = now;
    s->xid = r32(mac + 2) ^ now ^ 0x52454445;
    discover(s);
}
static int mask_ok(u32 m)
{
    u32 inv = ~m;
    return m && !(inv & (inv + 1));
}
int net_config105(net_state *s, u32 ip, u32 mask, u32 gw, u32 dns)
{
    if (!unicast(ip) || !mask_ok(mask) || ip == (ip & mask) || ip == (ip | ~mask) ||
        (gw && (!unicast(gw) || ((gw ^ ip) & mask) || gw == ip || gw == (ip & mask) ||
                gw == (ip | ~mask))) ||
        (dns && !unicast(dns)))
        return -1;
    discover(s);
    s->ip = ip;
    s->mask = mask;
    s->gateway = gw;
    s->dns = dns;
    s->state = NET_BOUND;
    s->static105 = 1;
    return 0;
}
int net_dhcp105(net_state *s, int renew)
{
    int sent = 0;
    if (!renew && s->state == NET_BOUND && !s->static105 && s->server)
    {
        u8 mac[6];
        if (!route(s, s->server, mac))
        {
            u8 *p = s->frame + 42;
            zero(p, 300);
            p[0] = 1;
            p[1] = 1;
            p[2] = 6;
            w32(p + 4, s->xid);
            w32(p + 12, s->ip);
            cp(p + 28, s->mac, 6);
            w32(p + 236, 0x63825363);
            p[240] = 53;
            p[241] = 1;
            p[242] = 7;
            opt32(p + 243, 54, s->server);
            p[249] = 61;
            p[250] = 7;
            p[251] = 1;
            cp(p + 252, s->mac, 6);
            p[258] = 255;
            sent = !udp_emit(s, mac, s->ip, s->server, 68, 67, 300);
        }
    }
    discover(s);
    if (!renew)
    {
        s->state = NET_DOWN;
        s->released105 = 1;
    }
    return sent;
}
int net_route105(net_state *s, u32 ip, u32 mask, u32 gw, int remove)
{
    if (s->state != NET_BOUND || (!mask && ip) || (mask && !mask_ok(mask)) || (ip & mask) != ip)
        return -1;
    int slot = -1;
    for (int i = 0; i < 8; i++)
    {
        if (s->routes105[i].gateway && s->routes105[i].ip == ip && s->routes105[i].mask == mask)
        {
            slot = i;
            break;
        }
        if (slot < 0 && !s->routes105[i].gateway)
            slot = i;
    }
    if (slot < 0)
        return -1;
    if (remove)
    {
        if (!s->routes105[slot].gateway)
            return -1;
        zero(&s->routes105[slot], sizeof s->routes105[slot]);
        return 0;
    }
    if (!unicast(gw) || ((gw ^ s->ip) & s->mask) || gw == s->ip || gw == (s->ip & s->mask) ||
        gw == (s->ip | ~s->mask))
        return -1;
    s->routes105[slot].ip = ip;
    s->routes105[slot].mask = mask;
    s->routes105[slot].gateway = gw;
    return 0;
}
static int dhcp_input(net_state *s, const u8 *p, u32 n, u32 dst)
{
    if ((s->state != NET_DISCOVER && s->state != NET_REQUEST) || n < 241 || p[0] != 2 ||
        p[1] != 1 || p[2] != 6 || r32(p + 4) != s->xid || !eq(p + 28, s->mac, 6) ||
        r32(p + 236) != 0x63825363)
        return -1;
    u32 ip = r32(p + 16), server = 0, mask = 0, gw = 0, dns = 0, dns2 = 0, lease = 0, t1 = 0;
    u8 type = 0, end = 0;
    for (u32 i = 240; i < n;)
    {
        u8 tag = p[i++];
        if (!tag)
            continue;
        if (tag == 255)
        {
            end = 1;
            break;
        }
        if (i >= n)
            return -1;
        u32 len = p[i++];
        if (len > n - i)
            return -1;
        const u8 *v = p + i;
        if (tag == 53 && len == 1)
            type = v[0];
        else if (tag == 54 && len == 4)
            server = r32(v);
        else if (tag == 1 && len == 4)
            mask = r32(v);
        else if (tag == 3 && len >= 4)
            gw = r32(v);
        else if (tag == 6 && len >= 4)
        {
            dns = r32(v);
            if (len >= 8)
                dns2 = r32(v + 4);
        }
        else if (tag == 51 && len == 4)
            lease = r32(v);
        else if (tag == 58 && len == 4)
            t1 = r32(v);
        i += len;
    }
    if (!end || !unicast(server))
        return -1;
    if (dst != 0xffffffffu && dst != ip && dst != s->offer)
        return -1;
    if (type == 2 && s->state == NET_DISCOVER && unicast(ip))
    {
        s->offer = ip;
        s->server = server;
        s->state = NET_REQUEST;
        s->deadline = s->now + 300;
        dhcp_send(s);
        return 0;
    }
    if (s->state != NET_REQUEST || server != s->server)
        return -1;
    if (type == 6)
    {
        discover(s);
        return 0;
    }
    if (type != 5 || ip != s->offer || !mask_ok(mask) || ip == (ip & mask) || ip == (ip | ~mask))
        return -1;
    if (gw &&
        (!unicast(gw) || ((gw ^ ip) & mask) || gw == ip || gw == (ip & mask) || gw == (ip | ~mask)))
        return -1;
    if (!lease)
        return -1;
    if (lease > 86400u)
        lease = 86400;
    if (!t1 || t1 >= lease)
        t1 = lease / 2;
    if (!t1)
        t1 = 1;
    s->ip = ip;
    s->mask = mask;
    s->gateway = gw;
    s->dns = unicast(dns) ? dns : 0;
    s->dns_secondary113 = unicast(dns2) && dns2 != dns ? dns2 : 0;
    s->lease_end = s->now + lease * 100;
    s->renew_at = s->now + t1 * 100;
    s->state = NET_BOUND;
    s->probe = 0;
    event(s, NET_EV_BOUND, ip);
    return 0;
}
int net_ping(net_state *s, u32 ip)
{
    u8 mac[6];
    int r = route(s, ip, mac);
    if (r)
        return r;
    u8 *p = s->frame + 34;
    zero(p, 16);
    p[0] = 8;
    w16(p + 4, 0x5245);
    w16(p + 6, ++s->ping_seq);
    w32(p + 8, s->now);
    w32(p + 12, 0x52454445);
    w16(p + 2, net_checksum(p, 16));
    return ip_emit(s, mac, s->ip, ip, 1, 16);
}
int net_ping_query(net_state *s, u32 ip)
{
    if (s->diag_pending || s->diag_reply)
        return -1;
    u8 mac[6];
    int r = route(s, ip, mac);
    if (r)
        return r;
    u8 *p = s->frame + 34;
    zero(p, 40);
    p[0] = 8;
    w16(p + 4, 0x5246);
    u16 seq = (u16)(s->diag_seq + 1);
    w16(p + 6, seq);
    w32(p + 8, s->now);
    w32(p + 12, 0x52454445);
    for (u32 i = 16; i < 40; i++)
        p[i] = (u8)i;
    w16(p + 2, net_checksum(p, 40));
    r = ip_emit_ttl(s, mac, s->ip, ip, 1, 40, s->diag_out_ttl ? s->diag_out_ttl : 64);
    if (!r)
    {
        s->diag_tx_count++;
        s->diag_seq = seq;
        s->diag_peer = ip;
        s->diag_sent = s->now;
        s->diag_pending = 1;
        s->diag_reply = 0;
    }
    return r;
}
int net_ping_result(net_state *s, u32 *rtt, u8 *ttl)
{
    if (!s->diag_reply)
        return 0;
    s->diag_reply = 0;
    if (rtt)
        *rtt = s->diag_rtt;
    if (ttl)
        *ttl = s->diag_ttl;
    return 1;
}
int net_ping_result_for(net_state *s, u32 peer, u32 *rtt, u8 *ttl)
{
    return s && s->diag_peer == peer && net_ping_result(s, rtt, ttl);
}
void net_ping_cancel(net_state *s)
{
    s->diag_pending = s->diag_reply = s->diag_out_ttl = s->diag_trace = 0;
    s->diag_limit = 0;
}
static void tcp_tick(net_state *s, net_tcp *t);
void net_tick(net_state *s, u32 now)
{
    s->now = now;
    if (s->state == NET_BOUND)
    {
        if (!s->static105 && due(now, s->renew_at))
        {
            event(s, NET_EV_LOST, s->ip);
            discover(s);
        }
        else if (s->gateway && !s->probe)
        {
            int r = net_ping(s, s->gateway);
            if (!r)
            {
                s->probe = 1;
                event(s, NET_EV_GATEWAY, s->gateway);
            }
        }
    }
    if (!s->released105 && s->state != NET_BOUND && due(now, s->deadline))
    {
        if (s->state == NET_REQUEST)
            discover(s);
        dhcp_send(s);
        s->deadline = now + 300;
    }
    tcp_tick(s, &s->tcp);
    for (u32 k = 0; k < NET_TCP_EXTRA71; k++)
        tcp_tick(s, &s->tcp_extra71[k]);
}
static int arp_input(net_state *s, const u8 *f, u32 n)
{
    const u8 *p = f + 14;
    if (n < 42 || s->state != NET_BOUND || r16(p) != 1 || r16(p + 2) != 0x0800 || p[4] != 6 ||
        p[5] != 4 || !eq(p + 8, f + 6, 6))
        return -1;
    u16 op = r16(p + 6);
    u32 ip = r32(p + 14);
    if ((op != 1 && op != 2) || r32(p + 24) != s->ip || !mac_ok(p + 8))
        return -1;
    if (op == 2 && !eq(p + 18, s->mac, 6))
        return -1;
    if (ip && ((ip ^ s->ip) & s->mask) == 0)
        learn(s, ip, p + 8);
    if (op == 1)
        return arp_send(s, 2, ip, p + 8);
    return 0;
}
#ifndef REDE_NET105_MINIMAL
static int udp_input(net_state *s, const u8 *p, u32 n, u32 src, u32 dst)
{
    if (n < 8)
        return -1;
    u16 sp = r16(p), dp = r16(p + 2), len = r16(p + 4);
    int dns = sp == 53;
    if (dns)
        s->dns_wire_rx113++;
    if (len < 8 || len != n || !dp)
        goto bad;
    if (r16(p + 6) && transport(src, dst, 17, p, len))
    {
        if (dns)
            s->dns_wire_checksum113++;
        goto bad;
    }
    if (sp == 67 && dp == 68)
        return dhcp_input(s, p + 8, len - 8, dst);
    if (s->state != NET_BOUND || dst != s->ip || !unicast(src) || !sp)
        goto bad;
    if ((u32)(len - 8) > NET_UDP_MAX)
    {
        if (dns)
            s->dns_wire_oversize113++;
        goto bad;
    }
    for (u32 i = 0; i < NET_SOCKETS; i++)
    {
        net_socket *q = &s->sockets[i];
        if (q->port == dp && (!q->target231 || (q->target231 == src && q->remote231 == sp)))
        {
            if (q->pending)
                goto bad;
            q->peer = src;
            q->peer_port = sp;
            q->len = (u16)(len - 8);
            cp(q->data, p + 8, q->len);
            q->pending = 1;
            event(s, NET_EV_UDP, dp);
            return 0;
        }
    }
bad:
    if (dns)
        s->dns_wire_drop113++;
    return -1;
}
#else
static int udp_input(net_state *s, const u8 *p, u32 n, u32 src, u32 dst)
{
    if (n < 8)
        return -1;
    u16 sp = r16(p), dp = r16(p + 2), len = r16(p + 4);
    if (len < 8 || len != n || !dp || (r16(p + 6) && transport(src, dst, 17, p, len)))
        return -1;
    if (sp == 67 && dp == 68)
        return dhcp_input(s, p + 8, len - 8, dst);
    if (s->state != NET_BOUND || dst != s->ip || !unicast(src) || !sp ||
        (u32)(len - 8) > NET_UDP_MAX)
        return -1;
    for (u32 i = 0; i < NET_SOCKETS; i++)
    {
        net_socket *q = &s->sockets[i];
        if (q->port == dp && (!q->target231 || (q->target231 == src && q->remote231 == sp)))
        {
            if (q->pending)
                return -1;
            q->peer = src;
            q->peer_port = sp;
            q->len = (u16)(len - 8);
            cp(q->data, p + 8, q->len);
            q->pending = 1;
            event(s, NET_EV_UDP, dp);
            return 0;
        }
    }
    return -1;
}
#endif
static int icmp_input(net_state *s, const u8 *f, const u8 *p, u32 n, u32 src)
{
    if (n < 8 || net_checksum(p, n) || !unicast(src))
        return -1;

#ifndef REDE_NET105_MINIMAL
    if (p[0] == 11 && p[1] == 0 && s->diag_trace && s->diag_pending &&
        (u32)(s->now - s->diag_sent) < (s->diag_limit ? s->diag_limit : 100u) && n >= 36)
    {
        const u8 *q = p + 8;
        u32 h = (q[0] & 15) * 4;
        if ((q[0] >> 4) != 4 || h < 20 || h + 16 > n || q[9] != 1 || r16(q + 2) != 60 ||
            r32(q + 12) != s->ip || r32(q + 16) != s->diag_peer || q[h] != 8 || q[h + 1] ||
            r16(q + h + 4) != 0x5246 || r16(q + h + 6) != s->diag_seq)
            return -1;
        s->diag_pending = 0;
        s->diag_reply = 1;
        s->diag_hop = src;
        s->diag_rtt = s->now - s->diag_sent;
        s->diag_ttl = f[22];
        return 0;
    }
#endif
    if (p[1])
        return -1;
    if (p[0] == 0 && src == s->gateway && r16(p + 4) == 0x5245 && r16(p + 6) == s->ping_seq &&
        n == 16 && r32(p + 12) == 0x52454445)
    {
        event(s, NET_EV_PING, src);
        return 0;
    }
    if (p[0] == 0 && s->diag_pending && src == s->diag_peer &&
        (u32)(s->now - s->diag_sent) < (s->diag_limit ? s->diag_limit : 100u) && n == 40 &&
        r16(p + 4) == 0x5246 && r16(p + 6) == s->diag_seq && r32(p + 8) == s->diag_sent &&
        r32(p + 12) == 0x52454445)
    {
        for (u32 i = 16; i < 40; i++)
            if (p[i] != (u8)i)
                return -1;
        s->diag_pending = 0;
        s->diag_hop = 0;
        s->diag_rx_count++;
        s->diag_reply = 1;
        event(s, NET_EV_PING, src);
        s->diag_rtt = s->now - s->diag_sent;
        s->diag_ttl = f[22];
        return 0;
    }
    if (p[0] != 8)
        return -1;
    u8 *q = s->frame + 34;
    cp(q, p, n);
    q[0] = 0;
    w16(q + 2, 0);
    w16(q + 2, net_checksum(q, n));
    return ip_emit(s, f + 6, s->ip, src, 1, n);
}
static int tcp_input(net_state *s, const u8 *p, u32 n, u32 src);
int net_input(net_state *s, const u8 *f, u32 n)
{
    int r = -1;
    s->rx++;
    capture105(s, f, n);
    if (!f || n < 14 || n > NET_FRAME || (!eq(f, s->mac, 6) && !eq(f, broadcast, 6)) ||
        !mac_ok(f + 6))
        goto end;
    u16 type = r16(f + 12);
    if (type == 0x0806)
    {
        r = arp_input(s, f, n);
        goto end;
    }
    if (type != 0x0800 || n < 34)
        goto end;
    const u8 *p = f + 14;
    u32 h = (p[0] & 15) * 4, total = r16(p + 2);
    if ((p[0] >> 4) != 4 || h < 20 || h > total || total > n - 14 || net_checksum(p, h) || !p[8] ||
        (r16(p + 6) & 0xbfff))
        goto end;
    u32 src = r32(p + 12), dst = r32(p + 16);
    if (s->state == NET_BOUND && dst != s->ip && dst != 0xffffffffu)
        goto end;
    if (p[9] == 17)
        r = udp_input(s, p + h, total - h, src, dst);
    else if (p[9] == 1 && s->state == NET_BOUND && dst == s->ip)
        r = icmp_input(s, f, p + h, total - h, src);
    else if (p[9] == 6 && s->state == NET_BOUND && dst == s->ip)
    {
        r = tcp_input(s, p + h, total - h, src);
        if (r)
            s->bad_tcp127++;
    }
end:
    if (r)
        s->dropped++;
    return r;
}
static net_socket *sock(net_state *s, int h)
{
    return h >= 1 && (u32)h <= NET_SOCKETS && s->sockets[h - 1].port ? &s->sockets[h - 1] : 0;
}
int net_udp_open231(net_state *origin, u32 peer, u16 local, net_state **owner)
{
    if (!owner)
        return -1;
    net_state *out = net_egress231(origin, peer);
    *owner = 0;
    if (!out || out->state != NET_BOUND)
        return -1;
    int h = net_udp_bind(out, local);
    if (h > 0)
        *owner = out;
    return h;
}
int net_udp_bind(net_state *s, u16 port)
{
    if (!port || port == 67 || port == 68)
        return -1;
    int slot = -1;
    for (u32 i = 0; i < NET_SOCKETS; i++)
    {
        if (s->sockets[i].port == port)
            return -1;
        if (!s->sockets[i].port && slot < 0)
            slot = (int)i;
    }
    if (slot < 0)
        return -1;
    zero(&s->sockets[slot], sizeof(net_socket));
    s->sockets[slot].port = port;
    return slot + 1;
}
int net_udp_close(net_state *s, int h)
{
    net_socket *q = sock(s, h);
    if (!q)
        return -1;
    zero(q, sizeof *q);
    return 0;
}
int net_udp_send(net_state *s, int h, u32 ip, u16 port, const void *p, u32 n)
{
    net_socket *q = sock(s, h);
    if (!q || !port || n > 1472 || (!p && n))
        return -1;
    if (ip == 0x7f000001u || (s->state == NET_BOUND && ip == s->ip))
    {
        if (n > NET_UDP_MAX)
            return -1;
        for (u32 i = 0; i < NET_SOCKETS; i++)
        {
            net_socket *d = &s->sockets[i];
            if (d->port != port || (d->target231 && (d->target231 != ip || d->remote231 != q->port)))
                continue;
            if (d->pending)
                return -2;
            cp(d->data, p, n);
            d->peer = ip;
            d->peer_port = q->port;
            d->len = (u16)n;
            d->pending = 1;
            return 0;
        }
        return -1;
    }
    u8 mac[6];
    int r = route(s, ip, mac);
    if (r)
        return r;
    cp(s->frame + 42, p, n);
    return udp_emit(s, mac, s->ip, ip, q->port, port, n);
}
int net_udp_recv(net_state *s, int h, u32 *ip, u16 *port, void *p, u32 cap)
{
    net_socket *q = sock(s, h);
    if (!q)
        return -1;
    if (!q->pending)
        return -2;
    if (cap < q->len || (!p && q->len))
        return -1;
    if (ip)
        *ip = q->peer;
    if (port)
        *port = q->peer_port;
    cp(p, q->data, q->len);
    q->pending = 0;
    return q->len;
}

/* Bounded TCP. One outstanding segment (up to four segments worth of bytes for RDP).
 * Incoming connections can queue four full-size segments in order. Checksums and sequence/window accounting are
 * enforced; this is not a general RFC 9293 implementation. */
#define TF_FIN 1u
#define TF_SYN 2u
#define TF_RST 4u
#define TF_PSH 8u
#define TF_ACK 16u
static u32 tcp_rx_window(const net_tcp *t)
{
    if (t->inbound_rx)
        return sizeof t->rx_data - t->rx_len;
    return t->rx_pending ? 0 : NET_UDP_MAX;
}
static int tcp_packet(net_state *s, net_tcp *t, u8 flags, u32 seq, const u8 *data, u32 len)
{
    u8 mac[6];
    int r = route(s, t->peer, mac);
    if (r)
    {
        s->route_wait127++;
        return r;
    }
    u8 *p = s->frame + 34;
    u32 h = (flags & TF_SYN) ? 24 : 20;
    zero(p, h);
    w16(p, t->local);
    w16(p + 2, t->remote);
    w32(p + 4, seq);
    if (flags & TF_ACK)
        w32(p + 8, t->rcv);
    p[12] = (u8)((h / 4) << 4);
    p[13] = flags;
    w16(p + 14, tcp_rx_window(t));
    if (h == 24)
    {
        p[20] = 2;
        p[21] = 4;
        w16(p + 22, t->inbound_rx ? NET_TCP_MSS : NET_UDP_MAX);
    }
    cp(p + h, data, len);
    w16(p + 16, transport(s->ip, t->peer, 6, p, h + len));
    r = ip_emit(s, mac, s->ip, t->peer, 6, h + len);
    if (!r && (flags & (TF_SYN | TF_ACK)) == (TF_SYN | TF_ACK))
        s->synack_tx127++;
    return r;
}
static void tcp_pending(net_state *s, net_tcp *t, u8 flags, u32 len)
{
    t->flags = flags;
    t->tx_len = (u16)len;
    t->next += len + ((flags & (TF_SYN | TF_FIN)) ? 1u : 0u);
    t->deadline = s->now;
    t->retries = 0;
}
/* Stage127: local endpoints use the same bounded socket table, but never
 * enter Ethernet/ARP or the wire TCP state machine. A reciprocal slot
 * reference is cleared before reuse, so a stale peer cannot attach to a
 * newly allocated stream. Both sides still have independent owners. */
#define LEGACY127 (NET_TCP_EXTRA71+1u)
static unsigned slot127(net_state *s, net_tcp *t)
{
    return t == &s->tcp ? LEGACY127 : (unsigned)(t - s->tcp_extra71) + 1;
}
static net_tcp *endpoint127(net_state *s, unsigned slot)
{
    return slot == LEGACY127                 ? &s->tcp
           : slot && slot <= NET_TCP_EXTRA71 ? &s->tcp_extra71[slot - 1]
                                             : 0;
}
static net_tcp *partner127(net_state *s, net_tcp *t)
{
    net_tcp *p = endpoint127(s, t->pair127);
    return t->local127 && p && p->local127 && p->pair127 == slot127(s, t) ? p : 0;
}
static void detach127(net_state *s, net_tcp *t)
{
    net_tcp *p = partner127(s, t);
    t->pair127 = 0;
    if (!p)
        return;
    p->pair127 = 0;
    if (p->state != TCP_CLOSED && p->state != TCP_TIME_WAIT)
        p->state = TCP_ERROR;
}
static int local_dest127(net_state *s, u32 ip)
{
    return ip == 0x7f000001u || (s->state == NET_BOUND && ip == s->ip);
}
static int local_connect127(net_state *s, net_tcp *t, u16 local, u32 peer, u16 remote)
{
    if (s->state != NET_BOUND || !local || !remote || local == remote)
        return -1;
    int listening = 0;
    for (u32 i = 0; i < NET_TCP_LISTEN71; i++)
        if (s->listen71[i] == remote)
            listening = 1;
    if (!listening)
    {
        s->local_refused127++;
        return NET_REFUSED127;
    }
    net_tcp *p = 0;
    for (u32 i = 0; i < NET_TCP_EXTRA71; i++)
        if (&s->tcp_extra71[i] != t && !s->tcp_extra71[i].local)
        {
            p = &s->tcp_extra71[i];
            break;
        }
    if (!p)
        return NET_NO_SLOTS127;
    detach127(s, t);
    zero(t, sizeof *t);
    zero(p, sizeof *p);
    t->local = local;
    t->remote = remote;
    p->local = remote;
    p->remote = local;
    t->peer = p->peer = peer;
    t->state = p->state = TCP_ESTABLISHED;
    t->window = p->window = NET_UDP_MAX;
    t->local127 = p->local127 = 1;
    t->pair127 = (u8)slot127(s, p);
    p->pair127 = (u8)slot127(s, t);
    p->accept_pending = 1;
    s->local_connect127++;
    return 0;
}
static void tcp_tick(net_state *s, net_tcp *t)
{
    if (t->state == TCP_CLOSED || t->state == TCP_ERROR || s->state != NET_BOUND)
        return;
    if ((t->state == TCP_TIME_WAIT || t->state == TCP_FIN_WAIT2) && due(s->now, t->linger))
    {
        t->state = t->state == TCP_TIME_WAIT ? TCP_CLOSED : TCP_ERROR;
        if (t->state == TCP_ERROR)
        {
            s->timeout127++;
            if (t->local127)
                detach127(s, t);
        }
        return;
    }
    if (t->local127)
        return;
    if (t->flags && due(s->now, t->deadline))
    {
        if (t->retries++ >= 12)
        {
            t->state = TCP_ERROR;
            s->timeout127++;
            return;
        }
        u32 seq = t->next - t->tx_len - ((t->flags & (TF_SYN | TF_FIN)) ? 1u : 0u);
        /* RDP retains a contiguous unacknowledged prefix. Recover lost
         * bytes in order, never emit a packet larger than one segment. */
        u32 count = t->tx_len;
        if (count > NET_UDP_MAX)
            count = NET_UDP_MAX;
        if (t->stream282 && count && t->retries > 1)
            t->recovering282 = 1;
        int r = tcp_packet(s, t, t->flags, seq, t->tx_data, count);
        t->deadline = s->now + (r ? 100 : 200);
        if (!r && (t->flags & TF_ACK))
            t->ack_needed = 0;
    }
    if (t->ack_needed && !tcp_packet(s, t, TF_ACK, t->next, 0, 0))
        t->ack_needed = 0;
}
static int connect71(net_state *s, net_tcp *t, u16 local, u32 peer, u16 remote)
{
    if (s->state != NET_BOUND || !local || !remote ||
        (t->state != TCP_CLOSED && t->state != TCP_ERROR))
        return -1;
    if (local_dest127(s, peer))
        return local_connect127(s, t, local, peer, remote);
    if (!unicast(peer))
        return -1;
    detach127(s, t);
    zero(t, sizeof *t);
    t->local = local;
    t->remote = remote;
    t->peer = peer;
    t->una = t->next =
        s->xid ^ s->now ^ ((u32)local << 16) ^ peer ^ (++s->sequence71 * 0x9e3779b9u);
    t->state = TCP_SYN_SENT;
    tcp_pending(s, t, TF_SYN, 0);
    tcp_tick(s, t);
    return 0;
}
int net_tcp_status(const net_state *s)
{
    return s->tcp.state;
}
static int send71(net_state *s, net_tcp *t, const void *p, u32 n)
{
    if ((t->state != TCP_ESTABLISHED && t->state != TCP_CLOSE_WAIT) || !p || !n || n > NET_UDP_MAX)
        return -1;
    if (t->local127)
    {
        net_tcp *d = partner127(s, t);
        if (!d || d->state == TCP_ERROR || d->state == TCP_CLOSED || d->state == TCP_TIME_WAIT)
            return -1;
        if (d->rx_pending)
            return -2;
        cp(d->rx_data, p, n);
        d->rx_len = (u16)n;
        d->rx_pending = 1;
        return (int)n;
    }
    if (t->stream282)
    {
        /* Only append after a successful NIC submission. Do not restart
         * the oldest segment's retransmission deadline on each write. */
        if (t->recovering282 || (t->flags && t->flags != (TF_PSH | TF_ACK)))
            return -2;
        u32 room = t->window < NET_RDP_WINDOW282 ? t->window : NET_RDP_WINDOW282;
        if (room <= t->tx_len)
            return -2;
        if (n > room - t->tx_len)
            n = room - t->tx_len;
        if (tcp_packet(s, t, TF_PSH | TF_ACK, t->next, p, n))
            return -2;
        if (!t->tx_len)
        {
            t->deadline = s->now + 50;
            t->retries = 1;
        }
        cp(t->tx_data + t->tx_len, p, n);
        t->tx_len += (u16)n;
        t->next += n;
        t->flags = TF_PSH | TF_ACK;
        t->ack_needed = 0;
        return (int)n;
    }
    if (t->flags || n > t->window)
        return -2;
    cp(t->tx_data, p, n);
    tcp_pending(s, t, TF_ACK | TF_PSH, n);
    tcp_tick(s, t);
    return (int)n;
}
static int recv71(net_state *s, net_tcp *t, void *p, u32 n)
{
    if (t->state == TCP_ERROR)
        return -1;
    if (!t->rx_pending)
        return (t->state == TCP_CLOSE_WAIT || t->state == TCP_TIME_WAIT || t->state == TCP_CLOSED)
                   ? 0
                   : -2;
    /* Small reads retain the unread suffix even after FIN. Reopen the
     * advertised window when the receive queue is drained. */
    if (!p || !n)
        return -1;
    u32 take = n < t->rx_len ? n : t->rx_len;
    cp(p, t->rx_data, take);
    t->rx_len -= (u16)take;
    if (t->rx_len)
    {
        /* Forward copy is safe here: destination precedes source. */
        cp(t->rx_data, t->rx_data + take, t->rx_len);
        return (int)take;
    }
    t->rx_pending = 0;
    if (!t->local127)
    {
        t->ack_needed = 1;
        tcp_tick(s, t);
    }
    return (int)take;
}
static int close71(net_state *s, net_tcp *t)
{
    if (t->state != TCP_ESTABLISHED && t->state != TCP_CLOSE_WAIT)
        return -1;
    if (t->local127)
    {
        net_tcp *d = partner127(s, t);
        if (!d)
            return -1;
        if (t->state == TCP_ESTABLISHED && d->state == TCP_ESTABLISHED)
        {
            t->state = TCP_FIN_WAIT2;
            t->linger = s->now + 6000;
            d->state = TCP_CLOSE_WAIT;
            return 0;
        }
        if (t->state == TCP_CLOSE_WAIT && d->state == TCP_FIN_WAIT2)
        {
            t->state = TCP_CLOSED;
            d->state = TCP_TIME_WAIT;
            d->linger = s->now + 6000;
            return 0;
        }
        return -1;
    }
    if (t->flags)
        return -2;
    t->state = t->state == TCP_CLOSE_WAIT ? TCP_LAST_ACK : TCP_FIN_WAIT1;
    tcp_pending(s, t, TF_FIN | TF_ACK, 0);
    tcp_tick(s, t);
    return 0;
}
static void timewait(net_state *s, net_tcp *t)
{
    t->state = TCP_TIME_WAIT;
    t->linger = s->now + 6000;
}
static int tcp_match71(net_tcp *t, u32 peer, u16 local, u16 remote)
{
    return !t->local127 && t->state != TCP_CLOSED && t->state != TCP_ERROR && t->peer == peer &&
           t->local == local && t->remote == remote;
}
static int tcp_input(net_state *s, const u8 *p, u32 n, u32 src)
{
    if (n < 20 || !unicast(src) || src == s->ip || transport(src, s->ip, 6, p, n))
        return -1;
    u32 h = (p[12] >> 4) * 4;
    if (h < 20 || h > n)
        return -1;
    u32 seq = r32(p + 4), ack = r32(p + 8), len = n - h;
    u8 flags = p[13];
    u16 remote = r16(p), local = r16(p + 2);
    if (!remote || !local)
        return -1;
    net_tcp *t = tcp_match71(&s->tcp, src, local, remote) ? &s->tcp : 0;
    for (u32 k = 0; !t && k < NET_TCP_EXTRA71; k++)
        if (tcp_match71(&s->tcp_extra71[k], src, local, remote))
            t = &s->tcp_extra71[k];
    if (!t)
    {
        if ((flags & (TF_FIN | TF_SYN | TF_RST | TF_ACK)) != TF_SYN || len)
            return -1;
        s->syn_rx127++;
        int listening = 0;
        for (u32 k = 0; k < NET_TCP_LISTEN71; k++)
            if (s->listen71[k] == local)
                listening = 1;
        if (!listening)
        {
            s->no_listener127++;
            return -1;
        }
        for (u32 k = 0; k < NET_TCP_EXTRA71; k++)
            if (!s->tcp_extra71[k].local)
            {
                t = &s->tcp_extra71[k];
                break;
            }
        if (!t)
            return -1;
        zero(t, sizeof *t);
        t->peer = src;
        t->local = local;
        t->remote = remote;
        t->rcv = seq + 1;
        t->window = r16(p + 14);
        t->una = t->next = s->xid ^ s->now ^ src ^ (++s->sequence71 * 0x9e3779b9u);
        t->state = TCP_SYN_RECEIVED;
        t->stream282 = local == 3389; /* Only inbound RDP sockets opt in. */
        t->inbound_rx = 1;
        t->accept_pending = 1;
        tcp_pending(s, t, TF_SYN | TF_ACK, 0);
        tcp_tick(s, t);
        return 0;
    }
    if (t->state == TCP_SYN_RECEIVED)
    {
        if (flags == TF_SYN && seq + 1 == t->rcv && !len)
        {
            t->deadline = s->now;
            tcp_tick(s, t);
            return 0;
        }
        if ((flags & TF_RST) && seq == t->rcv)
        {
            zero(t, sizeof *t);
            return 0;
        }
        if ((flags & (TF_SYN | TF_FIN | TF_RST | TF_ACK)) != TF_ACK || ack != t->next ||
            seq != t->rcv)
            return -1;
        t->state = TCP_ESTABLISHED;
        s->wire_established127++;
    }
    if (t->state == TCP_SYN_SENT)
    {
        if ((flags & TF_ACK) && ack == t->next && (flags & TF_RST))
        {
            t->state = TCP_ERROR;
            return 0;
        }
        if ((flags & (TF_SYN | TF_ACK | TF_RST | TF_FIN)) != (TF_SYN | TF_ACK) || ack != t->next ||
            len)
            return -1;
        t->una = ack;
        t->flags = 0;
        t->rcv = seq + 1;
        t->window = r16(p + 14);
        t->state = TCP_ESTABLISHED;
        t->ack_needed = 1;
        tcp_tick(s, t);
        return 0;
    }
    if (seq != t->rcv)
    {
        t->ack_needed = 1;
        tcp_tick(s, t);
        return -1;
    }
    if (flags & TF_RST)
    {
        t->state = TCP_ERROR;
        return 0;
    }
    if ((flags & TF_SYN) || !(flags & TF_ACK))
        return -1;
    if (ack != t->una && ack != t->next)
    {
        /* Unsigned subtraction also covers a sequence number wrap. */
        u32 consumed = ack - t->una;
        if (!t->stream282 || consumed >= t->tx_len)
            return -1;
        t->tx_len -= (u16)consumed;
        cp(t->tx_data, t->tx_data + consumed, t->tx_len);
        t->una = ack;
        t->retries = 1;
        t->deadline = s->now + (t->recovering282 ? 0u : 50u);
    }
    t->window = r16(p + 14);
    if (t->flags && ack == t->next)
    {
        u8 was = t->flags;
        t->una = ack;
        t->flags = 0;
        t->tx_len = 0;
        t->recovering282 = 0;
        if (was & TF_FIN)
        {
            if (t->state == TCP_LAST_ACK)
            {
                t->state = TCP_CLOSED;
                return 0;
            }
            if (t->state == TCP_CLOSING)
                timewait(s, t);
            else if (t->state == TCP_FIN_WAIT1)
            {
                t->state = TCP_FIN_WAIT2;
                t->linger = s->now + 6000;
            }
        }
    }
    if (len)
    {
        if (len > tcp_rx_window(t) ||
            (t->state != TCP_ESTABLISHED && t->state != TCP_FIN_WAIT1 && t->state != TCP_FIN_WAIT2))
        {
            t->ack_needed = 1;
            tcp_tick(s, t);
            return -1;
        }
        cp(t->rx_data + t->rx_len, p + h, len);
        t->rx_len += (u16)len;
        t->rx_pending = 1;
        t->rcv += len;
        t->ack_needed = 1;
    }
    if (flags & TF_FIN)
    {
        t->rcv++;
        t->ack_needed = 1;
        if (t->state == TCP_ESTABLISHED)
            t->state = TCP_CLOSE_WAIT;
        else if (t->state == TCP_FIN_WAIT1)
            t->state = TCP_CLOSING;
        else if (t->state == TCP_FIN_WAIT2)
            timewait(s, t);
        else if (t->state == TCP_TIME_WAIT)
            t->linger = s->now + 6000;
    }
    tcp_tick(s, t);
    return 0;
}

/* Slots stay reserved until explicitly released; a stale handle cannot
 * silently attach to a new connection during the old owner's lifetime. */
static net_tcp *stream71(net_state *s, int h)
{
    return h >= 1 && (u32)h <= NET_TCP_EXTRA71 && s->tcp_extra71[h - 1].local
               ? &s->tcp_extra71[h - 1]
               : 0;
}
static int usedport71(net_state *s, u16 port)
{
    if (s->tcp.local == port && s->tcp.state != TCP_ERROR && s->tcp.state != TCP_CLOSED)
        return 1;
    for (u32 i = 0; i < NET_TCP_EXTRA71; i++)
        if (s->tcp_extra71[i].local == port)
            return 1;
    for (u32 i = 0; i < NET_TCP_LISTEN71; i++)
        if (s->listen71[i] == port)
            return 1;
    return 0;
}
int net_tcp_connect(net_state *s, u16 local, u32 peer, u16 remote)
{
    return usedport71(s, local) ? -1 : connect71(s, &s->tcp, local, peer, remote);
}
int net_tcp_send(net_state *s, const void *p, u32 n)
{
    return send71(s, &s->tcp, p, n);
}
int net_tcp_recv(net_state *s, void *p, u32 n)
{
    return recv71(s, &s->tcp, p, n);
}
int net_tcp_close(net_state *s)
{
    return close71(s, &s->tcp);
}
int net_tcp_connect71(net_state *s, u16 local, u32 peer, u16 remote)
{
    if (!local || usedport71(s, local))
        return -1;
    for (u32 i = 0; i < NET_TCP_EXTRA71; i++)
        if (!s->tcp_extra71[i].local)
        {
            int rc = connect71(s, &s->tcp_extra71[i], local, peer, remote);
            return rc ? rc : (int)i + 1;
        }
    return NET_NO_SLOTS127;
}
int net_tcp_listen71(net_state *s, u16 port)
{
    if (s->state != NET_BOUND || !port || usedport71(s, port))
        return -1;
    for (u32 i = 0; i < NET_TCP_LISTEN71; i++)
        if (!s->listen71[i])
        {
            s->listen71[i] = port;
            return (int)i + 0x101;
        }
    return -1;
}
static u16 listener71(net_state *s, int h)
{
    return h >= 0x101 && (u32)(h - 0x101) < NET_TCP_LISTEN71 ? s->listen71[h - 0x101] : 0;
}
int net_tcp_accept71(net_state *s, int h, u32 *peer, u16 *port)
{
    u16 p = listener71(s, h);
    if (!p)
        return -1;
    for (u32 i = 0; i < NET_TCP_EXTRA71; i++)
    {
        net_tcp *t = &s->tcp_extra71[i];
        if (t->local == p && t->accept_pending)
        {
            if (t->state == TCP_ERROR || t->state == TCP_CLOSED)
            {
                detach127(s, t);
                zero(t, sizeof *t);
                continue;
            }
            if (t->state == TCP_ESTABLISHED || t->state == TCP_CLOSE_WAIT)
            {
                t->accept_pending = 0;
                s->accept_count127++;
                if (peer)
                    *peer = t->peer;
                if (port)
                    *port = t->remote;
                return (int)i + 1;
            }
        }
    }
    return -2;
}
int net_tcp_status71(net_state *s, int h)
{
    net_tcp *t = stream71(s, h);
    return t ? t->state : -1;
}
int net_tcp_send71(net_state *s, int h, const void *p, u32 n)
{
    net_tcp *t = stream71(s, h);
    return t ? send71(s, t, p, n) : -1;
}
int net_tcp_recv71(net_state *s, int h, void *p, u32 n)
{
    net_tcp *t = stream71(s, h);
    return t ? recv71(s, t, p, n) : -1;
}
int net_tcp_close71(net_state *s, int h)
{
    net_tcp *t = stream71(s, h);
    return t ? close71(s, t) : -1;
}
int net_tcp_abort71(net_state *s, int h)
{
    net_tcp *t = stream71(s, h);
    if (t)
    {
        detach127(s, t);
        zero(t, sizeof *t);
        return 0;
    }
    u16 p = listener71(s, h);
    if (!p)
        return -1;
    s->listen71[h - 0x101] = 0;
    for (u32 i = 0; i < NET_TCP_EXTRA71; i++)
        if (s->tcp_extra71[i].local == p && s->tcp_extra71[i].accept_pending)
        {
            detach127(s, &s->tcp_extra71[i]);
            zero(&s->tcp_extra71[i], sizeof(net_tcp));
        }
    return 0;
}
