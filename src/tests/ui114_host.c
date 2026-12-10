/* Exercise production UI routines with mock file and acknowledged DNS services.
 * Existing CD/FAT mocks and their regression test are reused unchanged. */
#define REDE_NETWORK70 1
#define main dialog57_original_main
#include "dialog57_host.c"
#undef main

static u32 dns_primary = 0x0a000203u, dns_secondary;
static unsigned dns_updates;
static int dns_missing, dns_no_ack, dns_reject;
u32 RedeAppCall(rede_app70 *r)
{
    (void)r;
    return 1;
}
u32 RedeNetCall(rede_net70 *r)
{
    assert(r->version == REDE_NET70_ABI && r->op == N113_DNS_CONTROL);
    if (dns_missing)
        return 1;
    if (dns_no_ack)
    {
        r->result = 0;
        return 0;
    }
    r->reserved[0] = N92_ACK0;
    r->reserved[1] = N92_ACK1;
    r->result = 0;
    if (r->handle == 0)
    {
        rede_dns113 d = {0};
        d.primary = dns_primary;
        d.secondary = dns_secondary;
        r->length = sizeof d;
        memcpy(r->data, &d, sizeof d);
    }
    else if (r->handle == 3)
    {
        if (dns_reject)
        {
            r->result = N70_ERROR;
            return 0;
        }
        dns_updates++;
        dns_primary = r->ip ? r->ip : 0x0a000203u;
        dns_secondary = r->dns;
    }
    else
        assert(0);
    return 0;
}
static void of_click114(int x, int y)
{
    of_mouse(x, y, 1, 1, 0);
    of_mouse(x, y, 0, 0, 0);
}
static void dns_click114(int x, int y)
{
    dns_mouse114(x, y, 1, 1);
    dns_mouse114(x, y, 0, 0);
}
static void type_dns114(const char *p)
{
    for (; *p; p++)
        dns_key114(0, (u32)*p);
}
static void test_lists114(void)
{
    textui_init();
    of_show();
    of_cd = 1;
    of.count[0] = 24;
    of.count[1] = 27;
    for (int c = 0; c < 2; c++)
        for (int i = 0; i < of.count[c]; i++)
            snprintf(of_cd_names[c][i], 256, "%c%02d-ABCDEFGHIJKLMNOPQRSTUVWXYZ-0123456789.TXT",
                     c ? 'F' : 'D', i);
    of_draw();
    assert((s.frame[2 * W + 7] & 255) == '[' && (s.frame[2 * W + 8] & 255) == 'x');
    assert((s.frame[20 * W + 20] >> 8) == 0x20 && (s.frame[20 * W + 35] >> 8) == 0x20 &&
           (s.frame[20 * W + 53] >> 8) == 0x20);
    assert(of_hit(20, 20) == 1 && !of_hit(20, 21));
    assert((s.frame[7 * W + 37] & 255) == 30 && (s.frame[16 * W + 70] & 255) == 31);
    assert((s.frame[17 * W + 7] & 255) == 17 && (s.frame[17 * W + 69] & 255) == 16);
    of_click114(37, 16);
    assert(of.top[0] == 1 && of.top[1] == 0 && of.sel[0] == 0);
    of_click114(69, 17);
    assert(of.left[1] == 1 && of.left[0] == 0);
    of_mouse(70, 8, 1, 1, 0);
    of_mouse(70, 15, 0, 1, 0);
    of_mouse(70, 15, 0, 0, 0);
    assert(of.top[1] == 17 && of.top[0] == 1 && !of.scroll);
    of_mouse(8, 17, 1, 1, 0);
    of_mouse(35, 17, 0, 1, 0);
    of_mouse(35, 17, 0, 0, 0);
    assert(of.left[0] == of_limit114(0, 0) && of.left[1] == 1 && !of.scroll);
    of_draw();
    assert((s.frame[7 * W + 7] & 255) == (unsigned char)of_cd_names[0][1][of.left[0]]);
    of.focus = 2;
    of_key(0x4f, 0);
    assert(of.sel[1] == 26 && of.top[1] == 17 && !strcmp(of.input, of_cd_names[1][26]));
    of_key(0x4d, 0);
    assert(of.left[1] == 2);
    of_key(0x47, 0);
    assert(!of.sel[1] && !of.top[1]);
    of_mouse(50, 9, 0, 0, -3);
    assert(of.top[1] == 3 && of.top[0] == 1);
    /* Close is not a title drag and does not commit a filename. */
    of_mouse(8, 2, 1, 1, 0);
    assert(of.open && !of.drag);
    of_mouse(8, 2, 0, 0, 0);
    assert(!of.open);
    of_show();
    of_draw();
    assert(!of.left[0] && !of.left[1] && !of.scroll);
    of_click114(8, 2);
    assert(!of.open);
    of_save_show();
    of_draw();
    assert((s.frame[3 * W + 7] >> 8) == 0x20);
    of_click114(8, 2);
    assert(!of.open);
    help_show();
    draw_help();
    assert((s.frame[2 * W + 8] & 255) == '[' && (s.frame[2 * W + 9] & 255) == 'x');
    help_mouse(9, 2, 0, 0, 1, 1, 0);
    assert(s.help_open && !s.drag);
    help_mouse(9, 2, 0, 0, 0, 0, 0);
    assert(!s.help_open);
    puts(
        "Stage114: separate list scrollbars, long names, green buttons, moved hitboxes and title close OK");
}
static void test_dns114(void)
{
    textui_init();
    assert(menu_x(50) == NONE);
    popup(NETWORK_TAB121);
    action(A_NETWORK121);
    assert(s.network_menu121 && network_items121[0].action == A_DNS114);
    action(A_DNS114);
    assert(dnsui114.open && dnsui114.ready && !strcmp(dnsui114.value[0], "10.0.2.3"));
    dns_draw114();
    assert((s.frame[13 * W + 14] >> 8) == 0x20);
    dns_key114(0x53, 0);
    type_dns114("192.168.10.1");
    dns_key114(0, 9);
    type_dns114("8.8.8.8");
    dns_click114(16, 13);
    assert(dns_primary == 0xc0a80a01u && dns_secondary == 0x08080808u && dns_updates == 1);
    dns_click114(34, 8);
    dns_key114(0x53, 0);
    type_dns114("999.168.10.1");
    dns_click114(16, 13);
    assert(dns_updates == 1 && strstr(dnsui114.msg, "Invalid primary"));
    dns_key114(0x53, 0);
    type_dns114("1.1.1.1");
    dns_reject = 1;
    dns_click114(16, 13);
    assert(dns_updates == 1 && strstr(dnsui114.msg, "rejected"));
    dns_reject = 0;
    dns_click114(34, 13);
    assert(dns_updates == 2 && dns_primary == 0x0a000203u && !dns_secondary &&
           !strcmp(dnsui114.value[0], "10.0.2.3"));
    dns_key114(0x53, 0);
    type_dns114("9.9.9.9");
    dns_click114(12, 5);
    assert(!dnsui114.open && dns_updates == 2);
    dns_no_ack = 1;
    dns_show114();
    assert(!dnsui114.ready);
    dns_click114(16, 13);
    assert(dns_updates == 2);
    dns_key114(0, 27);
    dns_no_ack = 0;
    dns_missing = 1;
    dns_show114();
    assert(!dnsui114.ready);
    dns_key114(0, 27);
    dns_missing = 0;
    dns_show114();
    dns_click114(54, 13);
    assert(!dnsui114.open);
    puts(
        "Stage114: DNS menu, IPv4 validation, apply, DHCP reset, rejection, cancellation and ABI acknowledgement OK");
}
int main(void)
{
    test_lists114();
    test_dns114();
    return 0;
}
