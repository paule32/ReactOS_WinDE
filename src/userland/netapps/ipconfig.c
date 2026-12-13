#include "common.h"
static void saved231(rede_app70 *r, const rede_net70 *q)
{
    if (q->now == N231_VOLATILE)
        out70(r, "Warning: applied for this session only (registry unavailable).\n");
    if (q->now == N231_SAVED)
        out70(r, "Saved to registry.\n");
}
static void details(rede_app70 *r, const rede_net70 *n)
{
    if (n->length != sizeof(rede_net_diag92))
        return;
    rede_net_diag92 d;
    for (unsigned i = 0; i < sizeof d; i++)
        ((uint8_t *)&d)[i] = n->data[i];
    if (d.version != N92_DIAG_VERSION)
        return;
    out70(r, "Stack: ");
    out70(r, d.module_active ? "network.kmod\n" : "native fallback\n");
    if (d.pci != N92_PCI_NONE)
    {
        out70(r, "PCI bus/device/function: ");
        num70(r, (d.pci >> 16) & 255);
        out70(r, "/");
        num70(r, (d.pci >> 11) & 31);
        out70(r, "/");
        num70(r, (d.pci >> 8) & 7);
        out70(r, "\nI/O BAR: 0x");
        const char *h = "0123456789ABCDEF";
        for (int i = 28; i >= 0; i -= 4)
        {
            char b[2] = {h[(d.io_bar >> i) & 15], 0};
            out70(r, b);
        }
        out70(r, "\n");
    }
    out70(r, "Driver errors: ");
    num70(r, d.driver_errors);
    out70(r, "\n");
}
static void addr(rede_app70 *r, const char *l, uint32_t ip)
{
    out70(r, l);
    ip70(r, ip);
    out70(r, "\n");
}
static int displaying113;
static unsigned cache_pos113, cache_count113;
static int cache_page113(rede_app70 *r)
{
    while (cache_pos113 < N113_DNS_SLOTS)
    {
        rede_net70 q = {0};
        q.handle = 1;
        q.port = cache_pos113++;
        int rc = call105(&q, N113_DNS_CONTROL);
        if (rc == N70_AGAIN)
            continue;
        if (rc || !q.length || q.length > 253)
        {
            displaying113 = 0;
            return fail70(r, "DNS cache unavailable");
        }
        cache_count113++;
        bytes70(r, q.data, q.length);
        out70(r, "\n  IPv4: ");
        ip70(r, q.peer);
        out70(r, "  TTL: ");
        num70(r, q.ttl);
        out70(r, " sec\n");
        r->status = APP70_RUNNING;
        return 0;
    }
    displaying113 = 0;
    if (!cache_count113)
        out70(r, "DNS cache is empty.\n");
    return done70(r);
}
static int dns_config113(rede_app70 *r, char *tail)
{
    if (*tail)
    {
        rede_net70 q = {0};
        q.handle = 3;
        if (!eq70(tail, "dhcp"))
        {
            char *primary = token70(tail, &tail);
            if (!parse_ip70(primary, &q.ip) || !q.ip)
                return fail70(r, "Usage: IPCONFIG /DNS [primary [secondary] | dhcp]");
            if (*tail)
            {
                char *secondary = token70(tail, &tail);
                if (*tail || !parse_ip70(secondary, &q.dns) || !q.dns)
                    return fail70(r, "Invalid secondary DNS server");
            }
        }
        if (call105(&q, N113_DNS_CONTROL))
            return fail70(r, "DNS configuration failed (network.kmod required)");
        saved231(r, &q);
    }
    rede_dns113 d;
    if (dns_stats113(&d))
        return fail70(r, "DNS diagnostics unavailable (load network.kmod)");
    addr(r, "Primary DNS: ", d.primary);
    addr(r, "Secondary DNS: ", d.secondary);
    addr(r, "Last server: ", d.server);
    out70(r, "UDP queries/replies: ");
    num70(r, d.udp_tx);
    out70(r, "/");
    num70(r, d.udp_rx);
    out70(r, "\nTCP queries: ");
    num70(r, d.tcp_queries);
    out70(r, "\nCache hits: ");
    num70(r, d.cache_hits);
    out70(r, "\n");
    return done70(r);
}
int app_entry(rede_app70 *r)
{
    r->length = 0;
    if (r->op == APP70_STOP)
    {
        displaying113 = 0;
        return done70(r);
    }
    if (r->op == APP70_STEP && displaying113)
        return cache_page113(r);
    if (r->op != APP70_START)
        return done70(r);
    displaying113 = 0;
    if (eq70(r->input, "/displaydns"))
    {
        displaying113 = 1;
        cache_pos113 = cache_count113 = 0;
        return cache_page113(r);
    }
    if (eq70(r->input, "/flushdns"))
    {
        rede_net70 q = {0};
        q.handle = 2;
        if (call105(&q, N113_DNS_CONTROL))
            return fail70(r, "DNS cache unavailable");
        out70(r, "DNS cache flushed.\n");
        return done70(r);
    }
    if (r->input[0] == '/' && up70(r->input[1]) == 'D' && up70(r->input[2]) == 'N' &&
        up70(r->input[3]) == 'S' && (!r->input[4] || r->input[4] == ' '))
    {
        char *tail = r->input + 4;
        while (*tail == ' ')
            tail++;
        return dns_config113(r, tail);
    }
    if (eq70(r->input, "/adapters"))
    {
        rede_net70 q = {0};
        if (call105(&q, N105_ADAPTERS))
            return fail70(r, "Adapter enumeration unavailable");
        out70(r, q.local ? "Driver: rtl8139.sys\n" : "Driver: native fallback\n");
        for (unsigned i = 0; i + sizeof(rede_adapter105) <= q.length; i += sizeof(rede_adapter105))
        {
            rede_adapter105 a;
            for (unsigned j = 0; j < sizeof a; j++)
                ((uint8_t *)&a)[j] = q.data[i + j];
            out70(r, "Adapter ");
            num70(r, a.index);
            if (a.index == q.state)
                out70(r, " (selected)");
            out70(r, " RTL8139\nPCI: ");
            num70(r, (a.pci >> 16) & 255);
            out70(r, "/");
            num70(r, (a.pci >> 11) & 31);
            out70(r, "/");
            num70(r, (a.pci >> 8) & 7);
            out70(r, " Status: ");
            num70(r, a.status);
            out70(r, "\nDMA physical: ");
            num70(r, a.dma);
            out70(r, "\n");
            addr(r, "IPv4: ", a.ip);
            addr(r, "Gateway: ", a.gateway);
        }
        return done70(r);
    }
    if (*r->input && !eq70(r->input, "/ALL"))
    {
        rede_net70 q = {0};
        if (eq70(r->input, "/release"))
            q.handle = 0;
        else if (eq70(r->input, "/renew"))
            q.handle = 2;
        else
        {
            char *tail, *cmd = token70(r->input, &tail);
            if (eq70(cmd, "/adapter"))
            {
                q.handle = 1;
                if (!number70(tail, &q.peer, 255) || call105(&q, N105_ADAPTERS))
                    return fail70(r, "Adapter unavailable");
                out70(r, "Selected adapter ");
                num70(r, q.state);
                out70(r, "\n");
                saved231(r, &q);
                return done70(r);
            }
            if (!eq70(cmd, "/static"))
                return fail70(
                    r,
                    "Usage: IPCONFIG [/ALL | /ADAPTERS | /ADAPTER n | /RELEASE | /RENEW | /STATIC ip mask gateway dns | /DNS | /DISPLAYDNS | /FLUSHDNS]");
            uint32_t *a[] = {&q.ip, &q.mask, &q.gateway, &q.dns};
            for (unsigned i = 0; i < 4; i++)
            {
                char *v = token70(tail, &tail);
                if (!parse_ip70(v, a[i]))
                    return fail70(r, "Invalid IPv4 configuration");
            }
            if (*tail)
                return fail70(r, "Unexpected argument");
            q.handle = 1;
        }
        int config_rc = call105(&q, N105_CONFIG);
        if (config_rc == N121_GATEWAY_CONFLICT)
            return fail70(
                r, "Only one default gateway is allowed. Clear the other NIC gateway first.");
        if (config_rc)
            return fail70(r, "Configuration failed");
        saved231(r, &q);
        out70(r, q.handle == 2   ? "DHCP discovery started.\n"
                 : q.handle == 1 ? "Static IPv4 configured.\n"
                 : q.state       ? "DHCPRELEASE sent; local IPv4 released.\n"
                                 : "Local IPv4 released (DHCPRELEASE not sent).\n");
        return done70(r);
    }
    rede_net70 n;
    out70(r, "ReactOS DE IP configuration (Stage 113)\n\nLoopback adapter (local)\n");
    addr(r, "IPv4 address     : ", 0x7f000001);
    addr(r, "Subnet mask      : ", 0xff000000);
    int rc = RedeNetInfo(&n);
    out70(r, "\nEthernet adapter: RTL8139\n");
    if (n.reserved[0] != N92_ACK0 || n.reserved[1] != N92_ACK1)
        return fail70(r, "Network service unavailable or incompatible ABI");
    if (*r->input)
        details(r, &n);
    if (rc)
    {
        const char *why = "Adapter not initialized";
        switch (n.handle)
        {
        case N92_NIC_MISSING:
            why = "PCI device 10EC:8139 not found";
            break;
        case N92_NIC_DMA:
            why = "DMA memory unavailable";
            break;
        case N92_NIC_INIT:
            why = "Hardware initialization failed";
            break;
        case N92_NIC_LOST:
            why = "Device failure during polling";
            break;
        case N92_NIC_BAR:
            why = "PCI I/O BAR invalid";
            break;
        }
        out70(r, why);
        out70(r, "\n");
        return done70(r);
    }
    rede_net70 mode = {0};
    (void)call105(&mode, N105_STATS);
    if (*r->input)
    {
        const char *h = "0123456789ABCDEF";
        out70(r, "Physical address : ");
        for (unsigned i = 0; i < 6; i++)
        {
            char b[3] = {h[n.mac[i] >> 4], h[n.mac[i] & 15], 0};
            if (i)
                out70(r, "-");
            out70(r, b);
        }
        if (mode.state & N105_STATIC)
            out70(r, "\nDHCP enabled: No (static)\n");
        else
            out70(r, "\nDHCP enabled: Yes\n");
    }
    if (n.state != 3)
        out70(r, (mode.state & N105_RELEASED) ? "IPv4 configuration released\n"
                                              : "DHCP configuration pending\n");
    addr(r, "IPv4 address     : ", n.ip);
    addr(r, "Subnet mask      : ", n.mask);
    addr(r, "Default gateway  : ", n.gateway);
    rede_dns113 dns113;
    addr(r, "DNS server       : ", !dns_stats113(&dns113) ? dns113.primary : n.dns);
    if (*r->input)
    {
        out70(r, "Ethernet RX/TX queued/dropped: ");
        num70(r, n.peer);
        out70(r, "/");
        num70(r, n.rtt);
        out70(r, "/");
        num70(r, n.ttl);
        out70(r, "\nICMP diagnostic TX/RX: ");
        num70(r, n.port);
        out70(r, "/");
        num70(r, n.local);
        out70(r, "\n");
    }
    return done70(r);
}
