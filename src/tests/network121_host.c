/* Use the real native request owner and protocol code. No hardware I/O:
 * in-memory DHCP frames and the exact policy helper invoked on NET_EV_BOUND. */
#include "../native/network/net_kernel.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static adapter105 a121[2];
static unsigned bounds;
static int tx121(void *c, const u8 *f, u32 n)
{
    (void)c;
    (void)f;
    (void)n;
    return 0;
}
static void event121(void *c, int e, u32 n)
{
    (void)n;
    if (e == NET_EV_BOUND)
    {
        dhcp_gateway121(c);
        bounds++;
    }
}
static const u32 ips[] = {0x0a00020f, 0x0a00030f}, gws[] = {0x0a000202, 0x0a000302},
                 dnss[] = {0x0a000203, 0x0a000303};
static void w16_121(u8 *p, u16 v)
{
    p[0] = (u8)(v >> 8);
    p[1] = (u8)v;
}
static void w32_121(u8 *p, u32 v)
{
    w16_121(p, (u16)(v >> 16));
    w16_121(p + 2, (u16)v);
}
static void opt121(u8 *p, u8 tag, u32 v)
{
    p[0] = tag;
    p[1] = 4;
    w32_121(p + 2, v);
}
static void offer121(unsigned i, u8 type)
{
    net_state *s = &a121[i].net;
    u8 f[14 + 20 + 8 + 300] = {0};
    u8 *p = f + 42;
    memset(f, 255, 6);
    memcpy(f + 6, "\x52\x55\x0a\0\x02\x02", 6);
    w16_121(f + 12, 0x0800);
    p[0] = 2;
    p[1] = 1;
    p[2] = 6;
    w32_121(p + 4, s->xid);
    w32_121(p + 16, ips[i]);
    memcpy(p + 28, s->mac, 6);
    w32_121(p + 236, 0x63825363);
    p[240] = 53;
    p[241] = 1;
    p[242] = type;
    opt121(p + 243, 54, gws[i]);
    opt121(p + 249, 1, 0xffffff00);
    opt121(p + 255, 3, gws[i]);
    p[261] = 6;
    p[262] = 8;
    w32_121(p + 263, dnss[i]);
    w32_121(p + 267, 0x08080808);
    opt121(p + 271, 51, 3600);
    opt121(p + 277, 58, 1800);
    p[283] = 255;
    u8 *h = f + 14;
    h[0] = 0x45;
    w16_121(h + 2, 20 + 8 + 284);
    h[8] = 64;
    h[9] = 17;
    w32_121(h + 12, gws[i]);
    w32_121(h + 16, 0xffffffff);
    w16_121(h + 10, net_checksum(h, 20));
    w16_121(f + 34, 67);
    w16_121(f + 36, 68);
    w16_121(f + 38, 8 + 284);
    assert(!net_input92(s, f, 14 + 20 + 8 + 284));
}
static void bound121(unsigned i)
{
    offer121(i, 2);
    offer121(i, 5);
    assert(a121[i].net.ip == ips[i] && a121[i].net.state == NET_BOUND);
}
static rede_net70 request121(u32 op, u32 handle, u32 peer, u32 ip, u32 mask, u32 gw, u32 dns,
                             int expected)
{
    rede_net70 r = {0};
    r.version = REDE_NET70_ABI;
    r.op = op;
    r.handle = handle;
    r.peer = peer;
    r.ip = ip;
    r.mask = mask;
    r.gateway = gw;
    r.dns = dns;
    assert(!native_net_request70(&r));
    assert(r.reserved[0] == N92_ACK0 && r.reserved[1] == N92_ACK1);
    if (r.result != expected)
        fprintf(stderr, "op %u result %d expected %d\n", op, r.result, expected);
    assert(r.result == expected);
    return r;
}
static rede_net70 query121(unsigned i, int expected)
{
    return request121(N121_NIC_CONFIG, 0, i, 0, 0, 0, 0, expected);
}
static rede_net70 apply121(unsigned i, u32 ip, u32 mask, u32 gw, int expected)
{
    return request121(N121_NIC_CONFIG, 1, i, ip, mask, gw, 0, expected);
}
static void setup121(void)
{
    count105 = 2;
    selected105 = 0;
    bounds = 0;
    for (unsigned i = 0; i < 2; i++)
    {
        u8 mac[] = {0x52, 0x54, 0, 0x12, 0x34, (u8)(0x56 + i)};
        memset(&a121[i], 0, sizeof a121[i]);
        adapters105[i] = &a121[i];
        a121[i].enabled = 1;
        a121[i].status = N92_NIC_READY;
        net_init(&a121[i].net, mac, tx121, event121, &a121[i], 100);
    }
}
static void gateway121(void)
{
    setup121();
    assert(query121(0, 0).state == NET_DISCOVER);
    bound121(0);
    bound121(1);
    assert(bounds == 2);
    rede_net70 q = query121(0, 0);
    assert(q.gateway == gws[0] && !q.local && q.ip == ips[0]);
    q = query121(1, 0);
    assert(!q.gateway && q.local == 1 && q.rtt == gws[0] && (q.port & N121_DHCP_SUPPRESSED));
    q = apply121(1, ips[1], 0xffffff00, gws[1], N121_GATEWAY_CONFLICT);
    assert(q.local == 1 && !a121[1].net.gateway && !a121[1].net.static105);
    apply121(1, ips[1], 0xffffff00, gws[0], N121_GATEWAY_CONFLICT); /* even identical gateway */
    assert(selected105 == 0);
    q = apply121(0, ips[0], 0xffffff00, gws[0], 0);
    assert(!(q.port & N105_STATIC));
    request121(N105_ADAPTERS, 1, 1, 0, 0, 0, 0, 0);
    assert(selected105 == 1);
    request121(N105_CONFIG, 1, 0, ips[1], 0xffffff00, gws[1], dnss[1], N121_GATEWAY_CONFLICT);
    request121(N105_ADAPTERS, 1, 0, 0, 0, 0, 0, 0);
    assert(selected105 == 0);
#ifndef REDE_NET105_MINIMAL
    request121(N105_ROUTE, 1, 0, 0, 0, gws[0], 0, N121_GATEWAY_CONFLICT);
    request121(N113_DNS_CONTROL, 3, 0, 0xc0a80a01, 0, 0, 0x01010101, 0);
#endif
    q = apply121(0, ips[0], 0xffffff00, 0, 0);
    assert(!q.gateway && (q.port & N105_STATIC));
#ifndef REDE_NET105_MINIMAL
    q = request121(N113_DNS_CONTROL, 0, 0, 0, 0, 0, 0, 0);
    rede_dns113 dns;
    memcpy(&dns, q.data, sizeof dns);
    assert(dns.primary == 0xc0a80a01 && dns.secondary == 0x01010101);
#else
    assert(a121[0].net.dns == dnss[0] && a121[0].net.dns_secondary113 == 0x08080808);
#endif
    q = apply121(1, 0x0a000340, 0xffffff00, gws[1], 0);
    assert(q.ip == 0x0a000340 && q.gateway == gws[1] && (q.port & N105_STATIC) && selected105 == 0);
    q = query121(0, 0);
    assert(q.ip == ips[0] && !q.gateway && q.local == 2 && q.rtt == gws[1]);
    apply121(0, ips[0], 0xffffff00, gws[0], N121_GATEWAY_CONFLICT);
    apply121(1, 0x0a000340, 0xff00ff00, gws[1], N70_ERROR);
    assert(a121[1].net.mask == 0xffffff00 && a121[1].net.gateway == gws[1]);
    apply121(1, 0x0a000340, 0xffffff00, gws[0], N70_ERROR);
    assert(a121[1].net.gateway == gws[1]);
    q = request121(N105_ADAPTERS, 0, 0, 0, 0, 0, 0, 0);
    assert(q.length == 2 * sizeof(rede_adapter105));
    rede_adapter105 rec[2];
    memcpy(rec, q.data, sizeof rec);
    assert(!rec[0].gateway && rec[1].gateway == gws[1]);
    a121[1].enabled = 0;
    query121(1, N70_OFFLINE);
    query121(2, N70_OFFLINE);
    q = apply121(0, ips[0], 0xffffff00, gws[0], 0);
    assert(q.gateway == gws[0]);
    puts(
        "Stage121: DHCP on both NICs, single default, conflict including legacy IPCONFIG, no-op DHCP Apply, DNS preservation, transfer and missing NIC OK");
}
#ifndef REDE_NET105_MINIMAL
static void routes121(void)
{
    setup121();
    bound121(1);
    bound121(0);
    assert(a121[1].net.gateway == gws[1] && !a121[0].net.gateway);
    request121(N105_ROUTE, 1, 0, 0, 0, gws[0], 0, N121_GATEWAY_CONFLICT);
    request121(N105_ROUTE, 1, 0, 0xc0a80a00, 0xffffff00, gws[0], 0,
               0); /* specific routes unaffected */
    apply121(1, ips[1], 0xffffff00, 0, 0);
    request121(N105_ROUTE, 1, 0, 0, 0, gws[0], 0, 0);
    assert(query121(0, 0).gateway == gws[0]);
    apply121(1, ips[1], 0xffffff00, gws[1], N121_GATEWAY_CONFLICT);
    request121(N105_ROUTE, 2, 0, 0, 0, 0, 0, 0);
    assert(!query121(0, 0).gateway);
    apply121(1, ips[1], 0xffffff00, gws[1], 0);
    assert(query121(1, 0).gateway == gws[1]);
    puts(
        "Stage121: reverse DHCP arrival, explicit default-route guard, more-specific routes, effective gateway query OK");
}
static const net_service91 module121 = {
    sizeof(net_service91), NET92_SERVICE_ABI,    net_init, net_tick, net_input, net_request70,
    sizeof(net_state),     NET92_SERVICE_VERSION};
#endif
int main(void)
{
    gateway121();
#ifndef REDE_NET105_MINIMAL
    routes121();
    assert(!native_net_bind92(&module121));
    assert(net_module_active92());
    gateway121();
    routes121();
    assert(!native_net_bind92(0));
#endif
    return 0;
}
