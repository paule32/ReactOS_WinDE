/* Included by net_kernel.c. The native owner is the only layer which can
 * see all NICs, and remains resident when the protocol module is switched. */
static net_state *egress231(u32 peer)
{
    int i = adapter127(peer, 0);
    return i < 0 ? 0 : &adapters105[i]->net;
}

/* A suppressed DHCP gateway is usable again after loss of the active NIC.
 * Never invent a gateway on a statically configured local-only interface. */
static void promote231(void)
{
    for (unsigned i = 0; i < count105; i++)
        if (default_gateway121(adapters105[i]))
            return;
    for (unsigned i = 0; i < count105; i++)
    {
        adapter105 *a = adapters105[i];
        if (bound127(i) && !a->net.static105 && a->dhcp_suppressed121)
        {
            a->net.gateway = a->dhcp_suppressed121;
            a->dhcp_suppressed121 = a->net.probe = 0;
            return;
        }
    }
}

static net_state *resolver231(u32 server)
{
    net_state *n = native_net_state();
    if (n && n->state == NET_BOUND && (server || n->dns || n->dns_override231))
        return n;
    for (unsigned i = 0; i < count105; i++)
    {
        net_state *other = &adapters105[i]->net;
        if (bound127(i) && (server || other->dns || other->dns_override231))
            return other;
    }
    return n;
}

/* Poll and cancellation belong to the same interface as START. DNS cache
 * ownership is separate from the per-server UDP/TCP transport interface. */
static int diagnostic_request231(rede_net70 *r)
{
    int dns = r->op >= N70_DNS_START;
    unsigned start = dns ? N70_DNS_START : N70_PING_START;
    net_state **slot = dns ? &dns_nic231 : &ping_nic231;
    net_state *n = *slot;
    if (r->op == start)
    {
        if (n)
        {
            reply121(r, N70_ERROR);
            return 0;
        }
        n = dns ? resolver231(r->peer) : egress231(r->peer);
        if (!dns && !n && r->peer != 0x7f000001u)
        {
            reply121(r, N127_NO_ROUTE);
            return 0;
        }
        if (n)
            n->egress231 = egress231;
    }
    int rc = net_request92(n, r);
    if (r->op == start)
    {
        if (!rc && !r->result)
            *slot = n;
    }
    else if (rc || r->result != N70_AGAIN)
        *slot = 0;
    return rc;
}

static void restore_routes231(adapter105 *a)
{
    if (a->net.state != NET_BOUND)
        return;
    for (unsigned j = 0; j < 8; j++)
    {
        const rede_route105 *t = &a->saved_routes231[j];
        u32 other;
        if (!t->gateway || (!t->mask && (a->net.gateway || other_gateway121(a, &other))))
            continue;
        /* Revalidate against the actual lease before publishing any route. */
        (void)net_route105(&a->net, t->ip, t->mask, t->gateway, 0);
    }
}

/* Supervisor-only snapshot/restore. Only administrative configuration is
 * serialized. DHCP lease contents, learned peers and handles never persist. */
static int profile231(rede_net70 *r)
{
    unsigned i = r->peer == ~0u ? selected105 : r->peer;
    unsigned len = r->length;
    reply121(r, N70_ERROR);
    if (i >= count105 || !adapters105[i]->enabled)
        return 0;
    adapter105 *a = adapters105[i];
    net_state *n = &a->net;
    rede_profile231 p = {0};
    for (unsigned k = 0; k < 6; k++)
        p.mac[k] = n->mac[k];
    if (!r->handle)
    {
        p.version = 1;
        p.manual = n->static105;
        if (p.manual)
        {
            p.ip = n->ip;
            p.mask = n->mask;
            p.gateway = n->gateway;
            p.dns = n->dns;
            p.secondary = n->dns_secondary113;
        }
        p.override_dns = n->dns_override231;
        p.override_secondary = n->dns_backup231;
        for (unsigned j = 0; j < 8; j++)
            p.routes[j] = a->saved_routes231[j];
        for (unsigned j = 0; j < sizeof p; j++)
            r->data[j] = ((u8 *)&p)[j];
        r->length = sizeof p;
    }
    else
    {
        if (len != sizeof p || r->handle > 2)
            return 0;
        for (unsigned j = 0; j < sizeof p; j++)
            ((u8 *)&p)[j] = r->data[j];
        for (unsigned j = 0; j < 6; j++)
            if (p.mac[j] != n->mac[j])
                return 0;
        if (p.version != 1 || p.manual > 1 || !dns_address159(p.override_dns) ||
            !dns_address159(p.override_secondary) || !dns_address159(p.dns) ||
            !dns_address159(p.secondary) || (!p.override_dns && p.override_secondary) ||
            (!p.dns && p.secondary))
            return 0;
        if (p.manual)
        {
            u32 gw;
            unsigned owner = p.gateway ? other_gateway121(a, &gw) : 0;
            adapter105 *old = owner ? adapters105[owner - 1] : 0;
            if (old && (old->net.static105 || !old->net.gateway))
                return 0;
            if (net_config105(n, p.ip, p.mask, p.gateway, p.dns))
                return 0;
            if (old)
                dhcp_gateway121(old);
            n->dns_secondary113 = p.secondary;
            a->dhcp_suppressed121 = 0;
        }
        else if (n->static105 || n->released105)
            net_dhcp105(n, 1);
        n->dns_override231 = p.override_dns;
        n->dns_backup231 = p.override_secondary;
        for (unsigned j = 0; j < 8; j++)
            a->saved_routes231[j] = p.routes[j];
        restore_routes231(a);
        if (r->handle == 2)
            selected105 = i;
    }
    r->result = N70_OK;
    return 0;
}

/* Process ownership is enforced by net_request117. The tag and target also
 * prevent a client handle from aliasing the echo listener or DNS socket. */
static int datagram231(rede_net70 *r)
{
    u32 len = r->length;
    reply121(r, N70_ERROR);
    if (r->op == N231_UDP_OPEN)
    {
        if (r->handle || !r->port || r->port > 65535 || r->local > 65535 ||
            !(r->peer >> 24) || (r->peer >> 24) >= 224 ||
            ((r->peer >> 24) == 127 && r->peer != 0x7f000001u))
            return 0;
        int i = adapter127(r->peer, 0);
        if (i < 0)
        {
            r->result = N127_NO_ROUTE;
            return 0;
        }
        net_state *n = &adapters105[i]->net;
        for (unsigned j = 0; j < (r->local ? 1u : 16u); j++)
        {
            u16 local = r->local ? (u16)r->local : (u16)(49152 + ((n->now + j) & 16383));
            int h = net_udp_bind(n, local);
            if (h < 1)
                continue;
            n->sockets[h - 1].target231 = r->peer;
            n->sockets[h - 1].remote231 = (u16)r->port;
            r->handle = ((u32)(i + 1) << 16) | N231_UDP_TAG | (unsigned)h;
            r->local = local;
            r->ip = n->ip;
            r->result = 0;
            return 0;
        }
        r->result = N127_NO_SLOTS;
        return 0;
    }
    unsigned tag = r->handle >> 16, h = (r->handle & 0xffffu) ^ N231_UDP_TAG;
    if (!tag || tag > count105 || !h || h > NET_SOCKETS)
        return 0;
    net_state *n = &adapters105[tag - 1]->net;
    net_socket *q = &n->sockets[h - 1];
    if (!q->target231)
        return 0;
    if (r->op == N231_UDP_CLOSE)
        r->result = net_udp_close(n, h);
    else if (!bound127(tag - 1))
        r->result = N70_OFFLINE;
    else if (r->op == N231_UDP_SEND)
    {
        r->result = net_udp_send(n, h, q->target231, q->remote231, r->data, len);
        if (!r->result)
            r->length = len;
    }
    else
    {
        int got = net_udp_recv(n, h, 0, 0, r->data, len);
        r->result = got < 0 ? got : 0;
        if (got >= 0)
            r->length = (unsigned)got;
    }
    return 0;
}
