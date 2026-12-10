#ifndef REDE_NETAPP_COMMON70_H
#define REDE_NETAPP_COMMON70_H
#include "../shell32/app.h"
#include "../ws2_32/ws2_32.h"
static inline unsigned len70(const char *s)
{
    unsigned n = 0;
    while (s[n])
        n++;
    return n;
}
static inline int up70(int c)
{
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}
static inline int eq70(const char *a, const char *b)
{
    while (*a && up70(*a) == up70(*b))
    {
        a++;
        b++;
    }
    return !*a && !*b;
}
static inline void out70(rede_app70 *r, const char *s)
{
    while (*s && r->length < APP70_OUT)
        r->output[r->length++] = (uint8_t)*s++;
}
static inline void bytes70(rede_app70 *r, const void *p, unsigned n)
{
    const uint8_t *b = p;
    while (n-- && r->length < APP70_OUT)
        r->output[r->length++] = *b++;
}
static inline void num70(rede_app70 *r, uint32_t n)
{
    char b[11];
    unsigned i = 0;
    do
    {
        b[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i && r->length < APP70_OUT)
        r->output[r->length++] = (uint8_t)b[--i];
}
static inline void ip70(rede_app70 *r, uint32_t ip)
{
    for (unsigned i = 0; i < 4; i++)
    {
        num70(r, (ip >> (24 - i * 8)) & 255);
        if (i != 3)
            out70(r, ".");
    }
}
static inline int parse_ip70(const char *s, uint32_t *out)
{
    uint32_t ip = 0;
    for (unsigned i = 0; i < 4; i++)
    {
        unsigned n = 0, k = 0;
        while (*s >= '0' && *s <= '9')
        {
            if (++k > 3)
                return 0;
            n = n * 10 + (unsigned)(*s++ - '0');
        }
        if (!k || n > 255)
            return 0;
        ip = (ip << 8) | n;
        if (i < 3 && *s++ != '.')
            return 0;
    }
    if (*s)
        return 0;
    *out = ip;
    return 1;
}
static inline char *token70(char *s, char **tail)
{
    while (*s == ' ')
        s++;
    char *p = s;
    while (*p && *p != ' ')
        p++;
    if (*p)
        *p++ = 0;
    while (*p == ' ')
        p++;
    *tail = p;
    return s;
}
static inline int number70(const char *s, uint32_t *value, uint32_t max)
{
    uint32_t v = 0;
    if (!*s)
        return 0;
    while (*s)
    {
        if (*s < '0' || *s > '9' || v > max / 10u)
            return 0;
        v = v * 10u + (unsigned)(*s++ - '0');
        if (v > max)
            return 0;
    }
    *value = v;
    return 1;
}
static inline void prompt70(rede_app70 *r, const char *s, int secret)
{
    unsigned i = 0;
    while (s[i] && i < sizeof r->prompt - 1)
    {
        r->prompt[i] = s[i];
        i++;
    }
    r->prompt[i] = 0;
    r->status = secret ? APP70_SECRET : APP70_PROMPT;
}
static inline int fail70(rede_app70 *r, const char *s)
{
    out70(r, s);
    out70(r, "\n");
    r->status = APP70_FAILED;
    return 0;
}
static inline int done70(rede_app70 *r)
{
    r->status = APP70_DONE;
    return 0;
}
static inline void wipe70(void *p, unsigned n)
{
    volatile uint8_t *b = p;
    while (n--)
        *b++ = 0;
}
static inline uint32_t now70(void)
{
    rede_net70 r;
    RedeNetInfo(&r);
    return r.now;
}
static inline int due70(uint32_t now, uint32_t limit)
{
    return (int32_t)(now - limit) >= 0;
}
static inline int call105(rede_net70 *r, uint32_t op)
{
    r->version = REDE_NET70_ABI;
    r->op = op;
    r->result = N70_ERROR;
    r->reserved[0] = r->reserved[1] = 0;
    if (RedeNetCall(r) || r->reserved[0] != N92_ACK0 || r->reserved[1] != N92_ACK1)
        return N70_ERROR;
    return r->result;
}
static inline const char *dns_error113(int rc)
{
    switch (rc)
    {
    case N70_TIMEOUT:
        return "DNS timeout (no valid response)";
    case N70_OFFLINE:
        return "DNS unavailable (network or server not configured)";
    case N113_DNS_NXDOMAIN:
        return "DNS NXDOMAIN (name does not exist)";
    case N113_DNS_SERVFAIL:
        return "DNS SERVFAIL (server failure)";
    case N113_DNS_REFUSED:
        return "DNS REFUSED (server rejected query)";
    case N113_DNS_NODATA:
        return "DNS NODATA (no IPv4 A record)";
    case N113_DNS_INVALID:
        return "Invalid DNS name or response";
    case N113_DNS_ARP:
        return "DNS ARP timeout (no UDP request sent)";
    case N113_DNS_TRANSPORT:
        return "DNS transport failed (UDP/TCP)";
    case N113_DNS_OTHER:
        return "DNS server returned an error";
    default:
        return "DNS lookup failed (invalid request or service)";
    }
}
static inline const char *socket_error127(int rc)
{
    switch (rc)
    {
    case N127_REFUSED:
        return "Connection refused (no local TCP listener)";
    case N127_NO_ROUTE:
        return "No IPv4 route or configured adapter";
    case N127_NO_SLOTS:
        return "TCP socket table full";
    case N70_OFFLINE:
        return "Network adapter offline";
    case N70_TIMEOUT:
        return "TCP connection timed out";
    default:
        return "Socket operation failed";
    }
}
static inline int dns_stats113(rede_dns113 *d)
{
    rede_net70 q = {0};
    if (call105(&q, N113_DNS_CONTROL) || q.length != sizeof *d)
        return -1;
    for (unsigned i = 0; i < sizeof *d; i++)
        ((uint8_t *)d)[i] = q.data[i];
    return 0;
}
#endif
