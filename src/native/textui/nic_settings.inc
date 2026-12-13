/* Stage 121: per-interface IPv4 settings. The native network owner checks
 * the global default-route invariant; the dialog never selects a NIC or
 * changes the other interface. All edits remain local until Apply. */
#define NIC121_X 8
#define NIC121_Y 4
#define NIC121_W 64
#define NIC121_H 16
#define NIC121_FIELD_X 32
#define NIC121_FIELD_W 16
#define NIC121_BUTTON_Y 15
static struct nic_window126
{
    int open, adapter, focus, cursor, capture, ready, warning, x, y, drag, grabx, graby;
    u32 mode, state, other, other_gateway;
    char value[3][16];
    const char *msg;
} nic_windows126[2];
static int nic_selected126;
#define nicui121 nic_windows126[nic_selected126]
static const char *const nic_fields121[] = {"IP-Number:", "IP-Mask:", "Gateway:"};
static const char *const nic_buttons121[] = {"[ Apply ]", "[ Cancel ]", "[ Help ]", "[ Close ]"};
static const int nic_button_x121[] = {15, 28, 42, 53};
static void nic_help121(void);
static int nic_call121(rede_net70 *q)
{
    q->version = REDE_NET70_ABI;
    q->op = N121_NIC_CONFIG;
    q->result = N70_ERROR;
    q->reserved[0] = q->reserved[1] = 0;
    if (RedeNetCall(q) || q->reserved[0] != N92_ACK0 || q->reserved[1] != N92_ACK1)
        return N70_ERROR;
    return q->result;
}
static void nic_format121(char *out, u32 ip)
{
    if (ip)
    {
        dns_format114(out, ip);
        return;
    }
    const char *zero = "0.0.0.0";
    for (int i = 0; i < 8; i++)
        out[i] = zero[i];
}
static int nic_unicast121(u32 ip)
{
    return (ip >> 24) > 0 && (ip >> 24) < 224 && (ip >> 24) != 127;
}
static int nic_host121(u32 ip, u32 mask)
{
    return nic_unicast121(ip) && ip != (ip & mask) && ip != (ip | ~mask);
}
static int nic_gateway121(const char *p, u32 *out)
{
    const char *zero = "0.0.0.0";
    const char *s0 = p;
    while (*s0 && *s0 == *zero)
    {
        s0++;
        zero++;
    }
    if (!*p || (!*s0 && !*zero))
    {
        *out = 0;
        return 1;
    }
    return dns_parse114(p, out);
}
static void nic_focus121(int i)
{
    nicui121.focus = i;
    nicui121.cursor = i < 3 ? length(nicui121.value[i]) : 0;
}
static void nic_snapshot121(const rede_net70 *q)
{
    nicui121.state = q->state;
    nicui121.mode = q->port;
    nicui121.other = q->local;
    nicui121.other_gateway = q->rtt;
    nic_format121(nicui121.value[0], q->ip);
    nic_format121(nicui121.value[1], q->mask);
    nic_format121(nicui121.value[2], q->gateway);
    nic_focus121(nicui121.focus);
}
static void nic_show121(int adapter)
{
    nic_selected126 = adapter;
    s.float_focus123 = 4 + adapter;
    if (nicui121.open)
        return;
    nicui121.x = NIC121_X;
    nicui121.y = NIC121_Y;
    nicui121.drag = 0;
    nicui121.open = 1;
    nicui121.adapter = adapter;
    nicui121.ready = nicui121.warning = 0;
    nicui121.capture = NONE;
    nicui121.state = nicui121.mode = nicui121.other = nicui121.other_gateway = 0;
    nicui121.focus = nicui121.cursor = 0;
    for (int i = 0; i < 3; i++)
        nicui121.value[i][0] = 0;
    rede_net70 q = {0};
    q.peer = (u32)adapter;
    int rc = nic_call121(&q);
    if (rc)
    {
        nicui121.msg = rc == N70_OFFLINE ? "Network adapter not available."
                                         : "Network settings service unavailable.";
        return;
    }
    nicui121.ready = 1;
    nic_snapshot121(&q);
    if (q.state != N121_NIC_BOUND)
        nicui121.msg = "No IPv4 lease yet; enter static settings.";
    else if (q.port & N121_DHCP_SUPPRESSED)
        nicui121.msg = "DHCP gateway omitted: another NIC owns the default route.";
    else
        nicui121.msg = "Edit values and press Apply. Changes last until reboot.";
}
static void nic_accept121(int id)
{
    nicui121.capture = NONE;
    if (id == 4 || id == 6)
    {
        nicui121.open = nicui121.drag = 0;
        s.float_focus123 = 0;
        return;
    }
    if (id == 5)
    {
        nic_help121();
        return;
    }
    if (id != 3 || !nicui121.ready)
        return;
    nicui121.warning = 0;
    rede_net70 q = {0};
    q.peer = (u32)nicui121.adapter;
    q.handle = 1;
    if (!dns_parse114(nicui121.value[0], &q.ip) || !nic_unicast121(q.ip))
    {
        nicui121.msg = "Invalid IP-Number (unicast IPv4 required).";
        nic_focus121(0);
        return;
    }
    if (!dns_parse114(nicui121.value[1], &q.mask) || ((~q.mask) & ((~q.mask) + 1u)))
    {
        nicui121.msg = "Invalid IP-Mask (contiguous bits required).";
        nic_focus121(1);
        return;
    }
    if (!nic_host121(q.ip, q.mask))
    {
        nicui121.msg = "IP-Number must be a usable host in the subnet.";
        nic_focus121(0);
        return;
    }
    if (!nic_gateway121(nicui121.value[2], &q.gateway))
    {
        nicui121.msg = "Invalid Gateway (IPv4 or 0.0.0.0).";
        nic_focus121(2);
        return;
    }
    /* Let the kernel check gateway ownership first, even if a duplicate
  * gateway is outside this interface's subnet. No partial config on error. */
    int bad_gateway = q.gateway && (!nic_host121(q.gateway, q.mask) || q.gateway == q.ip ||
                                    ((q.gateway ^ q.ip) & q.mask));
    int rc = nic_call121(&q);
    if (rc == N121_GATEWAY_CONFLICT)
    {
        nicui121.other = q.local;
        nicui121.other_gateway = q.rtt;
        nicui121.warning = 1;
        nicui121.msg = "WARNING: Only one default gateway is allowed.";
        nic_focus121(2);
        (void)RedeBeep();
        return;
    }
    if (rc)
    {
        nicui121.msg = rc == N121_CONFIG_BUSY ? "Stop the FTP server (FTPSRV STOP) before applying."
                       : rc == N70_OFFLINE    ? "Network adapter no longer available."
                       : bad_gateway          ? "Gateway must be a different host in this subnet."
                                              : "Network settings rejected; no changes applied.";
        if (bad_gateway && rc == N70_ERROR)
            nic_focus121(2);
        return;
    }
    nic_snapshot121(&q);
    nicui121.msg = q.now == N231_SAVED ? "Settings saved." : "Settings applied for this session only.";
}
static void nic_key121(u32 scan, u32 ch)
{
    nicui121.capture = NONE;
    if (ch == 27)
    {
        nic_accept121(4);
        return;
    }
    if (scan == 0x3b)
    {
        nic_accept121(5);
        return;
    }
    if (ch == 9 || scan == 0x50)
    {
        nic_focus121((nicui121.focus + 1) % 7);
        return;
    }
    if (scan == 0x48)
    {
        nic_focus121((nicui121.focus + 6) % 7);
        return;
    }
    if (ch == 13 || (ch == ' ' && nicui121.focus >= 3))
    {
        nic_accept121(nicui121.focus < 3 ? 3 : nicui121.focus);
        return;
    }
    if (nicui121.focus >= 3)
    {
        if (scan == 0x4b || scan == 0x4d)
            nic_focus121(3 + (nicui121.focus - 3 + (scan == 0x4b ? 3 : 1)) % 4);
        return;
    }
    if (!nicui121.ready)
        return;
    char *p = nicui121.value[nicui121.focus];
    int n = length(p), at = clamp(nicui121.cursor, 0, n);
    if (scan == 0x4b)
        nicui121.cursor = max(0, at - 1);
    else if (scan == 0x4d)
        nicui121.cursor = min(n, at + 1);
    else if (scan == 0x47)
        nicui121.cursor = 0;
    else if (scan == 0x4f)
        nicui121.cursor = n;
    else if (scan == 0x53 || ch == 1)
    {
        p[0] = 0;
        nicui121.cursor = 0;
        nicui121.warning = 0;
    }
    else if (ch == 8 && at)
    {
        for (int i = at; i <= n; i++)
            p[i - 1] = p[i];
        nicui121.cursor = at - 1;
        nicui121.warning = 0;
    }
    else if ((ch == '.' || (ch >= '0' && ch <= '9')) && n < 15)
    {
        for (int i = n + 1; i > at; i--)
            p[i] = p[i - 1];
        p[at] = (char)ch;
        nicui121.cursor = at + 1;
        nicui121.warning = 0;
    }
}
static int nic_hit121(int x, int y)
{
    if (y == NIC121_Y && x >= NIC121_X + 2 && x < NIC121_X + 5)
        return 7;
    if (y == NIC121_BUTTON_Y)
    {
        for (int i = 0; i < 4; i++)
            if (x >= nic_button_x121[i] && x < nic_button_x121[i] + length(nic_buttons121[i]))
                return i + 3;
    }
    return NONE;
}
static int nic_inside126(int i, int x, int y)
{
    struct nic_window126 *n = &nic_windows126[i];
    return n->open && y >= 1 && y < H - 1 && x >= n->x && x < n->x + NIC121_W && y >= n->y &&
           y < n->y + NIC121_H;
}
static void nic_mouse121(int x, int y, int pressed, int held)
{
    if (nicui121.drag)
    {
        if (!held)
        {
            nicui121.drag = 0;
            return;
        }
        nicui121.x = clamp(x - nicui121.grabx, 2 - NIC121_W, W - 2);
        nicui121.y = clamp(y - nicui121.graby, 1, H - 2);
        return;
    }
    if (!nic_inside126(nic_selected126, x, y))
    {
        nicui121.capture = NONE;
        return;
    }
    int gx = x, gy = y;
    x += NIC121_X - nicui121.x;
    y += NIC121_Y - nicui121.y;
    int hit = nic_hit121(x, y);
    if (nicui121.capture != NONE)
    {
        if (hit != nicui121.capture)
        {
            nicui121.capture = NONE;
            return;
        }
        if (!held)
        {
            nicui121.capture = NONE;
            nic_accept121(hit == 7 ? 4 : hit);
        }
        return;
    }
    if (!pressed)
        return;
    if (hit != NONE)
    {
        if (hit < 7)
            nic_focus121(hit);
        nicui121.capture = hit;
        return;
    }
    if (y == NIC121_Y)
    {
        nicui121.drag = 1;
        nicui121.grabx = gx - nicui121.x;
        nicui121.graby = gy - nicui121.y;
        return;
    }
    if (x >= NIC121_FIELD_X && x < NIC121_FIELD_X + NIC121_FIELD_W && y >= 7 && y <= 11 && y % 2)
    {
        nic_focus121((y - 7) / 2);
        nicui121.cursor = min(x - NIC121_FIELD_X, length(nicui121.value[nicui121.focus]));
    }
}
static void nic_cell126(int x, int y, int c, int a)
{
    cell(x, y, c, a);
}
static void nic_text126(int x, int y, const char *p, int a, int e)
{
    text(x, y, p, a, e);
}
static void nic_fill126(int x, int y, int w, int h, int c, int a)
{
    fill(x, y, w, h, c, a);
}
#define NX126(v) ((v)+nicui121.x-NIC121_X)
#define NY126(v) ((v)+nicui121.y-NIC121_Y)
#define cell(x,y,c,a) nic_cell126(NX126(x),NY126(y),c,a)
#define text(x,y,p,a,e) nic_text126(NX126(x),NY126(y),p,a,NX126(e))
#define fill(x,y,w,h,c,a) nic_fill126(NX126(x),NY126(y),w,h,c,a)
static void nic_draw121(void)
{
    int old = s.caret;
    rectangle_shadow(nicui121.x, nicui121.y, NIC121_W, NIC121_H);
    box_frame(nicui121.x, nicui121.y, NIC121_W, NIC121_H, 0x70);
    text(NIC121_X + 2, NIC121_Y, "[x]", 0x70, NIC121_X + 5);
    text(29, NIC121_Y, nicui121.adapter ? " NIC B Settings " : " NIC A Settings ", 0x70, 71);
    text(12, 5,
         !nicui121.ready                    ? "Adapter unavailable"
         : nicui121.state != N121_NIC_BOUND ? "IPv4 configuration pending"
         : nicui121.mode & N105_STATIC      ? "Static IPv4 configuration"
                                            : "Current DHCP IPv4 configuration",
         0x70, 70);
    for (int i = 0; i < 3; i++)
    {
        int y = 7 + 2 * i, a = nicui121.ready ? (nicui121.focus == i ? 0x1f : 0x17) : 0x78;
        text(12, y, nic_fields121[i], 0x70, 31);
        fill(NIC121_FIELD_X, y, NIC121_FIELD_W, 1, ' ', a);
        text(NIC121_FIELD_X, y, nicui121.value[i], a, NIC121_FIELD_X + NIC121_FIELD_W);
    }
    text(12, 12, "Del clears field; 0.0.0.0 = no gateway.", 0x70, 70);
    if (nicui121.other)
    {
        char ip[16];
        nic_format121(ip, nicui121.other_gateway);
        text(12, 13,
             nicui121.other == 1 ? "Default gateway on NIC A:" : "Default gateway on NIC B:", 0x70,
             42);
        text(40, 13, ip, 0x70, 70);
    }
    else
        text(12, 13, "No default gateway on the other adapter.", 0x70, 70);
    for (int i = 0; i < 4; i++)
    {
        int x = nic_button_x121[i], w = length(nic_buttons121[i]);
        int a = i == 0 && !nicui121.ready ? 0x78 : nicui121.focus == i + 3 ? 0x2f : 0x20;
        if (nicui121.capture == i + 3)
            x++;
        else
        {
            cell(x + w, NIC121_BUTTON_Y, 0xdc, 0x70);
            for (int j = 1; j <= w; j++)
                cell(x + j, NIC121_BUTTON_Y + 1, 0xdf, 0x70);
        }
        text(x, NIC121_BUTTON_Y, nic_buttons121[i], a, x + w);
    }
    if (nicui121.warning)
    {
        fill(10, 17, 60, 1, ' ', 0x4f);
        text(10, 17, nicui121.msg, 0x4f, 70);
        text(10, 18,
             nicui121.other == 1 ? "Clear the gateway on NIC A first."
                                 : "Clear the gateway on NIC B first.",
             0x70, 70);
    }
    else
        text(10, 17, nicui121.msg ? nicui121.msg : "", 0x70, 70);
    int cx = NX126(NIC121_FIELD_X + nicui121.cursor), cy = NY126(7 + 2 * nicui121.focus);
    s.caret = s.float_focus123 != 4 + nic_selected126 ? old
              : nicui121.ready && nicui121.focus < 3 && cx >= 0 && cx < W && cy >= 1 && cy < H - 1
                  ? cy * W + cx
                  : NONE;
}

#undef cell
#undef text
#undef fill
#undef NX126
#undef NY126
