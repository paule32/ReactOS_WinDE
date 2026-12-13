#include "ws2_32.h"
static int call(rede_net70 *r, uint32_t op)
{
    r->version = REDE_NET70_ABI;
    r->op = op;
    r->result = N70_ERROR;
    r->reserved[0] = r->reserved[1] = 0;
    if (RedeNetCall(r) || r->reserved[0] != N92_ACK0 || r->reserved[1] != N92_ACK1)
    {
        r->reserved[0] = r->reserved[1] = 0;
        r->result = N70_ERROR;
        return N70_ERROR;
    }
    return r->result;
}
WS_API int RedeNetInfo(rede_net70 *r)
{
    if (!r)
        return N70_ERROR;
    *r = (rede_net70){0};
    return call(r, N70_INFO);
}
static uint32_t ping_target;
WS_API int RedePingStartEx(uint32_t ip, uint32_t ttl, uint32_t timeout)
{
    rede_net70 r = {0};
    r.peer = ip;
    r.ttl = ttl;
    r.rtt = timeout;
    int rc = call(&r, N70_PING_START);
    if (!rc)
        ping_target = ip;
    else
        ping_target = 0;
    return rc;
}
WS_API int RedePingStart(uint32_t ip)
{
    return RedePingStartEx(ip, 0, 0);
}
WS_API int RedePingPollEx(uint32_t *rtt, uint32_t *ttl, uint32_t *flags)
{
    rede_net70 r = {0};
    int rc = call(&r, N70_PING_POLL);
    if (flags)
        *flags = 0;
    if (!ping_target || r.reserved[0] != N92_ACK0 || r.reserved[1] != N92_ACK1 ||
        r.peer != ping_target)
    {
        ping_target = 0;
        return N70_ERROR;
    }
    if (flags)
        *flags = r.state & N92_SENT;
    if (!rc)
    {
        if ((r.state & (N92_SENT | N92_REPLY)) != (N92_SENT | N92_REPLY) || !r.ttl || r.ttl > 255)
        {
            ping_target = 0;
            return N70_ERROR;
        }
        if ((ping_target == 0x7f000001u) && !(r.state & N92_LOCAL))
        {
            ping_target = 0;
            return N70_ERROR;
        }
        if ((r.state & N92_LOCAL) && ping_target != 0x7f000001u)
        {
            rede_net70 info = {.state = N231_DEST, .peer = ping_target};
            if (call(&info, N70_INFO) || info.state != 3 || info.ip != ping_target)
            {
                ping_target = 0;
                return N70_ERROR;
            }
        }
        if (flags)
            *flags = r.state;
        if (rtt)
            *rtt = r.rtt;
        if (ttl)
            *ttl = r.ttl;
    }
    if (rc != N70_AGAIN)
        ping_target = 0;
    return rc;
}
WS_API int RedePingPoll(uint32_t *rtt, uint32_t *ttl)
{
    return RedePingPollEx(rtt, ttl, 0);
}
WS_API int RedePingCancel(void)
{
    ping_target = 0;
    rede_net70 r = {0};
    return call(&r, N70_PING_CANCEL);
}
WS_API int RedeDnsStartEx(const char *name, uint32_t server, uint32_t flags)
{
    rede_net70 r = {0};
    if (!name)
        return N70_ERROR;
    while (name[r.length])
    {
        if (r.length >= 253)
            return N70_ERROR;
        r.data[r.length] = (uint8_t)name[r.length];
        r.length++;
    }
    r.peer = server;
    r.state = flags;
    return call(&r, N70_DNS_START);
}
WS_API int RedeDnsStart(const char *name)
{
    return RedeDnsStartEx(name, 0, 0);
}
WS_API int RedeDnsPollEx(uint32_t *ip, uint32_t *server, uint32_t *ttl, uint32_t *flags)
{
    rede_net70 r = {0};
    int rc = call(&r, N70_DNS_POLL);
    if (flags)
        *flags = 0;
    if (!rc)
    {
        if (!(r.state & N113_DNS_REPLY) || (r.peer >> 24) == 0 || (r.peer >> 24) >= 224 ||
            (r.peer >> 24) == 127 || !r.dns)
            return N70_ERROR;
        if (ip)
            *ip = r.peer;
        if (server)
            *server = r.dns;
        if (ttl)
            *ttl = r.ttl;
        if (flags)
            *flags = r.state;
    }
    return rc;
}
WS_API int RedeDnsPoll(uint32_t *ip)
{
    return RedeDnsPollEx(ip, 0, 0, 0);
}
WS_API int RedeDnsCancel(void)
{
    rede_net70 r = {0};
    return call(&r, N70_DNS_CANCEL);
}
WS_API int RedeSocketConnect(uint32_t ip, uint16_t port, uint16_t local)
{
    rede_net70 r = {0};
    r.peer = ip;
    r.port = port;
    r.local = local;
    int rc = call(&r, N70_TCP_CONNECT);
    return rc ? rc : (int)r.handle;
}
WS_API int RedeSocketListen(uint16_t port)
{
    rede_net70 r = {0};
    r.port = port;
    int rc = call(&r, N70_TCP_LISTEN);
    return rc ? rc : (int)r.handle;
}
WS_API int RedeSocketAccept(int h, uint32_t *ip, uint16_t *port)
{
    rede_net70 r = {0};
    r.handle = (uint32_t)h;
    int rc = call(&r, N70_TCP_ACCEPT);
    if (rc)
        return rc;
    if (ip)
        *ip = r.peer;
    if (port)
        *port = (uint16_t)r.port;
    return (int)r.handle;
}
WS_API int RedeSocketStatus(int h)
{
    rede_net70 r = {0};
    r.handle = (uint32_t)h;
    int rc = call(&r, N70_TCP_STATUS);
    return rc ? rc : (int)r.state;
}
WS_API int RedeSocketSend(int h, const void *p, uint32_t n)
{
    rede_net70 r = {0};
    if (!p || !n || n > sizeof r.data)
        return N70_ERROR;
    r.handle = (uint32_t)h;
    r.length = n;
    for (uint32_t i = 0; i < n; i++)
        r.data[i] = ((const uint8_t *)p)[i];
    return call(&r, N70_TCP_SEND);
}
WS_API int RedeSocketRecv(int h, void *p, uint32_t n)
{
    rede_net70 r = {0};
    if (!p || !n || n > sizeof r.data)
        return N70_ERROR;
    r.handle = (uint32_t)h;
    r.length = n;
    int rc = call(&r, N70_TCP_RECV);
    if (rc > (int)n)
        return N70_ERROR;
    for (int i = 0; i < rc; i++)
        ((uint8_t *)p)[i] = r.data[i];
    return rc;
}
WS_API int RedeSocketShutdown(int h)
{
    rede_net70 r = {0};
    r.handle = (uint32_t)h;
    return call(&r, N70_TCP_CLOSE);
}
WS_API int RedeSocketRelease(int h)
{
    rede_net70 r = {0};
    r.handle = (uint32_t)h;
    return call(&r, N70_TCP_ABORT);
}

WS_API int RedeUdpOpen(uint32_t peer, uint16_t port, uint16_t local)
{
    rede_net70 r = {.peer = peer, .port = port, .local = local};
    int rc = call(&r, N231_UDP_OPEN);
    return rc ? rc : (int)r.handle;
}
WS_API int RedeUdpSend(int h, const void *buf, uint32_t len)
{
    rede_net70 r = {.handle = (uint32_t)h, .length = len};
    if (len > sizeof r.data || (!buf && len))
        return N70_ERROR;
    for (unsigned i = 0; i < len; i++)
        r.data[i] = ((const uint8_t *)buf)[i];
    int rc = call(&r, N231_UDP_SEND);
    return rc ? rc : (int)len;
}
WS_API int RedeUdpRecv(int h, void *buf, uint32_t cap)
{
    rede_net70 r = {.handle = (uint32_t)h};
    if (!buf && cap)
        return N70_ERROR;
    r.length = cap < sizeof r.data ? cap : sizeof r.data;
    int rc = call(&r, N231_UDP_RECV);
    if (rc || r.length > cap || r.length > sizeof r.data)
        return rc ? rc : N70_ERROR;
    for (unsigned i = 0; i < r.length; i++)
        ((uint8_t *)buf)[i] = r.data[i];
    return (int)r.length;
}
WS_API int RedeUdpClose(int h)
{
    rede_net70 r = {.handle = (uint32_t)h};
    return call(&r, N231_UDP_CLOSE);
}
