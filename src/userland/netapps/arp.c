#include "common.h"
/* One adapter per output page, without switching the configuration NIC. */
static unsigned page231, total231;
int app_entry(rede_app70 *r)
{
    r->length = 0;
    rede_net70 q = {0};
    if (r->op == APP70_STEP && page231 < total231)
        goto display;
    page231 = total231 = 0;
    if (r->op != APP70_START)
        return done70(r);
    if (eq70(r->input, "-d *"))
        q.handle = 1;
    else if (*r->input && !eq70(r->input, "-a"))
        return fail70(r, "Usage: ARP -a | -d *");
    if (!q.handle)
    {
        rede_net70 list = {0};
        if (!call105(&list, N105_ADAPTERS) && list.length <= 2 * sizeof(rede_adapter105))
            total231 = list.length / sizeof(rede_adapter105);
    }
display:
    if (total231)
    {
        q.local = ++page231;
        out70(r, "Adapter ");
        num70(r, page231 - 1);
        out70(r, "\n");
    }
    if (call105(&q, N105_ARP))
        return fail70(r, "ARP unavailable");
    if (q.handle)
    {
        out70(r, "ARP cache cleared.\n");
        return done70(r);
    }
    out70(r, "IPv4 address       MAC address       TTL (ms)\n");
    for (unsigned i = 0; i + sizeof(rede_arp105) <= q.length; i += sizeof(rede_arp105))
    {
        rede_arp105 a;
        for (unsigned j = 0; j < sizeof a; j++)
            ((uint8_t *)&a)[j] = q.data[i + j];
        ip70(r, a.ip);
        out70(r, "  ");
        const char *h = "0123456789ABCDEF";
        for (unsigned j = 0; j < 6; j++)
        {
            char b[] = {h[a.mac[j] >> 4], h[a.mac[j] & 15], 0};
            if (j)
                out70(r, ":");
            out70(r, b);
        }
        out70(r, "  ");
        num70(r, a.expires * 10);
        out70(r, "\n");
    }
    if (page231 < total231)
    {
        r->status = APP70_RUNNING;
        return 0;
    }
    return done70(r);
}
