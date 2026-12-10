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
int app_entry(rede_app70 *r)
{
    r->length = 0;
    if (r->op != APP70_START)
        return done70(r);
    rede_net70 q = {0};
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
    int rc = call105(&q, N105_ROUTE);
    if (rc == N121_GATEWAY_CONFLICT)
        return fail70(r, "Only one default gateway is allowed. Clear the existing gateway first.");
    if (rc)
        return fail70(r, "Route operation failed");
    if (q.handle)
    {
        out70(r, "Volatile route updated.\n");
        return done70(r);
    }
    out70(r, "Network  Mask  Gateway\n");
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
    return done70(r);
}
