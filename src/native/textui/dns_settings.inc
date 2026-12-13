static void dns_help126(void);
/* Stage 114: selected-adapter DNS configuration, using the existing acknowledged
 * Ring-3 DNS control ABI. No separate or persistent configuration is invented. */
#include "../../userland/shell32/net.h"
static struct
{
    int open, focus, capture, ready, x, y, drag, grabx, graby;
    char value[2][16];
    const char *msg;
} dnsui114;
static int dns_call114(rede_net70 *q)
{
    q->version = REDE_NET70_ABI;
    q->op = N113_DNS_CONTROL;
    q->result = N70_ERROR;
    q->reserved[0] = q->reserved[1] = 0;
    return RedeNetCall(q) || q->reserved[0] != N92_ACK0 || q->reserved[1] != N92_ACK1 || q->result;
}
static void dns_format114(char *out, u32 ip)
{
    if (!ip)
    {
        *out = 0;
        return;
    }
    for (int i = 24; i >= 0; i -= 8)
    {
        unsigned n = (ip >> i) & 255;
        if (n >= 100)
            *out++ = (char)('0' + n / 100);
        if (n >= 10)
            *out++ = (char)('0' + n / 10 % 10);
        *out++ = (char)('0' + n % 10);
        if (i)
            *out++ = '.';
    }
    *out = 0;
}
static int dns_parse114(const char *p, u32 *ip)
{
    u32 a = 0;
    for (int i = 0; i < 4; i++)
    {
        unsigned n = 0, k = 0;
        while (*p >= '0' && *p <= '9')
        {
            if (++k > 3)
                return 0;
            n = n * 10 + (unsigned)(*p++ - '0');
        }
        if (!k || n > 255)
            return 0;
        a = (a << 8) | n;
        if (i < 3 && *p++ != '.')
            return 0;
    }
    if (*p || !a)
        return 0;
    *ip = a;
    return 1;
}
static void dns_reload114(void)
{
    rede_net70 q = {0};
    dnsui114.ready = 0;
    dnsui114.value[0][0] = dnsui114.value[1][0] = 0;
    if (dns_call114(&q) || q.length != sizeof(rede_dns113))
    {
        dnsui114.msg = "DNS service unavailable. Load network.kmod.";
        return;
    }
    rede_dns113 d;
    for (unsigned i = 0; i < sizeof d; i++)
        ((u8 *)&d)[i] = q.data[i];
    dns_format114(dnsui114.value[0], d.primary);
    dns_format114(dnsui114.value[1], d.secondary);
    dnsui114.ready = 1;
    dnsui114.msg = "Changes apply to selected adapter until restart.";
}
static void dns_show114(void)
{
    s.float_focus123 = 3;
    if (dnsui114.open)
        return;
    dnsui114.open = 1;
    dnsui114.x = 9;
    dnsui114.y = 5;
    dnsui114.drag = 0;
    dnsui114.focus = 0;
    dnsui114.capture = 0;
    dns_reload114();
}
static void dns_accept114(int id)
{
    if (id == 4)
    {
        dns_help126();
        return;
    }
    if (id == 5)
    {
        dnsui114.open = 0;
        dnsui114.capture = dnsui114.drag = 0;
        s.float_focus123 = 0;
        return;
    }
    if (!dnsui114.ready)
    {
        dns_reload114();
        return;
    }
    rede_net70 q = {0};
    q.handle = 3;
    if (id == 2)
    {
        if (!dns_parse114(dnsui114.value[0], &q.ip))
        {
            dnsui114.msg = "Invalid primary IPv4 DNS address.";
            dnsui114.focus = 0;
            return;
        }
        if (dnsui114.value[1][0] && !dns_parse114(dnsui114.value[1], &q.dns))
        {
            dnsui114.msg = "Invalid secondary IPv4 DNS address.";
            dnsui114.focus = 1;
            return;
        }
        if (q.ip == q.dns)
        {
            dnsui114.msg = "DNS servers must be different.";
            return;
        }
    }
    if (dns_call114(&q))
    {
        dnsui114.msg = "DNS configuration rejected or resolver busy.";
        return;
    }
    dns_reload114();
    if (dnsui114.ready)
        dnsui114.msg =
            q.now == N231_VOLATILE ? "Applied for this session only." :
            id == 3 ? "DHCP DNS restored; cache cleared." : "DNS servers applied; cache cleared.";
}
static void dns_key114(u32 scan, u32 ch)
{
    dnsui114.capture = 0;
    if (ch == 27)
    {
        dns_accept114(5);
        return;
    }
    if (scan == 0x3b)
    {
        dns_help126();
        return;
    }
    if (ch == 9 || scan == 0x50)
    {
        dnsui114.focus = (dnsui114.focus + 1) % 6;
        return;
    }
    if (scan == 0x48)
    {
        dnsui114.focus = (dnsui114.focus + 5) % 6;
        return;
    }
    if (ch == 13)
    {
        dns_accept114(dnsui114.focus < 2 ? 2 : dnsui114.focus);
        return;
    }
    if (dnsui114.focus < 2)
    {
        char *p = dnsui114.value[dnsui114.focus];
        int n = length(p);
        if (ch == 8 && n)
            p[n - 1] = 0;
        else if ((ch == '.' || (ch >= '0' && ch <= '9')) && n < 15)
        {
            p[n] = (char)ch;
            p[n + 1] = 0;
        }
        else if (scan == 0x53)
            p[0] = 0;
    }
}
static int dns_hit114(int x, int y)
{
    if (y == 5 && x >= 11 && x < 14)
        return 7;
    if (y == 13)
    {
        if (x >= 12 && x < 21)
            return 3;
        if (x >= 24 && x < 36)
            return 4;
        if (x >= 40 && x < 48)
            return 5;
        if (x >= 51 && x < 60)
            return 6;
    }
    return 0;
}
static int dns_inside125(int x, int y)
{
    return dnsui114.open && y >= 1 && y < H - 1 && x >= dnsui114.x && x < dnsui114.x + 62 &&
           y >= dnsui114.y && y < dnsui114.y + 12;
}
static void dns_mouse114(int x, int y, int pressed, int held)
{
    if (dnsui114.drag)
    {
        if (!held)
        {
            dnsui114.drag = 0;
            return;
        }
        dnsui114.x = clamp(x - dnsui114.grabx, 2 - 62, W - 2);
        dnsui114.y = clamp(y - dnsui114.graby, 1, H - 2);
        return;
    }
    if (!dns_inside125(x, y))
    {
        dnsui114.capture = 0;
        return;
    }
    int gx = x, gy = y;
    x += 9 - dnsui114.x;
    y += 5 - dnsui114.y;
    int hit = dns_hit114(x, y);
    if (dnsui114.capture)
    {
        if (hit != dnsui114.capture)
        {
            dnsui114.capture = 0;
            return;
        }
        if (!held)
        {
            dnsui114.capture = 0;
            dns_accept114(hit == 7 ? 5 : hit - 1);
        }
        return;
    }
    if (pressed && hit)
    {
        dnsui114.capture = hit;
        return;
    }
    if (pressed && y == 5)
    {
        dnsui114.drag = 1;
        dnsui114.grabx = gx - dnsui114.x;
        dnsui114.graby = gy - dnsui114.y;
        return;
    }
    if (pressed && x >= 32 && x < 48 && (y == 8 || y == 10))
        dnsui114.focus = y == 8 ? 0 : 1;
}
#define DNS_X125(v) ((v)+dnsui114.x-9)
#define DNS_Y125(v) ((v)+dnsui114.y-5)
#define dns_cell125(x,y,c,a) cell(DNS_X125(x),DNS_Y125(y),c,a)
#define dns_text125(x,y,p,a,e) text(DNS_X125(x),DNS_Y125(y),p,a,DNS_X125(e))
#define dns_fill125(x,y,w,h,c,a) fill(DNS_X125(x),DNS_Y125(y),w,h,c,a)
static void dns_draw114(void)
{
    int old = s.caret;
    rectangle_shadow(dnsui114.x, dnsui114.y, 62, 12);
    box_frame(dnsui114.x, dnsui114.y, 62, 12, 0x70);
    dns_text125(11, 5, "[x]", 0x70, 14);
    dns_text125(29, 5, " DNS settings ", 0x70, 70);
    dns_text125(13, 6, "Selected network adapter", 0x70, 69);
    dns_text125(13, 8, "Primary DNS:", 0x70, 31);
    dns_text125(13, 10, "Secondary DNS:", 0x70, 31);
    for (int i = 0; i < 2; i++)
    {
        int y = 8 + 2 * i, a = dnsui114.focus == i ? 0x1f : 0x17;
        dns_fill125(32, y, 16, 1, ' ', a);
        dns_text125(32, y, dnsui114.value[i], a, 48);
    }
    dns_text125(13, 11, "Del clears field; secondary is optional.", 0x70, 69);
    const char *labels[] = {"[ Apply ]", "[ Use DHCP ]", "[ Help ]", "[ Close ]"};
    int xs[] = {12, 24, 40, 51};
    for (int i = 0; i < 4; i++)
    {
        int x = xs[i], w = length(labels[i]);
        if (dnsui114.capture == i + 3)
            x++;
        else
        {
            dns_cell125(x + w, 13, 0xdc, 0x70);
            for (int j = 1; j <= w; j++)
                dns_cell125(x + j, 14, 0xdf, 0x70);
        }
        dns_text125(x, 13, labels[i], dnsui114.focus == i + 2 ? 0x2f : 0x20, x + w);
    }
    dns_text125(11, 15, dnsui114.msg ? dnsui114.msg : "", 0x70, 70);
    if (s.float_focus123 == 3)
    {
        int cx = DNS_X125(32 + length(dnsui114.value[dnsui114.focus < 2 ? dnsui114.focus : 0])),
            cy = DNS_Y125(8 + 2 * dnsui114.focus);
        s.caret =
            dnsui114.focus < 2 && cx >= 0 && cx < W && cy >= 1 && cy < H - 1 ? cy * W + cx : NONE;
    }
    else
        s.caret = old;
}
#undef DNS_X125
#undef DNS_Y125
#undef dns_cell125
#undef dns_text125
#undef dns_fill125
