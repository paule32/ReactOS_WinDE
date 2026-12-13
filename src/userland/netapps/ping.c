#include "common.h"
static uint32_t peer, count, tries, sent, received, next;
static int phase, local_reply;
static uint32_t ttl105, timeout105, debug105;
static void summary(rede_app70 *r)
{
    out70(r, "Attempts = ");
    num70(r, tries);
    out70(r, ", Not sent = ");
    num70(r, tries - sent);
    out70(r, "\nPackets: Sent = ");
    num70(r, sent);
    out70(r, ", Received = ");
    num70(r, received);
    out70(r, ", Lost = ");
    if (sent)
    {
        num70(r, sent - received);
        out70(r, " (");
        num70(r, (sent - received) * 100 / sent);
        out70(r, "% loss)");
    }
    else
        out70(r, "n/a (no packets sent)");
    out70(r, "\n");
    r->status = received == count ? APP70_DONE : APP70_FAILED;
    phase = 0;
}
static int numeric(const char *s)
{
    for (; *s; s++)
        if ((*s < '0' || *s > '9') && *s != '.')
            return 0;
    return 1;
}
static char *options105(char *input)
{
    char *host = 0, *tail = input;
    while (*tail)
    {
        char *arg = token70(tail, &tail);
        if (!*arg)
            break;
        if (*arg != '-' && *arg != '/')
        {
            if (host)
                return 0;
            host = arg;
            continue;
        }
        char *v = arg;
        while (*v && *v != ':')
            v++;
        if (*v)
            *v++ = 0;
        else
            v = 0;
        if (eq70(arg, "/debug"))
        {
            if (v)
                return 0;
            debug105 = 1;
            continue;
        }
        uint32_t *dst = 0, max = 0;
        if (eq70(arg, "-n") || eq70(arg, "/n"))
        {
            dst = &count;
            max = 100;
        }
        else if (eq70(arg, "-i") || eq70(arg, "/ttl"))
        {
            dst = &ttl105;
            max = 255;
        }
        else if (eq70(arg, "-w") || eq70(arg, "/w"))
        {
            dst = &timeout105;
            max = 60000;
        }
        if (!dst)
            return 0;
        if (!v)
            v = token70(tail, &tail);
        if (!number70(v, dst, max) || !*dst)
            return 0;
        if (dst == &timeout105)
            timeout105 = (timeout105 + 9) / 10;
    }
    return host;
}
int app_entry(rede_app70 *r)
{
    r->length = 0;
    r->status = APP70_RUNNING;
    if (r->op == APP70_STOP)
    {
        RedeDnsCancel();
        RedePingCancel();
        phase = 0;
        return done70(r);
    }
    if (r->op == APP70_START)
    {
        count = 4;
        ttl105 = 64;
        timeout105 = 100;
        debug105 = 0;
        tries = sent = received = 0;
        phase = local_reply = 0;
        char *host = options105(r->input);
        if (!host || !*host)
            return fail70(r, "Usage: PING [-n count] [-i ttl] [-w ms] [/debug] host");
        if (!parse_ip70(host, &peer))
        {
            if (numeric(host))
                return fail70(r, "Invalid IPv4 address");
            int dns_rc = RedeDnsStart(host);
            if (dns_rc)
                return fail70(r, dns_error113(dns_rc));
            phase = 1;
            out70(r, "Resolving host...\n");
            return 0;
        }
        phase = 2;
        next = 0;
    }
    if (phase == 1)
    {
        int rc = RedeDnsPoll(&peer);
        if (rc == N70_AGAIN)
            return 0;
        if (rc)
            return fail70(r, dns_error113(rc));
        phase = 2;
        next = 0;
    }
    if (phase == 2)
    {
        if (next)
        {
            rede_net70 info = {.state = N231_DEST, .peer = peer};
            if (call105(&info, N70_INFO) || info.state != 3)
            {
                out70(r, "Network configuration lost.\n");
                summary(r);
                return 0;
            }
            if (!due70(info.now, next))
                return 0;
        }
        if (!tries)
        {
            out70(r, "Pinging ");
            ip70(r, peer);
            out70(r, " with 32 bytes of data:\n");
            if (debug105)
            {
                out70(r, "Diagnostic request TTL=");
                num70(r, ttl105);
                out70(r, " timeout(ms)=");
                num70(r, timeout105 * 10);
                out70(r, "\n");
            }
        }
        tries++;
        int rc = RedePingStartEx(peer, ttl105, timeout105);
        if (rc)
        {
            out70(r, rc == N70_OFFLINE ? "Network adapter not ready (DHCP required).\n"
                                       : rc == N127_NO_ROUTE ? "No route to destination.\n" : "ICMP start failed.\n");
            summary(r);
            return 0;
        }
        phase = 3;
    }
    if (phase == 3)
    {
        uint32_t rtt = 0, ttl = 0, flags = 0;
        int rc = RedePingPollEx(&rtt, &ttl, &flags);
        if (rc == N70_AGAIN)
            return 0;
        if (flags & N92_SENT)
            sent++;
        if (!rc && (flags & N92_REPLY) && ttl)
        {
            received++;
            local_reply = (flags & N92_LOCAL) != 0;
            out70(r, "Reply from ");
            ip70(r, peer);
            out70(r, ": bytes=32 time=");
            num70(r, rtt * 10);
            out70(r, "ms TTL=");
            num70(r, ttl);
            if (local_reply)
                out70(r, " (local)");
            out70(r, "\n");
            if (debug105 && !local_reply)
            {
                rede_net70 q = {.state = N231_DEST, .peer = peer};
                if (!call105(&q, N105_STATS))
                {
                    out70(r, "Validated ICMP Echo Reply id=0x5246 seq=");
                    num70(r, q.port);
                    out70(r, " source=");
                    ip70(r, q.peer);
                    out70(r, " destination=");
                    ip70(r, q.ip);
                    out70(r, "\n");
                }
            }
        }
        else
            out70(r, rc == N70_TIMEOUT
                         ? (flags & N92_SENT ? "Request timed out.\n"
                                             : "Destination unreachable (ARP timeout).\n")
                         : "ICMP request failed.\n");
        if (tries >= count || rc == N70_OFFLINE || rc == N70_ERROR)
        {
            summary(r);
            return 0;
        }
        phase = 2;
        next = local_reply ? 0 : now70() + 100;
    }
    return 0;
}
