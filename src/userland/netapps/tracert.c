#include "common.h"
static uint32_t target, hop;
static int phase;
int app_entry(rede_app70 *r)
{
    r->length = 0;
    r->status = APP70_RUNNING;
    rede_net70 q = {0};
    if (r->op == APP70_STOP)
    {
        call105(&q, N70_PING_CANCEL);
        RedeDnsCancel();
        phase = 0;
        return done70(r);
    }
    if (r->op == APP70_START)
    {
        char *tail, *host = token70(r->input, &tail);
        if (eq70(host, "-d"))
            host = token70(tail, &tail);
        if (!*host || *tail)
            return fail70(r, "Usage: TRACERT [-d] host");
        hop = 1;
        if (!parse_ip70(host, &target))
        {
            if (RedeDnsStart(host))
                return fail70(r, "DNS unavailable");
            phase = 1;
        }
        else
            phase = 2;
    }
    if (phase == 1)
    {
        int rc = RedeDnsPoll(&target);
        if (rc == N70_AGAIN)
            return 0;
        if (rc)
            return fail70(r, "DNS failed");
        phase = 2;
    }
    if (phase == 2)
    {
        q.peer = target;
        q.ttl = hop;
        q.rtt = 100;
        q.state = N105_TRACE;
        if (call105(&q, N70_PING_START))
            return fail70(r, "Trace start failed");
        phase = 3;
        return 0;
    }
    if (phase == 3)
    {
        int rc = call105(&q, N70_PING_POLL);
        if (rc == N70_AGAIN)
            return 0;
        num70(r, hop);
        out70(r, "  ");
        if (!rc && q.peer == target && (q.state & N92_SENT) && (q.state & (N92_REPLY | N105_HOP)) &&
            q.ttl)
        {
            num70(r, q.rtt * 10);
            out70(r, " ms  ");
            ip70(r, (q.state & N105_HOP) ? q.ip : target);
            out70(r, "\n");
            if (q.state & N92_REPLY)
            {
                phase = 0;
                return done70(r);
            }
        }
        else if (rc == N70_TIMEOUT)
            out70(r, "* Request timed out\n");
        else
        {
            phase = 0;
            return fail70(r, "Trace failed");
        }
        if (++hop > 30)
        {
            phase = 0;
            return fail70(r, "Hop limit reached");
        }
        phase = 2;
    }
    return 0;
}
