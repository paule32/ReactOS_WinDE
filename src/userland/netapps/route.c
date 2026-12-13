#include "common.h"
static void row105(rede_app70 *r, uint32_t ip, uint32_t mask, uint32_t gw)
{
    ip70(r, ip);
    out70(r, " ");
    ip70(r, mask);
    out70(r, " ");
    if (gw)
        ip70(r, gw);
    else
        out70(r, "On-link");
    out70(r, "\n");
}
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
    if (*r->input && !eq70(r->input, "print"))
    {
        char *tail, *cmd = token70(r->input, &tail);
        q.handle = eq70(cmd, "add") ? 1 : eq70(cmd, "delete") ? 2 : 0;
        if (!q.handle)
            return fail70(r, "Usage: ROUTE PRINT | ADD ip mask gateway | DELETE ip mask");
        char *v = token70(tail, &tail);
        if (!parse_ip70(v, &q.ip))
            return fail70(r, "Invalid network");
        v = token70(tail, &tail);
        if (!parse_ip70(v, &q.mask))
            return fail70(r, "Invalid mask");
        if (q.handle == 1)
        {
            v = token70(tail, &tail);
            if (!parse_ip70(v, &q.gateway))
                return fail70(r, "Invalid gateway");
        }
        if (*tail)
            return fail70(r, "Unexpected argument");
    }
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
    int rc = call105(&q, N105_ROUTE);
    if (rc == N121_GATEWAY_CONFLICT)
        return fail70(r, "Only one default gateway is allowed. Clear the existing gateway first.");
    if (rc)
        return fail70(r, "Route operation failed");
    if (q.handle)
    {
        out70(r, q.now == N231_SAVED ? "Route saved to registry.\n" : "Volatile route updated.\n");
        return done70(r);
    }
    out70(r, "Network  Mask  Gateway\n");
    if (page231 <= 1 && q.length <= 7 * sizeof(rede_route105))
        row105(r, 0x7f000000, 0xff000000, 0);
    if (q.state == 3)
    {
        if (q.gateway)
            row105(r, 0, 0, q.gateway);
        row105(r, q.ip & q.mask, q.mask, 0);
    }
    for (unsigned i = 0; i + sizeof(rede_route105) <= q.length; i += sizeof(rede_route105))
    {
        rede_route105 a;
        for (unsigned j = 0; j < sizeof a; j++)
            ((uint8_t *)&a)[j] = q.data[i + j];
        row105(r, a.ip, a.mask, a.gateway);
    }
    if (page231 < total231)
    {
        r->status = APP70_RUNNING;
        return 0;
    }
    return done70(r);
}
