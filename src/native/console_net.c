/* Native console networking commands. All work is bounded and driven by
 * the existing idle loop, with no sleeping or spinning inside a command. */
#include "console.h"
#ifdef REDE_NETWORK30
static char upper(char c)
{
    return c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
}
static int eq(const char *a, const char *b)
{
    while (*a && upper(*a) == upper(*b))
    {
        a++;
        b++;
    }
    return upper(*a) == upper(*b);
}
static char *text(char *p, const char *s)
{
    while (*s)
        *p++ = *s++;
    *p = 0;
    return p;
}
static char *number(char *p, u32 v)
{
    char b[10];
    u32 n = 0;
    do
    {
        b[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        *p++ = b[--n];
    *p = 0;
    return p;
}
static char *addr(char *p, u32 ip)
{
    for (u32 i = 0; i < 4; i++)
    {
        p = number(p, (ip >> (24 - i * 8)) & 255);
        if (i != 3)
            *p++ = '.';
    }
    *p = 0;
    return p;
}
#ifndef REDE_FREESTANDING
static void address(con_state *s, const char *label, u32 ip)
{
    char b[80];
    addr(text(b, label), ip);
    con_output(s, b);
}
#endif
static int parse_ip(const char *p, u32 *out)
{
    u32 ip = 0;
    for (u32 i = 0; i < 4; i++)
    {
        u32 n = 0, k = 0;
        while (*p >= '0' && *p <= '9')
        {
            if (++k > 3)
                return -1;
            n = n * 10 + (u32)(*p++ - '0');
        }
        if (!k || n > 255)
            return -1;
        ip = (ip << 8) | n;
        if (i < 3 && *p++ != '.')
            return -1;
    }
    if (*p)
        return -1;
    *out = ip;
    return 0;
}
static int due(u32 now, u32 deadline)
{
    return (int32_t)(now - deadline) >= 0;
}
static int allowed(u32 ip)
{
    return ip && ip != 0xffffffffu && (ip >> 24) > 0 && (ip >> 24) < 224;
}
/* Historical host-only console model; never compiled into the guest kernel. */
#ifndef REDE_FREESTANDING
static void ipconfig(con_state *s, net_state *n, const char *arg)
{
    if (eq(arg, "/?"))
    {
        con_output(s, "IPCONFIG.EXE [/ALL]");
        return;
    }
    if (*arg && !eq(arg, "/all"))
    {
        con_output(s, "Usage: IPCONFIG.EXE [/ALL]");
        return;
    }
    con_output(s, "ReactOS DE IP configuration");
    con_output(s, "");
    con_output(s, "Loopback adapter (local)");
    address(s, "IPv4 address     : ", NET_IP(127, 0, 0, 1));
    address(s, "Subnet mask      : ", NET_IP(255, 0, 0, 0));
    if (!n)
    {
        con_output(s, "Ethernet adapter: RTL8139 not available");
        return;
    }
    con_output(s, "Ethernet adapter: RTL8139");
    if (*arg)
    {
        char b[80], *p = text(b, "Physical address : ");
        const char *hex = "0123456789ABCDEF";
        for (u32 i = 0; i < 6; i++)
        {
            if (i)
                *p++ = '-';
            *p++ = hex[n->mac[i] >> 4];
            *p++ = hex[n->mac[i] & 15];
        }
        *p = 0;
        con_output(s, b);
        con_output(s, "DHCP enabled     : Yes");
    }
    if (n->state != NET_BOUND)
        con_output(s, "DHCP configuration pending");
    address(s, "IPv4 address     : ", n->state == NET_BOUND ? n->ip : 0);
    address(s, "Subnet mask      : ", n->state == NET_BOUND ? n->mask : 0);
    address(s, "Default gateway  : ", n->state == NET_BOUND ? n->gateway : 0);
    address(s, "DNS server       : ", n->state == NET_BOUND ? n->dns : 0);
    if (*arg)
        address(s, "DHCP server      : ", n->state == NET_BOUND ? n->server : 0);
}
#endif
enum
{
    DNS_SEND = 1,
    DNS_WAIT,
    ECHO_SEND,
    ECHO_WAIT,
    ECHO_DELAY
};
void con_net_cancel(con_state *s, net_state *n)
{
    if (n)
    {
        if (s->job.socket > 0)
            net_udp_close(n, s->job.socket);
        net_ping_cancel(n);
    }
    s->job.socket = 0;
    s->job.phase = 0;
}
static void summary(con_state *s, net_state *n)
{
    char b[100], *p = text(b, "Packets: Sent = ");
    p = number(p, s->job.sent);
    p = text(p, ", Received = ");
    p = number(p, s->job.received);
    p = text(p, ", Lost = ");
    if (s->job.sent)
        number(p, s->job.sent - s->job.received);
    else
        text(p, "n/a (no packets sent)");
    con_output(s, b);
    if (!s->job.sent)
        con_output(s, "No packets sent.");
    if (s->job.sent < s->job.attempts)
        con_output(s, "Some attempts failed before a packet could be sent.");
    con_net_cancel(s, n);
}
static void begin_echo(con_state *s, u32 now)
{
    char b[100];
    char *p = addr(text(b, "Pinging "), s->job.target);
    text(p, " with 32 bytes of data:");
    con_output(s, b);
    s->job.phase = ECHO_SEND;
    s->job.deadline = now + 300;
}
static void next_echo(con_state *s, net_state *n, u32 now)
{
    if (s->job.attempts >= s->job.total)
        summary(s, n);
    else
    {
        s->job.phase = ECHO_DELAY;
        s->job.next = now + 100;
    }
}
static void reply(con_state *s, u32 rtt, u8 ttl, int local)
{
    char b[100], *p = addr(text(b, "Reply from "), s->job.target);
    p = text(p, ": bytes=32 time");
    if (rtt)
    {
        p = text(p, "=");
        p = number(p, rtt * 10);
    }
    else
        p = text(p, "<10");
    p = text(p, "ms TTL=");
    p = number(p, ttl);
    if (local)
        text(p, " (local)");
    con_output(s, b);
    s->job.received++;
}
static int parse_args(const char *arg, char *host, u32 *count)
{
    *count = 4;
    while (*arg == ' ')
        arg++;
    if (arg[0] == '-' && upper(arg[1]) == 'N' && arg[2] == ' ')
    {
        arg += 3;
        while (*arg == ' ')
            arg++;
        u32 c = 0, k = 0;
        while (*arg >= '0' && *arg <= '9')
        {
            if (++k > 3)
                return -1;
            c = c * 10 + (u32)(*arg++ - '0');
        }
        if (!k || !c || c > 100 || *arg != ' ')
            return -1;
        *count = c;
        while (*arg == ' ')
            arg++;
    }
    u32 len = 0;
    while (*arg && *arg != ' ')
    {
        if (len >= CON_LINE - 1)
            return -1;
        host[len++] = *arg++;
    }
    host[len] = 0;
    while (*arg == ' ')
        arg++;
    return !len || *arg ? -1 : 0;
}
int con_ping_start(con_state *s, net_state *n, const char *host, u32 count)
{
    con_net_job *j = &s->job;
    if (!host || !count || count > 100 || j->phase)
        return -1;
    u32 k = 0;
    while (host[k])
    {
        if (k >= CON_LINE - 1)
            return -1;
        j->host[k] = host[k];
        k++;
    }
    j->host[k] = 0;
    j->total = count;
    j->sent = j->received = j->attempts = 0;
    j->socket = 0;
    j->phase = 0;
    j->target = 0;
    int numeric = parse_ip(j->host, &j->target) == 0;
    if (!numeric)
    {
        int digits = 1;
        for (const char *p = j->host; *p; p++)
            if ((*p < '0' || *p > '9') && *p != '.')
                digits = 0;
        if (digits)
        {
            con_output(s, "Invalid IPv4 address");
            return 1;
        }
    }
    if (numeric &&
        (!allowed(j->target) || ((j->target >> 24) == 127 && j->target != NET_IP(127, 0, 0, 1))))
    {
        con_output(s, "Unsupported IPv4 address");
        return 1;
    }
    if (numeric && j->target == NET_IP(127, 0, 0, 1))
    {
        begin_echo(s, n ? n->now : 0);
        return 1;
    }
    if (!n || n->state != NET_BOUND)
    {
        con_output(s, "Network adapter not ready (DHCP required)");
        con_output(s, "No packets sent.");
        return 1;
    }
    if (numeric)
    {
        begin_echo(s, n->now);
        return 1;
    }
    u8 q[256];
    j->dns_id = (u16)(n->now ^ n->xid ^ n->ident);
    if (!n->dns || net_dns_query(q, sizeof q, j->dns_id, j->host) < 0)
    {
        con_output(s, "Invalid host name or DNS server unavailable");
        return 1;
    }
    /* Dedicated socket, never consume DHCP or diagnostic echo traffic. */
    for (u32 i = 0; i < 8; i++)
    {
        int h = net_udp_bind(n, (u16)(49152u + ((n->now + i) & 0x3fffu)));
        if (h > 0)
        {
            j->socket = h;
            break;
        }
    }
    if (!j->socket)
    {
        con_output(s, "No free DNS socket");
        return 1;
    }
    j->phase = DNS_SEND;
    j->deadline = n->now + 300;
    con_output(s, "Resolving host name...");
    return 1;
}
int con_net_command(con_state *s, net_state *n, const char *cmd, const char *arg)
{
    if (eq(cmd, "ipconfig") || eq(cmd, "ipconfig.exe"))
    {
#ifndef REDE_FREESTANDING
        ipconfig(s, n, arg);
#else
        con_output(s, "IPCONFIG.EXE requires a Ring-3 console (dBASE or DOS Prompt).");
#endif
        return 1;
    }
    if (!eq(cmd, "ping") && !eq(cmd, "ping.exe"))
        return 0;
    char host[CON_LINE];
    u32 count;
    if (eq(arg, "/?") || parse_args(arg, host, &count))
    {
        con_output(s, "Usage: PING.EXE [-n count] IPv4-address | hostname");
        con_output(s, "count: 1-100 (default 4); Ctrl+C cancels");
        return 1;
    }
    con_ping_start(s, n, host, count);
    return 1;
}
int con_net_tick(con_state *s, net_state *n, u32 now)
{
    con_net_job *j = &s->job;
    if (!j->phase)
        return 0;
    int local =
        j->target == NET_IP(127, 0, 0, 1) || (n && n->state == NET_BOUND && j->target == n->ip);
    if (!local && (!n || n->state != NET_BOUND))
    {
        con_output(s, "Network configuration lost");
        if (j->phase >= ECHO_SEND)
            summary(s, n);
        else
            con_net_cancel(s, n);
        return 1;
    }
    if (j->phase == DNS_SEND || j->phase == DNS_WAIT)
    {
        u8 q[256];
        int qlen = net_dns_query(q, sizeof q, j->dns_id, j->host);
        if (qlen < 0)
        {
            con_output(s, "DNS query error");
            con_net_cancel(s, n);
            return 1;
        }
        if (j->phase == DNS_SEND)
        {
            int r = net_udp_send(n, j->socket, n->dns, 53, q, (u32)qlen);
            if (!r)
            {
                j->phase = DNS_WAIT;
                j->deadline = now + 300;
            }
            else if (r != -2 || due(now, j->deadline))
            {
                con_output(s, "DNS send failed or ARP timed out");
                con_net_cancel(s, n);
                return 1;
            }
        }
        else
        {
            u8 b[NET_UDP_MAX];
            u32 peer, ip;
            u16 port;
            int len = net_udp_recv(n, j->socket, &peer, &port, b, sizeof b);
            if (len >= qlen && peer == n->dns && port == 53)
            {
                int match = 1;
                for (int i = 12; i < qlen; i++)
                    if (upper((char)b[i]) != upper((char)q[i]))
                    {
                        match = 0;
                        break;
                    }
                if (match && !net_dns_answer(b, (u32)len, j->dns_id, &ip) && allowed(ip) &&
                    (ip >> 24) != 127)
                {
                    net_udp_close(n, j->socket);
                    j->socket = 0;
                    j->target = ip;
                    begin_echo(s, now);
                    return 1;
                }
            }
            if (due(now, j->deadline))
            {
                con_output(s, "DNS lookup timed out or no IPv4 answer");
                con_net_cancel(s, n);
                return 1;
            }
        }
        return 0;
    }
    if (j->phase == ECHO_DELAY)
    {
        if (!due(now, j->next))
            return 0;
        j->phase = ECHO_SEND;
        j->deadline = now + 300;
    }
    if (j->phase == ECHO_SEND)
    {
        if (local)
        {
            j->attempts++;
            j->sent++;
            reply(s, 0, 64, 1);
            next_echo(s, n, now);
            return 1;
        }
        int r = net_ping_query(n, j->target);
        if (!r)
        {
            j->attempts++;
            j->sent++;
            j->phase = ECHO_WAIT;
            j->deadline = now + 100;
            return 0;
        }
        if (r != -2 || due(now, j->deadline))
        {
            j->attempts++;
            con_output(s, r == -2 ? "Destination unreachable (ARP timeout)"
                                  : "Unable to send ICMP request");
            next_echo(s, n, now);
            return 1;
        }
        return 0;
    }
    if (j->phase == ECHO_WAIT)
    {
        u32 rtt;
        u8 ttl;
        if (net_ping_result_for(n, j->target, &rtt, &ttl))
        {
            reply(s, rtt, ttl, 0);
            next_echo(s, n, now);
            return 1;
        }
        if (due(now, j->deadline))
        {
            net_ping_cancel(n);
            con_output(s, "Request timed out");
            next_echo(s, n, now);
            return 1;
        }
    }
    return 0;
}
#endif
