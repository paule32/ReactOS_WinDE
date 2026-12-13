#include "common.h"
static int active, debug113, extended113;
static rede_dns113 before113;
static void pair113(rede_app70 *r, const char *label, uint32_t a, uint32_t b)
{
    out70(r, label);
    num70(r, a);
    out70(r, "/");
    num70(r, b);
    out70(r, "\n");
}
static uint32_t requested231;
static int resolver_stats231(rede_dns113 *d)
{
    rede_net70 q = {.state = N231_RESOLVER, .peer = requested231};
    if (call105(&q, N113_DNS_CONTROL) || q.length != sizeof *d)
        return -1;
    for (unsigned i = 0; i < sizeof *d; i++)
        ((uint8_t *)d)[i] = q.data[i];
    return 0;
}
static void diag113(rede_app70 *r)
{
    rede_dns113 d;
    if (resolver_stats231(&d))
        return;
    out70(r, "Last DNS server: ");
    ip70(r, d.server);
    out70(r, " ID=");
    num70(r, d.txid);
    out70(r, " RCODE=");
    num70(r, d.rcode);
    out70(r, "\n");
    pair113(r, "UDP queries/replies: ", d.udp_tx - before113.udp_tx, d.udp_rx - before113.udp_rx);
    pair113(r, "UDP wire RX/dropped: ", d.wire_rx - before113.wire_rx,
            d.wire_drop - before113.wire_drop);
    pair113(r, "UDP checksum/oversize: ", d.wire_checksum - before113.wire_checksum,
            d.wire_oversize - before113.wire_oversize);
    pair113(r, "Ignored replies/ARP waits: ", d.ignored - before113.ignored,
            d.arp_waits - before113.arp_waits);
    pair113(r, "Attempts/TCP connections: ", d.attempts - before113.attempts,
            d.tcp_queries - before113.tcp_queries);
}
int app_entry(rede_app70 *r)
{
    r->length = 0;
    r->status = APP70_RUNNING;
    if (r->op == APP70_STOP)
    {
        RedeDnsCancel();
        active = 0;
        return done70(r);
    }
    if (r->op == APP70_START)
    {
        RedeDnsCancel();
        active = debug113 = 0;
        before113 = (rede_dns113){0};
        char *tail, *host = 0;
        uint32_t server = 0, flags = N113_BYPASS_CACHE;
        int have_server = 0;
        for (char *arg = token70(r->input, &tail); *arg; arg = token70(tail, &tail))
        {
            if (eq70(arg, "/debug"))
                debug113 = 1;
            else if (eq70(arg, "/tcp"))
                flags |= N113_FORCE_TCP;
            else if (eq70(arg, "/cache"))
                flags &= ~N113_BYPASS_CACHE;
            else if (!host)
                host = arg;
            else if (!have_server && parse_ip70(arg, &server) && server)
                have_server = 1;
            else
                return fail70(r, "Usage: NSLOOKUP [/debug] [/tcp] [/cache] host [server]");
        }
        if (!host)
            return fail70(r, "Usage: NSLOOKUP [/debug] [/tcp] [/cache] host [server]");
        rede_net70 q = {.state = N231_RESOLVER, .peer = server};
        int rc = call105(&q, N70_INFO);
        if (rc || q.state != 3)
            return fail70(r, "DNS unavailable (network offline)");
        requested231 = server;
        int extended = extended113 = !resolver_stats231(&before113);
        if (!extended && (have_server || (flags & N113_FORCE_TCP)))
            return fail70(r, "Load network.kmod for DNS options");
        if (!extended)
            flags = 0;
        uint32_t use = server ? server : extended ? before113.primary : q.dns;
        if (!use)
            return fail70(r, "No DNS server configured");
        out70(r, "DNS server: ");
        ip70(r, use);
        out70(r, "\n");
        if (!server && extended && before113.secondary)
        {
            out70(r, "Secondary: ");
            ip70(r, before113.secondary);
            out70(r, "\n");
        }
        rc = RedeDnsStartEx(host, server, flags);
        if (rc)
            return fail70(r, dns_error113(rc));
        active = 1;
        /* Separate header and result so the 512 byte shell output is never lost. */
        return 0;
    }
    if (!active)
        return fail70(r, "No DNS query");
    uint32_t ip = 0, server = 0, ttl = 0, flags = 0;
    int rc = RedeDnsPollEx(&ip, &server, &ttl, &flags);
    if (rc == N70_AGAIN)
        return 0;
    active = 0;
    if (rc)
    {
        if (debug113)
            diag113(r);
        return fail70(r, dns_error113(rc));
    }
    out70(r, "IPv4 address: ");
    ip70(r, ip);
    out70(r, "\nAnswer server: ");
    ip70(r, server);
    if (extended113)
    {
        out70(r, "\nTTL: ");
        num70(r, ttl);
        out70(r, " sec (");
        out70(r, flags & N113_DNS_CACHED ? "cache" : flags & N113_DNS_TCP ? "TCP" : "UDP");
        out70(r, ")\n");
    }
    else
        out70(r, "\nTTL: unavailable (native fallback)\n");
    if (debug113)
        diag113(r);
    return done70(r);
}
