#include "panel159.h"
#include "../shell32/net.h"
#ifdef REDE_FTP233
#include "../netapps/ftp_editor233.h"
/* GSET panel op 2. Captured controls arrive as IDs on mouse-up. Edit
 * fields still use local coordinates. The frame sends a close request
 * before releasing the process, so validation failures retain the draft. */
#define NET_CLOSE234 0xffffffffu
#define NET_BUTTON234 0x10000u
#define NET_CLOSED234 4u
static unsigned closing234;
#endif
static panel159_wire view;
static uint32_t tick, last;
/* Kind 3 uses the otherwise unused lines bytes for caret and dirty-field mask.
 * Keep the common 804-byte panel ABI unchanged. */
static unsigned caret;
/* Fixed 15-character IPv4 mask; dots are immutable. */
static unsigned next_digit(unsigned pos)
{
    if (pos < 15) pos++;
    if (pos < 15 && pos % 4 == 3) pos++;
    return pos;
}
static unsigned prev_digit(unsigned pos)
{
    if (pos) pos--;
    if (pos % 4 == 3) pos--;
    return pos;
}
static void focus_field(unsigned field)
{
    view.focus = field;
    caret = 0;
}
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
        *s++ = '0' + n / 100;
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
        if (k != 3 || n > 255)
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
    focus_field(0);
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
                focus_field(i);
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
    msg(q.now == N231_VOLATILE ? "Applied, registry not writable"
        : q.now == N231_SAVED ? "Network settings saved"
        : view.automatic ? "Automatic IPv4 configuration enabled" : "Network settings applied");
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
        focus_field(id - 20);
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
            focus_field((view.focus + 1) % 5);
        return;
    }
    if (view.automatic)
        return;
    char *p = view.fields[view.focus];
    if (caret > 15) caret = 15;
    if (scan == 0x4b) caret = prev_digit(caret);
    else if (scan == 0x4d) caret = next_digit(caret);
    else if (scan == 0x47) caret = 0;
    else if (scan == 0x4f) caret = 15;
    else if (scan == 0x53 || ch == 127)
    {
        if (caret < 15) p[caret] = '0';
    }
    else if (ch == 8 && caret)
    {
        caret = prev_digit(caret);
        p[caret] = '0';
    }
    else if (ch == 1) { format(p, 0); caret = 0; }
    else if (ch == '.')
    {
        if (caret < 12) caret = (caret / 4 + 1) * 4;
        else caret = 15;
    }
    else if (ch >= '0' && ch <= '9' && caret < 15)
    {
        p[caret] = (char)ch;
        caret = next_digit(caret);
    }
}
#ifdef REDE_FTP233
/* A close request is a separate transaction from the ordinary FTP Save.
 * Do not leave it until saving succeeds, Discard is chosen, or Back is used. */
static void finish_close236(void)
{
    closing234 = 0;
    wipe70(&ftp233, sizeof ftp233);
    wipe70(view.lines, sizeof view.lines);
    view.mode = NET_CLOSED234;
    msg("");
}
static void ftp_panel234(const panel159_wire *w)
{
    unsigned close = w->op == 2 && w->a == NET_CLOSE234;
    unsigned button = 0, ch = 0, scan = 0;
    const char *done = 0;
    if (view.mode == NET_CLOSED234)
        return; /* No stale input can reopen a completed close. */
    if (w->op == 2 && !close)
        button = w->a >= NET_BUTTON234 ? w->a - NET_BUTTON234 : hit233(w->a, w->b);
    if (w->op == 3)
    {
        ch = w->a;
        scan = w->b & 255;
    }
    if (close)
    {
        if (view.mode != 3 || !ftp233.dirty)
        {
            finish_close236();
            return;
        }
        if (!closing234)
        {
            ftp233.confirm = 0;
            closing234 = 1;
            ftp233.status = "";
        }
    }
    else if (closing234)
    {
        if (button == 3 || ch == 27)
            closing234 = 0;
        else if (button == 2)
        {
            finish_close236();
            return;
        }
        else if (button == 1 || ch == 13 || scan == 0x3f)
        {
            if (save233())
            {
                finish_close236();
                return;
            }
            /* Validation / disk errors must not cancel the close intent.
             * Keep the reason visible; Back allows correction, Discard exits. */
        }
    }
    else if (!view.mode)
    {
        last = 0;
        if (!open233()) done = FTP233_ERROR;
        else if (ftp233.cfg.count)
            ftp233.index = ftp233.cfg.count - 1;
    }
    else if (w->op == 2 || w->op == 3)
        done = event233(button, ch, scan, 0);

    view.mode = done ? 0 : 3;
    if (done || closing234)
    {
        wipe70(view.lines, sizeof view.lines);
        if (closing234)
        {
            view.lines[11][0] = 3;
            msg(ftp233.status && *ftp233.status ? ftp233.status :
                "Save and close; Discard exits. Back returns to editing.");
        }
        else msg(done);
    }
    else
    {
        project233(view.lines, view.status);
        if (ftp233.dirty)
        {
            unsigned n = len70(view.lines[10]);
            if (n + 2 < sizeof view.lines[10])
                shcopy122(view.lines[10] + n, " *");
            if (!view.status[0]) msg("Unsaved changes - Save or F5 to keep them");
        }
    }
}
#endif
uint32_t panel_entry159(panel159_wire *w)
{
    if (!w || w->version != PANEL159_ABI || w->kind != 3 || w->op > 3)
        return 1;
    unsigned oldfocus = view.focus;
    view.help = 0;
#ifdef REDE_FTP233
    if (!w->op)
    {
        closing234 = 0;
        wipe70(&ftp233, sizeof ftp233);
    }
    else if ((w->op == 2 && w->a == NET_CLOSE234) || view.mode == 3 || view.mode == NET_CLOSED234 ||
             (!view.mode && ((w->op == 2 && w->a == 12) ||
              (w->op == 3 && up70(w->a) == 'F'))))
    {
        ftp_panel234(w);
        goto publish233;
    }
#endif
    view.lines[0][1] = 0;
    if (w->op == 0)
    {
        view = (panel159_wire){0};
        last = 0;
        caret = 0;
        refresh();
        msg("Double-click a network adapter");
    }
    else if (w->op == 2)
        click(w->a, w->b);
    else if (w->op == 3)
        key(w->a, w->b);
    view.lines[0][0] = (char)caret;
    if (view.mode && ((w->op == 2 && w->a >= 20 && w->a < 25) ||
        (w->op == 3 && w->a != 13 && w->a != 27 && w->b != 0x3b)))
        view.lines[0][1] = (char)((1u << oldfocus) | (1u << view.focus));
#ifdef REDE_FTP233
publish233:
#endif
    view.version = w->version;
    view.kind = w->kind;
    view.op = w->op;
    view.slot = w->slot;
    view.a = w->a;
    view.b = w->b;
    *w = view;
    return 0;
}
