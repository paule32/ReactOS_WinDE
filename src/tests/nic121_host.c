/* Exercise the actual Stage-121 shell UI with acknowledged mock NIC calls. */
#define REDE_NETWORK70 1
#define main dialog57_original_main
#include "dialog57_host.c"
#undef main

static struct
{
    u32 ip, mask, gw, state, mode;
    int present;
} nic_mock[2];
static unsigned applied[2], queries[2], dns_calls;
static int missing_ack, busy;
u32 RedeAppCall(rede_app70 *r)
{
    (void)r;
    return 1;
}
u32 RedeNetCall(rede_net70 *r)
{
    assert(r->version == REDE_NET70_ABI);
    r->result = 0;
    if (missing_ack)
        return 0;
    r->reserved[0] = N92_ACK0;
    r->reserved[1] = N92_ACK1;
    if (r->op == N113_DNS_CONTROL)
    {
        rede_dns113 d = {0};
        assert(!r->handle);
        d.primary = 0x0a000203;
        memcpy(r->data, &d, sizeof d);
        r->length = sizeof d;
        dns_calls++;
        return 0;
    }
    assert(r->op == N121_NIC_CONFIG && r->peer < 2 && r->handle <= 1);
    unsigned i = r->peer, j = i ^ 1u;
    r->local = nic_mock[j].present && nic_mock[j].gw ? j + 1 : 0;
    r->rtt = r->local ? nic_mock[j].gw : 0;
    if (!nic_mock[i].present)
    {
        r->result = N70_OFFLINE;
        return 0;
    }
    if (r->handle)
    {
        if (busy)
        {
            r->result = N121_CONFIG_BUSY;
            return 0;
        }
        if (r->gateway && r->local)
        {
            r->result = N121_GATEWAY_CONFLICT;
            return 0;
        }
        if (r->gateway && ((r->gateway ^ r->ip) & r->mask))
        {
            r->result = N70_ERROR;
            return 0;
        }
        nic_mock[i].ip = r->ip;
        nic_mock[i].mask = r->mask;
        nic_mock[i].gw = r->gateway;
        nic_mock[i].state = N121_NIC_BOUND;
        nic_mock[i].mode = N105_STATIC;
        applied[i]++;
    }
    else
        queries[i]++;
    r->ip = nic_mock[i].ip;
    r->mask = nic_mock[i].mask;
    r->gateway = nic_mock[i].gw;
    r->state = nic_mock[i].state;
    r->port = nic_mock[i].mode;
    return 0;
}
static void input121(int field, const char *p)
{
    nic_focus121(field);
    nic_key121(0x53, 0);
    while (*p)
        nic_key121(0, (u32)*p++);
}
static void move121(int x, int y)
{
    mouse(x * 8 - s.mx, y * 16 - s.my, 0, 0);
}
static void click121(int x, int y)
{
    move121(x, y);
    mouse(0, 0, 1, 0);
    mouse(0, 0, 0, 0);
}
static void row121(int x, int y, const char *p)
{
    while (*p)
        assert((s.frame[y * W + x++] & 255) == (unsigned char)*p++);
}
static void menu121(void)
{
    textui_init();
    assert(NTABS == 7 && menu_x(50) == NONE);
    key(0, '=', 0);
    assert(s.menu == NETWORK_TAB121);
    for (int i = 0; i < 4; i++)
        key(0x50, 0, 0);
    assert(s.row == NETWORK_ROW121);
    render();
    assert((s.frame[6 * W + 1] & 255) == 196);
    row121(2, 7, "Network");
    assert((s.frame[7 * W + 17] & 255) == 16);
    key(0x4d, 0, 0);
    assert(s.network_menu121);
    render();
    row121(21, 7, "DNS Settings");
    row121(21, 9, "NIC A Settings");
    row121(21, 10, "NIC B Settings");
    row121(21, 12, "FTP Settings");
    assert((s.frame[8 * W + 19] & 255) == 195 && (s.frame[8 * W + 37] & 255) == 180);
    assert((s.frame[11 * W + 19] & 255) == 195 && (s.frame[11 * W + 37] & 255) == 180);
    key(0x4b, 0, 0);
    assert(!s.network_menu121 && s.menu == NETWORK_TAB121 && s.row == NETWORK_ROW121);
    key(0, 13, 0);
    key(0x50, 0, 0);
    key(0x50, 0, 0);
    key(0, 13, 0);
    assert(nicui121.open && nicui121.adapter == 1 && nicui121.ready && !s.network_menu121 &&
           s.menu == NONE);
    key(0, 27, 0);
    assert(!nicui121.open);
    click121(1, 0);
    move121(7, 7);
    assert(s.network_menu121);
    click121(23, 7);
    assert(dnsui114.open && dns_calls == 1 && !strcmp(dnsui114.value[0], "10.0.2.3"));
    key(0, 27, 0);
    assert(!dnsui114.open);
    click121(1, 0);
    move121(7, 7);
    click121(24, 9);
    assert(nicui121.open && nicui121.adapter == 0 && nicui121.ready);
    key(0, 27, 0);
    puts("Stage121: separator, cascading menu, keyboard and mouse navigation, moved DNS dialog OK");
}
static void dialogs121(void)
{
    nic_show121(0);
    assert(!strcmp(nicui121.value[0], "10.0.2.15") && !strcmp(nicui121.value[1], "255.255.255.0") &&
           !strcmp(nicui121.value[2], "10.0.2.2"));
    nic_draw121();
    row121(29, 4, " NIC A Settings ");
    row121(12, 7, "IP-Number:");
    row121(12, 9, "IP-Mask:");
    row121(12, 11, "Gateway:");
    assert((s.frame[15 * W + 15] >> 8) == 0x20);
    input121(0, "10.0.2.40");
    key(0, 27, 0);
    assert(!applied[0] && nic_mock[0].ip == 0x0a00020f);
    nic_show121(1);
    assert(!strcmp(nicui121.value[0], "10.0.3.15") && !strcmp(nicui121.value[2], "0.0.0.0") &&
           nicui121.other == 1);
    input121(2, "10.0.3.2");
    nic_accept121(3);
    assert(nicui121.warning && !applied[1] && !nic_mock[1].gw);
    nic_draw121();
    row121(10, 17, "WARNING: Only one default gateway is allowed.");
    assert((s.frame[17 * W + 10] >> 8) == 0x4f);
    /* The Help button opens context help over the dialog without losing draft. */
    click121(44, 15);
    assert(s.help_open && nicui121.open && mo_equal(s.help_topic, literal("network")));
    key(0, 27, 0);
    assert(!s.help_open && nicui121.open && !strcmp(nicui121.value[2], "10.0.3.2"));
    key(0, 27, 0);
    nic_show121(0);
    input121(2, "");
    click121(16, 15);
    assert(applied[0] == 1 && !nic_mock[0].gw);
    click121(11, 4);
    assert(!nicui121.open);
    nic_show121(1);
    input121(2, "10.0.3.2");
    nic_accept121(3);
    assert(applied[1] == 1 && nic_mock[1].gw == 0x0a000302 && !nic_mock[0].gw && !nicui121.warning);
    nic_show121(0);
    input121(0, "999.0.0.1");
    nic_accept121(3);
    assert(applied[0] == 1 && strstr(nicui121.msg, "Invalid IP-Number"));
    input121(0, "10.0.2.40");
    input121(1, "255.0.255.0");
    nic_accept121(3);
    assert(applied[0] == 1 && strstr(nicui121.msg, "Invalid IP-Mask"));
    input121(1, "255.255.255.0");
    input121(2, "10.0.2.2");
    nic_accept121(3);
    assert(nicui121.warning && nicui121.other == 2 && applied[0] == 1);
    input121(2, "0.0.0.0");
    busy = 1;
    nic_accept121(3);
    assert(applied[0] == 1 && strstr(nicui121.msg, "FTP server"));
    busy = 0;
    nic_accept121(3);
    assert(applied[0] == 2 && nic_mock[0].ip == 0x0a000228 && nic_mock[1].gw == 0x0a000302);
    nic_show121(1);
    nic_mock[1].present = 0;
    nic_accept121(6);
    nic_show121(1);
    assert(!nicui121.ready);
    nic_accept121(3);
    assert(applied[1] == 1);
    nic_mock[1].present = 1;
    missing_ack = 1;
    nic_accept121(6);
    nic_show121(1);
    assert(!nicui121.ready);
    missing_ack = 0;
    nic_mock[1].state = 1;
    nic_mock[1].ip = nic_mock[1].mask = nic_mock[1].gw = 0;
    nic_accept121(6);
    nic_show121(1);
    assert(nicui121.ready && !strcmp(nicui121.value[0], "0.0.0.0") &&
           strstr(nicui121.msg, "No IPv4 lease"));
    puts(
        "Stage121: per-NIC values, cancellation, Apply, conflict warning, gateway transfer, Help, validation, busy/missing NIC and missing ACK OK");
}
static void windows126(void)
{
    textui_init();
    nic_show121(0);
    input121(0, "10.0.2.77");
    nic_show121(1);
    assert(nic_windows126[0].open && nic_windows126[1].open);
    nic_show121(0);
    assert(!strcmp(nicui121.value[0], "10.0.2.77"));
    nic_mouse121(29, 4, 1, 1);
    assert(nicui121.drag);
    nic_mouse121(79, 23, 0, 1);
    nic_mouse121(79, 23, 0, 0);
    assert(nicui121.x == 58 && nicui121.y == 23);
    nic_mouse121(58, 23, 1, 1);
    nic_mouse121(79, 24, 0, 1);
    nic_mouse121(79, 24, 0, 0);
    assert(nicui121.x == 78 && nicui121.y == 23);
    render();
    assert(!nic_inside126(0, 79, 24) && nic_inside126(0, 79, 23));
    nic_mouse121(78, 23, 1, 1);
    nic_mouse121(0, 4, 0, 1);
    nic_mouse121(0, 4, 0, 0);
    assert(nicui121.x == 0 && nicui121.y == 4);
    nic_show121(1);
    click121(54, 15);
    assert(!nic_windows126[1].open && nic_windows126[0].open);
    nic_show121(0);
    click121(46, 15);
    assert(!nic_windows126[0].open);
    dns_show114();
    render();
    row121(40, 13, "[ Help ]");
    row121(51, 13, "[ Close ]");
    click121(53, 13);
    assert(!dnsui114.open);
    puts(
        "Stage126: independent NIC drafts, offscreen drag, protected status row, NIC and DNS Close OK");
}
int main(void)
{
    nic_mock[0].ip = 0x0a00020f;
    nic_mock[0].mask = 0xffffff00;
    nic_mock[0].gw = 0x0a000202;
    nic_mock[0].state = 3;
    nic_mock[0].present = 1;
    nic_mock[1].ip = 0x0a00030f;
    nic_mock[1].mask = 0xffffff00;
    nic_mock[1].state = 3;
    nic_mock[1].mode = N121_DHCP_SUPPRESSED;
    nic_mock[1].present = 1;
    menu121();
    dialogs121();
    windows126();
    return 0;
}
