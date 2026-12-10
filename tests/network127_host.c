/* Real native dispatch, packet stack, supervisor ownership, Winsock wrapper,
 * FTP client and server, plus actual FAT32 behind the host filesystem ABI. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/native/network/net_kernel.c"
#include "../src/userland/netapps/share.h"
#include "../src/userland/netapps/ftp.h"
#include "share122_fatmock.h"
extern int ftp_client127_entry(rede_app70 *), ftp_server127_entry(rede_app70 *),
    netstat127_entry(rede_app70 *);
extern void owner_init127(int (*)(rede_net70 *)), owner_release127(unsigned);
extern int owner_request127(unsigned, rede_net70 *);
static adapter105 a[2];
static unsigned owner, frames, lastlen;
static u8 lastframe[NET_FRAME];
static u32 tick127 = 100;
static const u32 ips[2] = {0x0a00020f, 0x0a00030f};
static const u8 macs[2][6] = {{0x52, 0x54, 0, 0x12, 0x34, 0x56}, {0x52, 0x54, 0, 0x12, 0x34, 0x57}};
static const u8 gwmac[6] = {0x52, 0x55, 0x0a, 0, 2, 2};
static int tx127(void *c, const u8 *f, u32 n)
{
    (void)c;
    assert(n <= sizeof lastframe);
    memcpy(lastframe, f, n);
    lastlen = n;
    frames++;
    return 0;
}
uint32_t RedeGetDate(void)
{
    return 0x5d83;
}
uint32_t RedeNetCall(rede_net70 *r)
{
    return (uint32_t)owner_request127(owner, r);
}
static void setup(void)
{
    count105 = 2;
    selected105 = 0;
    frames = 0;
    for (unsigned i = 0; i < 2; i++)
    {
        memset(&a[i], 0, sizeof a[i]);
        adapters105[i] = &a[i];
        a[i].enabled = 1;
        a[i].status = N92_NIC_READY;
        net_init(&a[i].net, macs[i], tx127, 0, &a[i], tick127);
        assert(!net_config105(&a[i].net, ips[i], 0xffffff00, i ? 0 : 0x0a000202, 0x0a000203));
        a[i].net.probe = 1;
    }
    owner_init127(native_net_request70);
    owner = 3;
}
static int call_app(int (*fn)(rede_app70 *), unsigned space, rede_app70 *r, unsigned op,
                    const char *input)
{
    *r = (rede_app70){0};
    r->version = REDE_APP70_ABI;
    r->op = op;
    if (input)
    {
        assert(strlen(input) < sizeof r->input);
        strcpy(r->input, input);
    }
    owner = space;
    assert(!fn(r));
    assert(r->length <= sizeof r->output);
    return (int)r->status;
}
static rede_app70 server, client;
static void server_step(void)
{
    for (unsigned i = 0; i < 2; i++)
        net_tick92(&a[i].net, ++tick127);
    assert(call_app(ftp_server127_entry, 1, &server, APP70_STEP, 0) == APP70_BACKGROUND);
}
static char transcript[32768];
static unsigned used;
static void append(rede_app70 *r)
{
    assert(used + r->length < sizeof transcript);
    memcpy(transcript + used, r->output, r->length);
    used += r->length;
    transcript[used] = 0;
}
static void clear(void)
{
    used = 0;
    transcript[0] = 0;
}
static void expect(int want)
{
    for (unsigned j = 0; j < 600 && client.status == APP70_RUNNING; j++)
    {
        server_step();
        call_app(ftp_client127_entry, 2, &client, APP70_STEP, 0);
        append(&client);
    }
    if ((int)client.status != want)
        fprintf(stderr, "expected app state %d got %u: %s\n", want, client.status, transcript);
    assert((int)client.status == want);
}
static void input(const char *s, int want)
{
    call_app(ftp_client127_entry, 2, &client, APP70_INPUT, s);
    append(&client);
    expect(want);
}
static void start(const char *s, int want)
{
    clear();
    call_app(ftp_client127_entry, 2, &client, APP70_START, s);
    append(&client);
    expect(want);
}
static void done_session(void)
{
    input("quit", APP70_DONE);
    assert(strstr(transcript, "221 Bye"));
    owner_release127(2);
    server_step();
}
static void config(void)
{
    static share122_config c;
    static char b[SHARE122_CAP];
    mock_init122();
    defaults122(&c);
    c.count = 2;
    c.next = 4;
    c.users[0].id = 2;
    strcpy(c.users[0].user, "test1");
    strcpy(c.users[0].pass, "testpass");
    c.users[1].id = 3;
    strcpy(c.users[1].user, "M\xfc"
                            "ller");
    strcpy(c.users[1].pass, "geheim\xfc");
    assert(save122(&c, b));
    assert(mock_file122("SHARE      /000002     /OWN     TXT", "hello FTP"));
    assert(mock_file122("SHARE      /000001     /PUB     TXT", "public"));
    assert(mock_file122("SHARE      /000003     /SECRET  TXT", "secret"));
    assert(mock_file122("UPLOAD  TXT", "payload"));
}
static void syntax(void)
{
    char b[256], u[33], *h;
    uint32_t port;
    const char *good[] = {"127.0.0.1 2121",
                          "10.0.2.15:2121",
                          "test1@10.0.3.15:2121",
                          "ftp://M\xfc"
                          "ller@127.0.0.1:2121/",
                          "FTP://test1@example.org",
                          "example.org"};
    for (unsigned i = 0; i < sizeof good / sizeof good[0]; i++)
    {
        strcpy(b, good[i]);
        assert(ftp_args127(b, &h, &port, u));
        assert(port == (i < 4 ? 2121 : 21));
        if (i == 2)
            assert(!strcmp(u, "test1") && !strcmp(h, "10.0.3.15"));
        if (i == 3)
            assert(!strcmp(u, "M\xfc"
                              "ller"));
    }
    const char *bad[] = {"",
                         ":2121",
                         "127.0.0.1:0",
                         "127.0.0.1:65536",
                         "127.0.0.1:2121 21",
                         "ftp://user:pass@host:21",
                         "ftp://@host:21",
                         "ftp://host/file",
                         "user@@host",
                         "user_name@host",
                         "host:abc",
                         "host 21 22",
                         "ftp://host?x"};
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++)
    {
        strcpy(b, bad[i]);
        assert(!ftp_args127(b, &h, &port, u));
    }
    puts("FTP argument forms, ports, invalid URLs and no inline password: OK");
}
static void local_transport(void)
{
    owner = 1;
    rede_net70 q = {0};
    q.handle = 0x10000;
    q.port = 4444;
    assert(!call105(&q, N70_TCP_LISTEN));
    int listener = (int)q.handle;
    owner = 2;
    assert(RedeSocketConnect(0x7f000001, 9999, 0) == N127_REFUSED);
    int c = RedeSocketConnect(0x7f000001, 4444, 0);
    assert(c > 0 && (unsigned)c >> 16 == 1 && RedeSocketStatus(c) == WS_ESTABLISHED);
    owner = 1;
    assert(RedeSocketStatus(c) == N70_ERROR);
    u32 peer = 0;
    int d = RedeSocketAccept(listener, &peer, 0);
    assert(d > 0 && peer == 0x7f000001);
    assert(RedeSocketAccept(listener, 0, 0) == N70_AGAIN);
    owner = 2;
    assert(RedeSocketStatus(d) == N70_ERROR);
    assert(RedeSocketSend(c, "abc", 3) == 3);
    assert(RedeSocketSend(c, "def", 3) == N70_AGAIN);
    assert(!RedeSocketShutdown(c));
    owner = 1;
    char b[16];
    assert(RedeSocketRecv(d, b, sizeof b) == 3 && !memcmp(b, "abc", 3));
    assert(RedeSocketRecv(d, b, sizeof b) == 0 && RedeSocketStatus(d) == WS_CLOSE_WAIT);
    assert(RedeSocketSend(d, "reply", 5) == 5);
    assert(!RedeSocketShutdown(d));
    assert(RedeSocketStatus(d) == WS_CLOSED);
    assert(!RedeSocketRelease(d));
    owner = 2;
    assert(RedeSocketStatus(c) == WS_TIME_WAIT && RedeSocketRecv(c, b, sizeof b) == 5 &&
           !memcmp(b, "reply", 5));
    assert(RedeSocketRecv(c, b, sizeof b) == 0);
    assert(!RedeSocketRelease(c));
    /* Abort detaches both ends; a reused slot must not be affected by an old peer. */
    c = RedeSocketConnect(ips[0], 4444, 0);
    assert(c > 0);
    owner = 1;
    d = RedeSocketAccept(listener, 0, 0);
    assert(d > 0);
    owner = 2;
    assert(!RedeSocketRelease(c));
    owner = 1;
    assert(RedeSocketStatus(d) == WS_ERROR);
    assert(!RedeSocketRelease(d));
    owner = 2;
    c = RedeSocketConnect(ips[0], 4444, 0);
    assert(c > 0);
    assert(!RedeSocketRelease(c));
    owner = 1;
    assert(RedeSocketAccept(listener, 0, 0) == N70_AGAIN);
    assert(!RedeSocketRelease(listener));
    assert(!frames);
    puts(
        "Local TCP refusal, per-process tagged handles, backpressure, half-close, abort, stale-pair cleanup, no wire traffic: OK");
}
static void udp_local(void)
{
    net_state *n = &a[0].net;
    int h = net_udp_bind(n, 7001), k = net_udp_bind(n, 7002);
    assert(h > 0 && k > 0);
    u32 peer;
    u16 port;
    char b[16];
    assert(!net_udp_send(n, h, 0x7f000001, 7002, "hello", 5));
    assert(net_udp_send(n, h, 0x7f000001, 7002, "hello", 5) == -2);
    assert(net_udp_recv(n, k, &peer, &port, b, sizeof b) == 5 && peer == 0x7f000001 &&
           port == 7001 && !memcmp(b, "hello", 5));
    assert(!net_udp_send(n, k, ips[0], 7001, "a", 1));
    assert(net_udp_recv(n, h, &peer, &port, b, sizeof b) == 1 && peer == ips[0]);
    assert(!net_udp_close(n, h) && !net_udp_close(n, k));
    assert(!frames);
    puts("Native UDP local delivery: OK");
}
static void ftp_sessions(void)
{
    assert(call_app(ftp_server127_entry, 1, &server, APP70_START, "/config") == APP70_BACKGROUND);
    assert(strstr((char *)server.output, "Listening: 10.0.2.15:2121") &&
           strstr((char *)server.output, "Listening: 10.0.3.15:2121"));
    start("127.0.0.1 2121", APP70_PROMPT);
    assert(strstr(transcript, "220 ReactOS DE FTP Stage 131"));
    input("user test1", APP70_SECRET);
    input("testpass", APP70_PROMPT);
    assert(strstr(transcript, "230 Logged in"));
    clear();
    input("ls", APP70_PROMPT);
    assert(strstr(transcript, "public") && strstr(transcript, "OWN.TXT") &&
           strstr(transcript, "226 Transfer complete"));
    clear();
    input("get OWN.TXT DOWN.TXT", APP70_PROMPT);
    assert(strstr(transcript, "226 Transfer complete"));
    char b[64];
    assert(mock_read122("DOWN    TXT", b, sizeof b) == 9 && !strcmp(b, "hello FTP"));
    clear();
    input("put UPLOAD.TXT COPY.TXT", APP70_PROMPT);
    assert(strstr(transcript, "226 Transfer complete"));
    assert(mock_read122("SHARE      /000002     /COPY    TXT", b, sizeof b) == 7 &&
           !strcmp(b, "payload"));
    done_session();
    start("test1@10.0.2.15:2121", APP70_SECRET);
    input("testpass", APP70_PROMPT);
    assert(strstr(transcript, "230 Logged in"));
    done_session();
    start("ftp://M\xfc"
          "ller@10.0.3.15:2121",
          APP70_SECRET);
    input("geheim\xfc", APP70_PROMPT);
    assert(strstr(transcript, "230 Logged in"));
    clear();
    input("ls", APP70_PROMPT);
    assert(strstr(transcript, "SECRET.TXT") && !strstr(transcript, "OWN.TXT"));
    done_session();
    assert(!frames);
    assert(call_app(ftp_server127_entry, 1, &server, APP70_STATUS, 0) == APP70_BACKGROUND);
    assert(strstr((char *)server.output, "Login OK/failed: 3/0"));
    puts(
        "Real FTP client/server: localhost and both NIC IPs, automatic/manual login, UTF8 umlauts, passive LIST/GET/PUT on actual FAT32, session isolation: OK");
}
/* A FileZilla-like control session using real local TCP endpoints, not a
 * direct command handler. Validate both passive modes and MLSx data EOF. */
static void reply128(int h, const char *expected)
{
    char b[1024];
    unsigned n = 0, want = (unsigned)strlen(expected);
    for (unsigned i = 0; i < 600 && n < want; i++)
    {
        server_step();
        owner = 2;
        int r = RedeSocketRecv(h, b + n, (sizeof b - n > 512 ? 512 : sizeof b - n));
        if (r == N70_AGAIN)
            continue;
        if (r <= 0)
            fprintf(stderr, "reply128 rc=%d status=%d handle=%x expected <%s> partial <%.*s>\n", r,
                    RedeSocketStatus(h), h, expected, (int)n, b);
        assert(r > 0);
        n += (unsigned)r;
        assert(n <= want);
    }
    if (n != want || memcmp(b, expected, want))
        fprintf(stderr, "FTP expected <%s> got <%.*s>\n", expected, (int)n, b);
    assert(n == want && !memcmp(b, expected, n));
}
static void cmd128(int h, const char *cmd, const char *expected)
{
    owner = 2;
    assert(RedeSocketSend(h, cmd, (unsigned)strlen(cmd)) == (int)strlen(cmd));
    reply128(h, expected);
}
static void list_data128(int h, unsigned port, const char *pasv, const char *passive_reply,
                         const char *cmd, const char *must, const char *forbidden)
{
    char listing[4096];
    unsigned n = 0;
    cmd128(h, pasv, passive_reply);
    owner = 2;
    int d = RedeSocketConnect(0x7f000001, port, 0);
    assert(d > 0);
    cmd128(h, cmd, "150 Opening data connection\r\n");
    int eof = 0;
    for (unsigned i = 0; i < 600; i++)
    {
        server_step();
        owner = 2;
        int r = RedeSocketRecv(d, listing + n,
                               (sizeof listing - 1 - n > 512 ? 512 : sizeof listing - 1 - n));
        if (r == N70_AGAIN)
            continue;
        assert(r >= 0);
        if (!r)
        {
            eof = 1;
            break;
        }
        n += (unsigned)r;
        assert(n < sizeof listing - 1);
    }
    assert(eof);
    listing[n] = 0;
    assert(strstr(listing, must) && !strstr(listing, forbidden));
    assert(!RedeSocketShutdown(d));
    reply128(h, "226 Transfer complete\r\n");
    owner = 2;
    assert(!RedeSocketRelease(d));
}
static void filezilla128(void)
{
    owner = 2;
    int h = RedeSocketConnect(0x7f000001, 2121, 0);
    assert(h > 0);
    reply128(h, "220 ReactOS DE FTP Stage 131 (private home and read-only public)\r\n");
    cmd128(h, "USER test1\r\n", "331 Password required\r\n");
    cmd128(h, "PASS testpass\r\n", "230 Logged in\r\n");
    cmd128(h, "SYST\r\n", "215 UNIX Type: L8\r\n");
    cmd128(
        h, "FEAT\r\n",
        "211-Features\r\n EPSV\r\n PASV\r\n MLST type*;size*;perm*;\r\n SIZE\r\n UTF8\r\n211 End\r\n");
    cmd128(h, "OPTS MLST type;size;modify;perm;\r\n", "200 MLST OPTS type;size;perm;\r\n");
    cmd128(h, "PWD\r\n", "257 \"/\" is the current directory.\r\n");
    cmd128(h, "TYPE I\r\n", "200 Type set\r\n");
    cmd128(h, "MLST /000001/PUB.TXT\r\n",
           "250-Listing\r\n type=file;size=6;perm=r; /public/PUB.TXT\r\n250 End\r\n");
    list_data128(h, 2122, "EPSV\r\n", "229 Entering Extended Passive Mode (|||2122|)\r\n",
                 "MLSD\r\n", "type=file;size=9;perm=rwdf; OWN.TXT\r\n", "SECRET.TXT");
    list_data128(h, 2122, "PASV\r\n", "227 Entering Passive Mode (127,0,0,1,8,74)\r\n",
                 "MLSD /000001\r\n", "type=file;size=6;perm=r; PUB.TXT\r\n", "OWN.TXT");
    cmd128(h, "CWD /000001\r\n", "250 Directory changed\r\n");
    cmd128(h, "PWD\r\n", "257 \"/public\" is the current directory.\r\n");
    cmd128(h, "DELE PUB.TXT\r\n", "550 Invalid or busy path\r\n");
    cmd128(h, "CWD /000003\r\n", "550 Directory unavailable\r\n");
    cmd128(h, "QUIT\r\n", "221 Bye\r\n");
    owner = 2;
    assert(!RedeSocketRelease(h));
    owner_release127(2);
    server_step();
    assert(!frames);
    puts(
        "Stage128: FileZilla-style raw TCP transcript, EPSV and PASV MLSD, control and data close, public read-only and no foreign root: OK");
}
static void w16(u8 *p, u16 v)
{
    p[0] = (u8)(v >> 8);
    p[1] = (u8)v;
}
static void w32(u8 *p, u32 v)
{
    w16(p, (u16)(v >> 16));
    w16(p + 2, (u16)v);
}
static u32 r32(const u8 *p)
{
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}
static void wire(unsigned nic, u32 src, u16 sport, u32 seq, u32 ack, u8 flags)
{
    u8 f[60] = {0}, pseudo[32] = {0};
    memcpy(f, macs[nic], 6);
    memcpy(f + 6, gwmac, 6);
    w16(f + 12, 0x800);
    u8 *p = f + 14;
    p[0] = 0x45;
    w16(p + 2, 40);
    p[8] = 64;
    p[9] = 6;
    w32(p + 12, src);
    w32(p + 16, ips[nic]);
    w16(p + 10, net_checksum(p, 20));
    u8 *t = p + 20;
    w16(t, sport);
    w16(t + 2, 2121);
    w32(t + 4, seq);
    w32(t + 8, ack);
    t[12] = 0x50;
    t[13] = flags;
    w16(t + 14, 512);
    w32(pseudo, src);
    w32(pseudo + 4, ips[nic]);
    pseudo[9] = 6;
    w16(pseudo + 10, 20);
    memcpy(pseudo + 12, t, 20);
    w16(t + 16, net_checksum(pseudo, 32));
    assert(!net_input92(&a[nic].net, f, sizeof f));
}
static void external_wire(void)
{ /* Emulated host-forwarded LAN peer via NIC A's configured default gateway. */
    net_state *n = &a[0].net;
    n->arp[0].ip = 0x0a000202;
    n->arp[0].expires = tick127 + 6000;
    memcpy(n->arp[0].mac, gwmac, 6);
    unsigned before = frames;
    wire(0, 0xc0a80a0a, 40000, 1000, 0, 2);
    assert(frames == before + 1 && lastframe[47] == 18);
    u32 server_seq = r32(lastframe + 38);
    wire(0, 0xc0a80a0a, 40000, 1001, server_seq + 1, 16);
    server_step();
    unsigned h = (lastframe[46] >> 4) * 4;
    assert(lastlen >= 34 + h + 4 && !memcmp(lastframe + 34 + h, "220 ", 4));
    assert(n->syn_rx127 == 1 && n->synack_tx127 == 1 && n->wire_established127 == 1);
    puts(
        "Simulated external LAN peer: actual Ethernet SYN, SYN-ACK, ACK and FTP 220 greeting via NIC A: OK");
}
static void stats(void)
{
    rede_app70 r;
    char out[8192] = {0};
    unsigned pos = 0;
    call_app(netstat127_entry, 2, &r, APP70_START, "-a");
    for (unsigned i = 0; i < 40; i++)
    {
        assert(pos + r.length < sizeof out);
        memcpy(out + pos, r.output, r.length);
        pos += r.length;
        if (r.status == APP70_DONE)
            break;
        assert(r.status == APP70_RUNNING);
        call_app(netstat127_entry, 2, &r, APP70_STEP, 0);
    }
    assert(strstr(out, "NIC A 10.0.2.15") && strstr(out, "NIC B 10.0.3.15") &&
           strstr(out, "TCP LISTEN 10.0.2.15:2121") && strstr(out, "TCP LISTEN 10.0.3.15:2121"));
    pos = 0;
    memset(out, 0, sizeof out);
    call_app(netstat127_entry, 2, &r, APP70_START, "-tcp");
    for (unsigned i = 0; i < 4; i++)
    {
        memcpy(out + pos, r.output, r.length);
        pos += r.length;
        if (r.status == APP70_DONE)
            break;
        call_app(netstat127_entry, 2, &r, APP70_STEP, 0);
    }
    assert(strstr(out, "Wire SYN/SYN-ACK: 1/1") && strstr(out, "NIC B 10.0.3.15"));
    puts("NETSTAT -a and -tcp both adapters: OK");
}
static void configured129(void)
{
    static share122_config c;
    static char b[SHARE122_CAP];
    owner = 3;
    assert(load122(&c, b) == 1);
    c.passive_start = 30000;
    c.passive_end = 30031;
    c.nat_mode = 1;
    c.pasv_ip = 0xc0a80a0au;
    c.data_timeout = 1;
    assert(save122(&c, b));
    assert(call_app(ftp_server127_entry, 1, &server, APP70_START, "/config") == APP70_BACKGROUND);
    assert(strstr((char *)server.output, "Passive ports: 30000-30031") &&
           strstr((char *)server.output, "PASV advertised: 192.168.10.10"));
    owner = 2;
    int h = RedeSocketConnect(0x7f000001, 2121, 0);
    assert(h > 0);
    reply128(h, "220 ReactOS DE FTP Stage 131 (private home and read-only public)\r\n");
    cmd128(h, "USER test1\r\n", "331 Password required\r\n");
    cmd128(h, "PASS testpass\r\n", "230 Logged in\r\n");
    list_data128(h, 30000, "EPSV\r\n", "229 Entering Extended Passive Mode (|||30000|)\r\n",
                 "MLSD\r\n", "OWN.TXT\r\n", "SECRET.TXT");
    /* Local clients still receive the local address, not the NAT override. */
    list_data128(h, 30000, "PASV\r\n", "227 Entering Passive Mode (127,0,0,1,117,48)\r\n",
                 "MLSD /000001\r\n", "PUB.TXT\r\n", "OWN.TXT");
    cmd128(h, "EPSV\r\n", "229 Entering Extended Passive Mode (|||30000|)\r\n");
    cmd128(h, "MLSD\r\n", "150 Opening data connection\r\n");
    u32 begin = tick127;
    reply128(h, "425 Data connection timeout\r\n");
    assert(tick127 - begin >= 90 && tick127 - begin <= 110);
    cmd128(h, "PWD\r\n", "257 \"/\" is the current directory.\r\n");
    cmd128(h, "EPSV\r\n", "229 Entering Extended Passive Mode (|||30000|)\r\n");
    owner = 2;
    int d = RedeSocketConnect(0x7f000001, 30000, 0);
    assert(d > 0);
    server_step();
    begin = tick127;
    reply128(h, "426 Data timeout\r\n");
    assert(tick127 - begin >= 90 && tick127 - begin <= 110);
    owner = 2;
    assert(!RedeSocketRelease(d));
    cmd128(h, "QUIT\r\n", "221 Bye\r\n");
    owner = 2;
    assert(!RedeSocketRelease(h));
    owner_release127(2);
    server_step();
    assert(call_app(ftp_server127_entry, 1, &server, APP70_STOP, 0) == APP70_DONE);
    owner_release127(1);
    puts(
        "Stage129: saved custom range, real local TCP EPSV/PASV MLSD, 1-second 425/426 deadlines, control remains available: OK");
}
int main(void)
{
    setup();
    syntax();
    local_transport();
    udp_local();
    config();
    ftp_sessions();
    filezilla128();
    external_wire();
    stats();
    assert(call_app(ftp_server127_entry, 1, &server, APP70_STOP, 0) == APP70_DONE);
    owner_release127(1);
    configured129();
    return 0;
}
