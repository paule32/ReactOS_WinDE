#include "common.h"
#include "../shell32/abi.h"
static void addr(rede_app70 *r, const char *s, uint32_t ip)
{
    out70(r, s);
    ip70(r, ip);
    out70(r, "\n");
}
/* Stage127: iterate both NICs and all result pages. The application ABI
 * has a 512 byte output buffer, so return at most seven rows per step. */
static unsigned mode127, which127, count127, cursor127, off127, header127;
static rede_adapter105 adapters127[2];
static rede_net70 page127;
static const char *state127(unsigned s)
{
    static const char *names[] = {"CLOSED",     "SYN-SENT",   "ESTABLISHED", "FIN-WAIT-1",
                                  "FIN-WAIT-2", "CLOSE-WAIT", "LAST-ACK",    "CLOSING",
                                  "TIME-WAIT",  "ERROR",      "SYN-RECV"};
    return s < sizeof names / sizeof names[0] ? names[s] : "?";
}
static void pair127_out(rede_app70 *r, const char *name, uint32_t a, uint32_t b)
{
    out70(r, name);
    num70(r, a);
    out70(r, "/");
    num70(r, b);
    out70(r, "\n");
}
static int next127(rede_app70 *r)
{
    if (which127 >= count127)
    {
        mode127 = 0;
        return done70(r);
    }
    rede_adapter105 *a = &adapters127[which127];
    if (!header127)
    {
        out70(r, a->index ? "NIC B " : "NIC A ");
        ip70(r, a->ip);
        out70(r, "\n");
        header127 = 1;
    }
    if (mode127 == 2)
    {
        rede_net70 q = {0};
        q.peer = a->index;
        if (call105(&q, N127_TCP_DIAG) || q.length != sizeof(rede_tcp127))
            out70(r, "TCP diagnostics unavailable.\n");
        else
        {
            rede_tcp127 d;
            for (unsigned i = 0; i < sizeof d; i++)
                ((uint8_t *)&d)[i] = q.data[i];
            pair127_out(r, "Wire SYN/SYN-ACK: ", d.syn_rx, d.synack_tx);
            pair127_out(r, "Wire established/accept: ", d.wire_established, d.accept_count);
            pair127_out(r, "No listener/bad TCP: ", d.no_listener, d.bad_tcp);
            pair127_out(r, "Local connect/refused: ", d.local_connect, d.local_refused);
            pair127_out(r, "Route wait/timeout: ", d.route_wait, d.timeout);
            pair127_out(r, "Ether RX/TX: ", d.ether_rx, d.ether_tx);
            pair127_out(r, "Dropped/driver errors: ", d.ether_drop, d.driver_errors);
        }
        which127++;
        header127 = 0;
    }
    else
    {
        if (off127 == page127.length)
        {
            page127 = (rede_net70){0};
            page127.handle = ((a->index + 1u) << 16) | cursor127;
            off127 = 0;
            if (call105(&page127, N105_STATS) || page127.length > sizeof page127.data ||
                page127.length % 24)
            {
                out70(r, "Socket details unavailable.\n");
                which127++;
                cursor127 = header127 = 0;
                page127.length = 0;
                return which127 < count127 ? (r->status = APP70_RUNNING, 0)
                                           : (mode127 = 0, done70(r));
            }
        }
        unsigned rows = 0;
        while (off127 < page127.length && rows < 7)
        {
            uint32_t v[6];
            for (unsigned j = 0; j < 24; j++)
                ((uint8_t *)v)[j] = page127.data[off127 + j];
            off127 += 24;
            rows++;
            out70(r, v[0] == 2 ? "UDP " : v[0] == 3 ? "TCP LISTEN " : "TCP ");
            ip70(r, v[0] == 1 && v[4] == 0x7f000001u ? v[4] : a->ip);
            out70(r, ":");
            num70(r, v[3]);
            if (v[0] != 3)
            {
                out70(r, " -> ");
                ip70(r, v[4]);
                out70(r, ":");
                num70(r, v[5]);
                if (v[0] == 1)
                {
                    out70(r, " ");
                    out70(r, state127(v[2]));
                }
            }
            out70(r, "\n");
        }
        if (off127 == page127.length)
        {
            cursor127 = page127.handle;
            if (!cursor127)
            {
                which127++;
                header127 = 0;
            }
            page127.length = off127 = 0;
        }
    }
    if (which127 >= count127)
    {
        mode127 = 0;
        return done70(r);
    }
    r->status = APP70_RUNNING;
    return 0;
}
int app_entry(rede_app70 *r)
{
    r->length = 0;
    if (r->op == APP70_STOP)
    {
        mode127 = 0;
        return done70(r);
    }
    if (r->op == APP70_STEP && mode127)
        return next127(r);
    if (r->op != APP70_START)
        return done70(r);
    mode127 = 0;
    if (eq70(r->input, "-a") || eq70(r->input, "-tcp"))
    {
        rede_net70 q = {0};
        if (call105(&q, N105_ADAPTERS) || q.length % sizeof(rede_adapter105) ||
            q.length > sizeof adapters127 || !q.length)
            return fail70(r, "No network adapter information");
        count127 = q.length / sizeof(rede_adapter105);
        for (unsigned i = 0; i < q.length; i++)
            ((uint8_t *)adapters127)[i] = q.data[i];
        mode127 = eq70(r->input, "-tcp") ? 2 : 1;
        which127 = cursor127 = off127 = header127 = 0;
        page127 = (rede_net70){0};
        return next127(r);
    }
    if (eq70(r->input, "-s"))
    {
        rede_net70 q = {0};
        if (call105(&q, N105_STATS))
            return fail70(r, "Network statistics unavailable");
        out70(r, "Last diagnostic destination: ");
        ip70(r, q.peer);
        out70(r, "\nICMP sequence: ");
        num70(r, q.port);
        out70(r, "\nReply TTL: ");
        num70(r, q.ttl);
        out70(r, "\nRTT (ms): ");
        num70(r, q.rtt * 10);
        out70(r, "\n");
        return done70(r);
    }
    if (*r->input)
        return fail70(r, "Usage: NETSTAT [-a | -s | -tcp]");
    rede_net70 n;
    out70(r, "ReactOS DE Device / Network Status\nLoopback: 127.0.0.1 (local)\n");
    if (RedeNetInfo(&n))
    {
        out70(r, "RTL8139: unavailable; run IPCONFIG /ALL\n");
    }
    else
    {
        out70(r, n.state == 3 ? "RTL8139: IPv4 bound\n" : "RTL8139: IPv4 not bound\n");
        addr(r, "IP: ", n.ip);
        addr(r, "Gateway: ", n.gateway);
        addr(r, "DNS: ", n.dns);
    }
    rede_net70 d = {0};
    d.version = REDE_NET70_ABI;
    d.op = N70_DEVICE78;
    d.result = N70_ERROR;
    if (RedeNetCall(&d) || d.result || d.reserved[0] != N92_ACK0 || d.reserved[1] != N92_ACK1)
        out70(r, "Device status unavailable\n");
    else
    {
        out70(r, d.state & 1 ? (d.state & 2 ? "C: FAT32 mounted (read/write)\n"
                                            : "C: FAT32 mounted (read-only)\n")
                             : "C: not mounted\n");
        out70(r, d.state & 4 ? "D: CD-ROM mounted\n" : "D: CD-ROM unavailable\n");
        out70(r, !(d.state & 8)    ? "USB storage driver disabled\n"
                 : !(d.state & 16) ? "E: USB not mounted\n"
                 : d.state & 32    ? "E: USB FAT32 (read/write)\n"
                                   : "E: USB FAT32 (read-only)\n");
        if (d.state & 16)
        {
            out70(r, "USB media generation: ");
            num70(r, d.handle);
            out70(r, "\n");
        }
    }
    return done70(r);
}
