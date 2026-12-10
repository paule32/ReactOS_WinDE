#include "panel159.h"
#include "../shell32/net.h"
static panel159_wire view;
static uint32_t tick, last;
static void copy(char *d, const char *s, unsigned n)
{
    unsigned i = 0;
    while (i + 1 < n && s[i])
    {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
static void msg(const char *s)
{
    copy(view.status, s, sizeof view.status);
}
static void format(char *s, uint32_t a)
{
    for (unsigned i = 0; i < 4; i++)
    {
        unsigned n = (a >> (24 - 8 * i)) & 255;
        if (n >= 100)
            *s++ = '0' + n / 100;
        if (n >= 10)
            *s++ = '0' + n / 10 % 10;
        *s++ = '0' + n % 10;
        if (i != 3)
            *s++ = '.';
    }
    *s = 0;
}
static int parse(const char *s, uint32_t *out)
{
    uint32_t a = 0;
    if (!*s)
        return 0;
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
        a = (a << 8) | n;
        if (i != 3 && *s++ != '.')
            return 0;
    }
    if (*s)
        return 0;
    *out = a;
    return 1;
}
static int call(rede_net70 *q)
{
    q->version = REDE_NET70_ABI;
    q->op = N159_NIC_CONFIG;
    return RedeNetCall(q) || q->reserved[0] != N92_ACK0 || q->reserved[1] != N92_ACK1 ? N70_ERROR
                                                                                      : q->result;
}
static void refresh(void)
{
    view.available = 0;
    for (unsigned i = 0; i < 2; i++)
    {
        rede_net70 q = {0};
        q.peer = i;
        if (!call(&q))
            view.available |= 1u << i;
    }
}
static void open_card(unsigned i)
{
    rede_net70 q = {0};
    q.peer = i;
    int r = call(&q);
    if (r)
    {
        msg("Network adapter unavailable");
        return;
    }
    view.adapter = i;
    view.mode = 1;
    view.automatic = !(q.port & N105_STATIC);
    view.focus = 0;
    format(view.fields[0], q.ip);
    format(view.fields[1], q.mask);
    format(view.fields[2], q.gateway);
    format(view.fields[3], q.dns);
    format(view.fields[4], q.ttl);
    msg("Changes are applied only by OK");
}
static void apply(void)
{
    rede_net70 q = {0};
    q.peer = view.adapter;
    q.handle = view.automatic ? 2 : 1;
    if (!view.automatic)
    {
        uint32_t *dst[] = {&q.ip, &q.mask, &q.gateway, &q.dns, &q.ttl};
        for (unsigned i = 0; i < 5; i++)
            if (!parse(view.fields[i], dst[i]))
            {
                view.focus = i;
                msg("Invalid IPv4 address");
                return;
            }
    }
    int r = call(&q);
    if (r)
    {
        msg(r == N121_GATEWAY_CONFLICT ? "Only one default gateway is allowed"
            : r == N121_CONFIG_BUSY    ? "Network busy; retry later"
                                       : "Network configuration rejected");
        return;
    }
    view.mode = 0;
    refresh();
    msg(view.automatic ? "Automatic IPv4 configuration enabled" : "Network settings applied");
}
static void click(unsigned id, unsigned now)
{
    if (!view.mode)
    {
        if (id == 10 || id == 11)
        {
            unsigned i = id - 10;
            view.selected = i;
            if (last == id && now - tick <= 50)
            {
                last = 0;
                open_card(i);
            }
            else
            {
                last = id;
                tick = now;
            }
        }
        return;
    }
    if (id == 1)
    {
        apply();
        return;
    }
    if (id == 2)
    {
        view.mode = 0;
        msg("Changes discarded");
        return;
    }
    if (id == 3)
    {
        view.help = 1;
        return;
    }
    if (id == 4)
    {
        view.automatic ^= 1;
        return;
    }
    if (id >= 20 && id < 25 && !view.automatic)
        view.focus = id - 20;
}
static void key(unsigned ch, unsigned scan)
{
    if (!view.mode)
    {
        if (scan == 0x4b || scan == 0x4d || ch == 9)
            view.selected ^= 1;
        else if (ch == 13)
            open_card(view.selected);
        return;
    }
    if (ch == 27)
    {
        click(2, 0);
        return;
    }
    if (scan == 0x3b)
    {
        click(3, 0);
        return;
    }
    if (ch == 13)
    {
        click(1, 0);
        return;
    }
    if (ch == 9)
    {
        if (!view.automatic)
            view.focus = (view.focus + 1) % 5;
        return;
    }
    if (view.automatic)
        return;
    char *p = view.fields[view.focus];
    unsigned n = 0;
    while (p[n])
        n++;
    if (ch == 8 && n)
        p[n - 1] = 0;
    else if (ch == 1)
        p[0] = 0;
    else if ((ch == '.' || (ch >= '0' && ch <= '9')) && n < 15)
    {
        p[n] = (char)ch;
        p[n + 1] = 0;
    }
}
uint32_t panel_entry159(panel159_wire *w)
{
    if (!w || w->version != PANEL159_ABI || w->kind != 3 || w->op > 3)
        return 1;
    view.help = 0;
    if (w->op == 0)
    {
        view = (panel159_wire){0};
        last = 0;
        refresh();
        msg("Double-click a network adapter");
    }
    else if (w->op == 2)
        click(w->a, w->b);
    else if (w->op == 3)
        key(w->a, w->b);
    view.version = w->version;
    view.kind = w->kind;
    view.op = w->op;
    view.slot = w->slot;
    view.a = w->a;
    view.b = w->b;
    *w = view;
    return 0;
}
