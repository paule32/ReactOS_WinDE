/* Stage 106-113 resolver. Included only in the full network service to keep
 * the fixed-address native bootstrap below its 64 KiB limit. Serialized API,
 * one outstanding query per adapter, bounded wire buffers and cache. */
#define D113_MAX_TCP 4096u
#define D113_MAX_TTL 86400u
#define D113_MAX_CHAIN 8u
enum
{
    D113_IDLE,
    D113_SEND,
    D113_UDP,
    D113_CONNECT,
    D113_TCP_SEND,
    D113_TCP_READ,
    D113_CACHE
};
typedef struct
{
    char host[254];
    u32 ip, expires, server;
} cache113;
typedef struct
{
    net_state *owner, *wire_nic;
    u32 ip, xid, configured, configured2, primary, secondary;
    rede_dns113 diag;
    cache113 cache[N113_DNS_SLOTS];
    char original[254], host[254], visited[D113_MAX_CHAIN][254];
    u32 servers[2], server_count, server_index, attempt, force_tcp, explicit_server, bypass_cache;
    u32 deadline, chain_ttl, chain_count, random, used, expected, cache_slot;
    u16 id;
    int phase, socket, tcp;
    u8 wire[D113_MAX_TCP + 2];
} resolver113;
static resolver113 resolvers113[2];
static void dz113(void *p, u32 n)
{
    u8 *b = p;
    while (n--)
        *b++ = 0;
}
static void cp113(void *d, const void *s, u32 n)
{
    u8 *a = d;
    const u8 *b = s;
    while (n--)
        *a++ = *b++;
}
static void copyname113(char *d, const char *s)
{
    while ((*d++ = *s++))
        ;
}
static int eqname113(const char *a, const char *b)
{
    while (*a && *b && *a == *b)
    {
        a++;
        b++;
    }
    return !*a && !*b;
}
static int ip113(u32 ip)
{
    return (ip >> 24) > 0 && (ip >> 24) < 224 && (ip >> 24) != 127;
}
static void close113(resolver113 *c)
{
    if (c->socket > 0)
        net_udp_close(c->wire_nic, c->socket);
    if (c->tcp > 0)
    {
        (void)net_tcp_close71(c->wire_nic, c->tcp);
        net_tcp_abort71(c->wire_nic, c->tcp);
    }
    c->socket = c->tcp = 0;
    c->used = c->expected = 0;
}
static void stop113(resolver113 *c)
{
    close113(c);
    c->phase = D113_IDLE;
}
static resolver113 *context113(net_state *s)
{
    if (!s)
        return 0;
    resolver113 *c = 0;
    for (unsigned i = 0; i < 2; i++)
        if (resolvers113[i].owner == s)
        {
            c = &resolvers113[i];
            break;
        }
    if (!c)
        for (unsigned i = 0; i < 2; i++)
            if (!resolvers113[i].owner)
            {
                c = &resolvers113[i];
                break;
            }
    if (!c)
        return 0;
    if (c->owner != s || c->ip != s->ip || c->xid != s->xid || c->configured != s->dns ||
        c->configured2 != s->dns_secondary113)
    {
        if (c->owner == s)
            stop113(c);
        dz113(c, sizeof *c);
        c->owner = s;
        c->ip = s->ip;
        c->xid = s->xid;
        c->configured = c->primary = s->dns;
        c->configured2 = c->secondary = s->dns_secondary113;
        c->random = s->xid ^ s->now ^ 0xa113d50bu;
    }
    if (s->dns_override231)
    {
        c->primary = s->dns_override231;
        c->secondary = s->dns_backup231;
    }
    c->diag.primary = c->primary;
    c->diag.secondary = c->secondary;
    return c;
}
static void dns_cancel70(net_state *s)
{
    for (unsigned i = 0; i < 2; i++)
    {
        resolver113 *c = &resolvers113[i];
        if (c->owner && (!s || c->owner == s))
            stop113(c);
    }
}
static u32 random113(resolver113 *c)
{
    u32 x = c->random;
    if (!x)
        x = 0x79113a5bu;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    c->random = x;
    return x;
}
static int finish113(resolver113 *c, int rc)
{
    c->diag.last_rc = (u32)rc;
    stop113(c);
    return rc;
}
static void begin113(resolver113 *c)
{
    close113(c);
    c->id = (u16)random113(c);
    c->diag.txid = c->id;
    c->diag.server = c->servers[c->server_index];
    c->diag.attempts++;
    c->phase = D113_SEND;
    c->deadline = c->owner->now + 300;
    c->used = c->expected = 0;
}
static int tcp113(resolver113 *c)
{
    close113(c);
    c->wire_nic = net_egress231(c->owner, c->diag.server);
    if (!c->wire_nic || c->wire_nic->state != NET_BOUND)
        return N113_DNS_TRANSPORT;
    for (unsigned i = 0; i < 16; i++)
    {
        int h =
            net_tcp_connect71(c->wire_nic, (u16)(49152 + (random113(c) & 0x3fff)), c->diag.server, 53);
        if (h > 0)
        {
            c->tcp = h;
            break;
        }
    }
    if (!c->tcp)
        return N113_DNS_TRANSPORT;
    c->diag.tcp_queries++;
    c->phase = D113_CONNECT;
    c->deadline = c->owner->now + 500;
    return N70_AGAIN;
}
static int next113(resolver113 *c, int rc)
{
    /* NXDOMAIN and a validated empty answer are definitive. Retry temporary
  * failures on configured servers only; never silently use public DNS. */
    if (rc == N113_DNS_NXDOMAIN || rc == N113_DNS_NODATA)
        return finish113(c, rc);
    if (++c->server_index >= c->server_count)
        return finish113(c, rc);
    c->attempt = 0;
    c->diag.rcode = 0;
    begin113(c);
    return N70_AGAIN;
}
static int retry113(resolver113 *c, int rc)
{
    if (++c->attempt < 2)
    {
        begin113(c);
        return N70_AGAIN;
    }
    if (!c->force_tcp && (c->phase == D113_UDP || c->phase == D113_SEND) && rc == N70_TIMEOUT)
    {
        int n = tcp113(c);
        if (n == N70_AGAIN)
            return n;
        rc = n;
    }
    return next113(c, rc);
}
static int cache_live113(resolver113 *c, unsigned i)
{
    return c->cache[i].ip && !due70(c->owner->now, c->cache[i].expires);
}
static void cache_add113(resolver113 *c, u32 ip, u32 ttl)
{
    if (!ttl || c->explicit_server)
        return;
    unsigned slot = 0;
    for (unsigned i = 0; i < N113_DNS_SLOTS; i++)
    {
        if (eqname113(c->original, c->cache[i].host) || !cache_live113(c, i))
        {
            slot = i;
            break;
        }
        if ((int32_t)(c->cache[i].expires - c->cache[slot].expires) < 0)
            slot = i;
    }
    cache113 *e = &c->cache[slot];
    copyname113(e->host, c->original);
    e->ip = ip;
    e->server = c->diag.server;
    e->expires = c->owner->now + ttl * 100;
}
static int reply113(resolver113 *c, rede_net70 *r, const u8 *b, u32 n, int tcp)
{
    u32 ip = 0, ttl = 0;
    char alias[254];
    int rc = net_dns_parse113(b, n, c->id, c->host, &ip, &ttl, alias);
    if (rc < 0)
    {
        c->diag.ignored++;
        return tcp ? next113(c, N113_DNS_INVALID) : N70_AGAIN;
    }
    if (rc == DNS113_TRUNCATED)
    {
        if (tcp)
            return next113(c, N113_DNS_INVALID);
        int t = tcp113(c);
        return t == N70_AGAIN ? t : next113(c, t);
    }
    if (rc >= DNS113_RCODE_BASE)
    {
        c->diag.rcode = (u32)(rc - DNS113_RCODE_BASE);
        switch (c->diag.rcode)
        {
        case 2:
            rc = N113_DNS_SERVFAIL;
            break;
        case 3:
            rc = N113_DNS_NXDOMAIN;
            break;
        case 5:
            rc = N113_DNS_REFUSED;
            break;
        default:
            rc = N113_DNS_OTHER;
            break;
        }
        return next113(c, rc);
    }
    if (rc == DNS113_NODATA)
        return finish113(c, N113_DNS_NODATA);
    if (ttl < c->chain_ttl)
        c->chain_ttl = ttl;
    if (rc == DNS113_ALIAS)
    {
        if (c->chain_count >= D113_MAX_CHAIN)
            return finish113(c, N113_DNS_INVALID);
        for (unsigned i = 0; i < c->chain_count; i++)
            if (eqname113(alias, c->visited[i]))
                return finish113(c, N113_DNS_INVALID);
        copyname113(c->visited[c->chain_count++], alias);
        copyname113(c->host, alias);
        c->attempt = 0;
        begin113(c);
        return N70_AGAIN;
    }
    if (!ip113(ip))
        return finish113(c, N113_DNS_INVALID);
    ttl = c->chain_ttl;
    if (ttl > D113_MAX_TTL)
        ttl = D113_MAX_TTL;
    cache_add113(c, ip, ttl);
    r->peer = ip;
    r->ttl = ttl;
    r->dns = c->diag.server;
    r->state = N113_DNS_REPLY | (tcp ? N113_DNS_TCP : 0);
    return finish113(c, 0);
}
static int dns70(net_state *s, rede_net70 *r)
{
    if (r->op == N70_DNS_CANCEL)
    {
        dns_cancel70(s);
        return 0;
    }
    resolver113 *c = context113(s);
    if (!c || s->state != NET_BOUND)
    {
        dns_cancel70(s);
        return N70_OFFLINE;
    }
    if (r->op == N70_DNS_START)
    {
        if (c->phase || !r->length || r->length >= sizeof c->host ||
            r->state & ~(N113_FORCE_TCP | N113_BYPASS_CACHE))
            return N70_ERROR;
        u8 q[272];
        u32 n = r->length;
        for (u32 i = 0; i < n; i++)
        {
            u8 a = r->data[i];
            if (!a)
                return N113_DNS_INVALID;
            c->host[i] = (char)(a >= 'A' && a <= 'Z' ? a + 32 : a);
        }
        if (n && c->host[n - 1] == '.')
            n--;
        if (n && c->host[n - 1] == '.')
            return N113_DNS_INVALID;
        c->host[n] = 0;
        if (net_dns_query(q, sizeof q, 0, c->host) < 0)
            return N113_DNS_INVALID;
        c->explicit_server = r->peer != 0;
        c->force_tcp = (r->state & N113_FORCE_TCP) != 0;
        c->bypass_cache = (r->state & N113_BYPASS_CACHE) != 0;
        c->server_count = 0;
        c->server_index = 0;
        c->attempt = 0;
        c->chain_count = 1;
        c->chain_ttl = 0xffffffffu;
        copyname113(c->original, c->host);
        copyname113(c->visited[0], c->host);
        u32 server = r->peer ? r->peer : c->primary;
        if (!ip113(server) || server == s->ip)
            return N70_OFFLINE;
        c->servers[c->server_count++] = server;
        if (!r->peer && ip113(c->secondary) && c->secondary != server && c->secondary != s->ip)
            c->servers[c->server_count++] = c->secondary;
        c->diag.rcode = 0;
        c->diag.last_rc = (u32)N70_AGAIN;
        c->diag.server = server;
        if (!c->explicit_server && !c->force_tcp && !c->bypass_cache)
            for (unsigned i = 0; i < N113_DNS_SLOTS; i++)
                if (cache_live113(c, i) && eqname113(c->host, c->cache[i].host))
                {
                    c->cache_slot = i;
                    c->phase = D113_CACHE;
                    return 0;
                }
        begin113(c);
        return 0;
    }
    r->peer = r->ttl = r->state = 0;
    r->dns = c->diag.server;
    if (!c->phase)
        return N70_ERROR;
    if (c->phase == D113_CACHE)
    {
        cache113 *e = &c->cache[c->cache_slot];
        if (cache_live113(c, c->cache_slot))
        {
            c->diag.cache_hits++;
            c->diag.server = e->server;
            r->peer = e->ip;
            r->ttl = (e->expires - s->now + 99) / 100;
            r->dns = e->server;
            r->state = N113_DNS_REPLY | N113_DNS_CACHED;
            return finish113(c, 0);
        }
        begin113(c);
    }
    if (due70(s->now, c->deadline))
    {
        if (c->phase == D113_SEND)
            return retry113(c, N113_DNS_ARP);
        if (c->phase == D113_UDP)
            return retry113(c, N70_TIMEOUT);
        return next113(c, N113_DNS_TRANSPORT);
    }
    if (c->phase == D113_SEND)
    {
        if (c->force_tcp)
        {
            int rc = tcp113(c);
            return rc == N70_AGAIN ? rc : next113(c, rc);
        }
        if (!c->socket)
        {
            for (unsigned i = 0; i < 16; i++)
            {
                int h = net_udp_open231(s, c->diag.server, (u16)(49152 + (random113(c) & 0x3fff)), &c->wire_nic);
                if (h > 0)
                {
                    c->socket = h;
                    break;
                }
            }
            if (!c->socket)
                return next113(c, N113_DNS_TRANSPORT);
        }
        u8 q[272];
        int n = net_dns_query(q, sizeof q, c->id, c->host);
        if (n < 0)
            return finish113(c, N113_DNS_INVALID);
        int rc = net_udp_send(c->wire_nic, c->socket, c->diag.server, 53, q, (u32)n);
        if (rc == -2)
        {
            c->diag.arp_waits++;
            return N70_AGAIN;
        }
        if (rc)
            return retry113(c, N113_DNS_TRANSPORT);
        c->diag.udp_tx++;
        c->phase = D113_UDP;
        c->deadline = s->now + 300;
        return N70_AGAIN;
    }
    if (c->phase == D113_UDP)
    {
        u8 b[NET_UDP_MAX];
        u32 peer;
        u16 port;
        int n = net_udp_recv(c->wire_nic, c->socket, &peer, &port, b, sizeof b);
        if (n == -2)
            return N70_AGAIN;
        if (n < 0)
            return next113(c, N113_DNS_TRANSPORT);
        c->diag.udp_rx++;
        if (peer != c->diag.server || port != 53)
        {
            c->diag.ignored++;
            return N70_AGAIN;
        }
        return reply113(c, r, b, (u32)n, 0);
    }
    if (c->phase == D113_CONNECT)
    {
        int st = net_tcp_status71(c->wire_nic, c->tcp);
        if (st == TCP_SYN_SENT)
            return N70_AGAIN;
        if (st != TCP_ESTABLISHED)
            return next113(c, N113_DNS_TRANSPORT);
        c->phase = D113_TCP_SEND;
    }
    if (c->phase == D113_TCP_SEND)
    {
        u8 q[274];
        int n = net_dns_query(q + 2, sizeof q - 2, c->id, c->host);
        if (n < 0)
            return finish113(c, N113_DNS_INVALID);
        q[0] = (u8)(n >> 8);
        q[1] = (u8)n;
        int rc = net_tcp_send71(c->wire_nic, c->tcp, q, (u32)n + 2);
        if (rc == -2)
            return N70_AGAIN;
        if (rc != n + 2)
            return next113(c, N113_DNS_TRANSPORT);
        c->phase = D113_TCP_READ;
        c->deadline = s->now + 500;
        return N70_AGAIN;
    }
    if (c->phase == D113_TCP_READ)
    {
        u8 b[NET_UDP_MAX];
        int n = net_tcp_recv71(c->wire_nic, c->tcp, b, sizeof b);
        if (n == -2)
            return N70_AGAIN;
        if (n <= 0)
            return next113(c, N113_DNS_TRANSPORT);
        if ((u32)n > sizeof c->wire - c->used)
            return next113(c, N113_DNS_INVALID);
        cp113(c->wire + c->used, b, (u32)n);
        c->used += (u32)n;
        if (c->used >= 2 && !c->expected)
        {
            c->expected = (u32)c->wire[0] * 256 + c->wire[1];
            if (c->expected < 12 || c->expected > D113_MAX_TCP)
                return next113(c, N113_DNS_INVALID);
        }
        if (c->expected && c->used >= c->expected + 2)
        {
            if (c->used != c->expected + 2)
                return next113(c, N113_DNS_INVALID);
            return reply113(c, r, c->wire + 2, c->expected, 1);
        }
        return N70_AGAIN;
    }
    return finish113(c, N70_ERROR);
}
static int dns_control113(net_state *s, rede_net70 *r)
{
    resolver113 *c = context113(s);
    if (!c)
        return N70_OFFLINE;
    r->length = 0;
    switch (r->handle)
    {
    case 0:
        c->diag.wire_rx = s->dns_wire_rx113;
        c->diag.wire_drop = s->dns_wire_drop113;
        c->diag.wire_checksum = s->dns_wire_checksum113;
        c->diag.wire_oversize = s->dns_wire_oversize113;
        cp113(r->data, &c->diag, sizeof c->diag);
        r->length = sizeof c->diag;
        return 0;
    case 1:
    {
        unsigned i = r->port;
        if (i >= N113_DNS_SLOTS)
            return N70_ERROR;
        if (!cache_live113(c, i))
            return N70_AGAIN;
        cache113 *e = &c->cache[i];
        r->peer = e->ip;
        r->ttl = (e->expires - s->now + 99) / 100;
        r->dns = e->server;
        while (e->host[r->length])
        {
            r->data[r->length] = (u8)e->host[r->length];
            r->length++;
        }
        return 0;
    }
    case 2:
        dz113(c->cache, sizeof c->cache);
        return 0;
    case 3:
        if (c->phase || (!r->ip && r->dns) || (r->ip && (!ip113(r->ip) || r->ip == s->ip)) ||
            (r->dns && (!ip113(r->dns) || r->dns == r->ip || r->dns == s->ip)))
            return N70_ERROR;
        s->dns_override231 = r->ip;
        s->dns_backup231 = r->dns;
        c->primary = r->ip ? r->ip : s->dns;
        c->secondary = r->ip ? r->dns : s->dns_secondary113;
        c->diag.primary = c->primary;
        c->diag.secondary = c->secondary;
        dz113(c->cache, sizeof c->cache);
        return 0;
    default:
        return N70_ERROR;
    }
}
