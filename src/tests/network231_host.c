/* Simulate the NICs but run the production dispatch and FAT32 supervisor. */
#include "../native/network/net_kernel.c"
#define tx storage_tx231
#define main prior_storage115_main
#include "storage115_host.c"
#undef main
#undef tx
#include "../native/registry214.h"
#include "../userland/ws2_32/ws2_32.h"
uint32_t RedeNetCall(rede_net70 *q)
{
    return netreq(q);
}
#define SECTORS231 131072u
#define LAN231 0xc0a80a0au
#define NAT231 0x0a000202u
#define WAN231 0xcb007109u
static u8 *disk231;
static int probe231(void *ctx, ul32 *n)
{
    (void)ctx;
    *n = SECTORS231;
    return 0;
}
static int read231(void *ctx, u32 lba, void *b)
{
    (void)ctx;
    if (lba >= SECTORS231) return -1;
    memcpy(b, disk231 + 512u*lba, 512);
    return 0;
}
static int write231(void *ctx, u32 lba, void *b)
{
    (void)ctx;
    if (lba >= SECTORS231) return -1;
    memcpy(disk231 + 512u*lba, b, 512);
    return 0;
}
static adapter105 cards[2];
static unsigned emitted[2];
static int packet231(void *ctx, const u8 *f, u32 n)
{
    assert(n >= 60 && f[6] == 0x52);
    emitted[ctx == &cards[1]]++;
    return 0;
}
static void setup231(int reverse)
{
    memset(cards, 0, sizeof cards);
    count105 = 2;
    selected105 = 0;
    for (unsigned i = 0; i < 2; i++)
    {
        adapter105 *a = &cards[i];
        adapters105[reverse ? 1-i : i] = a;
        a->enabled = 1;
        a->status = N92_NIC_READY;
        u8 mac[] = {0x52,0x54,0,0x12,0x34,(u8)(0x56+i)};
        net_init(&a->net,mac,packet231,0,a,100);
        a->net.egress231 = egress231;
    }
}
static rede_net70 dispatch231(rede_net70 q, int result)
{
    q.version = REDE_NET70_ABI;
    assert(!netreq(&q));
    assert(q.reserved[0] == N92_ACK0 && q.reserved[1] == N92_ACK1);
    if (q.result != result) fprintf(stderr,"op %u got %d expected %d\n",q.op,q.result,result);
    assert(q.result == result);
    return q;
}
static void neighbor231(net_state *n, u32 ip)
{
    n->arp[0] = (net_neighbor){ip,9999,{0x52,0x55,0,1,2,3}};
}
static void traffic231(void)
{
    net_state *wan = &cards[0].net, *lan = &cards[1].net;
    neighbor231(wan,NAT231);
    neighbor231(lan,LAN231);
    assert(egress231(WAN231) == wan && egress231(LAN231) == lan);
    assert(egress231(0xac100002u) == lan);
    assert(egress231(lan->ip) == lan);
    assert(egress231(wan->ip) == wan);
    for (unsigned i = 0; i < 2; i++)
    {
        selected105 = 1-i;
        u32 peer = i ? LAN231 : WAN231;
        net_state *out = &cards[i].net;
        unsigned sent = emitted[i];
        dispatch231((rede_net70){.op=N70_PING_START,.peer=peer},0);
        assert(ping_nic231 == out);
        rede_net70 q = dispatch231((rede_net70){.op=N70_PING_POLL},N70_AGAIN);
        assert((q.state & N92_SENT) && emitted[i] == sent+1);
        assert(out->diag_peer == peer && out->diag_pending);
        dispatch231((rede_net70){.op=N70_PING_CANCEL},0);
        assert(!ping_nic231 && !out->diag_pending);
        dispatch231((rede_net70){.op=N70_PING_START,.peer=out->ip},0);
        q = dispatch231((rede_net70){.op=N70_PING_POLL},0);
        assert(q.state & N92_LOCAL);
        q = dispatch231((rede_net70){.op=N70_TCP_CONNECT,.peer=peer,.port=21},0);
        assert(q.handle >> 16 == i+1);
        q.op = N70_TCP_ABORT;
        dispatch231(q,0);
        net_state *endpoint = 0;
        int h = net_udp_open231(native_net_state(),peer,44000,&endpoint);
        assert(h > 0 && endpoint == out);
        sent = emitted[i];
        assert(!net_udp_send(endpoint,h,peer,7000,"abc",3));
        assert(emitted[i] == sent+1 && !net_udp_close(endpoint,h));
        assert(selected105 == 1-i);
    }
    selected105 = 0;
    int a = RedeUdpOpen(lan->ip, 41001, 41000);
    int b = RedeUdpOpen(lan->ip, 41000, 41001);
    assert(a > 0 && b > 0 && (a >> 16) == 2 && (b >> 16) == 2);
    char data[8] = {0};
    assert(RedeUdpRecv(b,data,sizeof data) == N70_AGAIN);
    assert(RedeUdpSend(a,"test",4) == 4 && RedeUdpRecv(b,data,2) == N70_ERROR);
    assert(RedeUdpRecv(b,data,sizeof data) == 4 && !memcmp(data,"test",4));
    assert(RedeUdpSend(a,data,513) == N70_ERROR);
    assert(!RedeUdpClose(a) && RedeUdpSend(a,data,1) == N70_ERROR);
    ul_net_release117(&service,space);
    assert(RedeUdpClose(b) == N70_ERROR);
    for (unsigned tcp = 0; tcp < 2; tcp++)
    {
        rede_net70 q = {.op=N70_DNS_START,.peer=LAN231,.length=9,
                        .state=tcp ? N113_FORCE_TCP : 0,.data="test.lan."};
        unsigned old = emitted[1];
        dispatch231(q,0);
        dispatch231((rede_net70){.op=N70_DNS_POLL},N70_AGAIN);
        assert(emitted[1] > old && lan->frame[23] == (tcp ? 6 : 17));
        dispatch231((rede_net70){.op=N70_DNS_CANCEL},0);
        for (unsigned i=0;i<NET_SOCKETS;i++) assert(!lan->sockets[i].port);
    }
    cards[0].enabled = 0;
    assert(!egress231(WAN231));
    dispatch231((rede_net70){.op=N70_PING_START,.peer=WAN231},N127_NO_ROUTE);
    cards[0].enabled = 1;
}
int main(void)
{
    disk231 = calloc(SECTORS231,512);
    assert(disk231);
    ul_backend backend;
    assert(ul_platform_backend(&p,&backend) && backend.create(backend.ctx,&space));
    assert(backend.map(backend.ctx,space,req,0,4096,0xc0000000u));
    service.probe=probe231; service.read=read231; service.write=write231;
    service.net_call70=native_net_request70; service.net_tracking117=1;
    rede_request54 r;
    op(&r,R54_FORMAT_PREPARE); assert(!call(&r));
    op(&r,R54_FORMAT_COMMIT); assert(!call(&r));
    op(&r,R54_MOUNT); assert(!call(&r));
    setup231(0);
    rede_net70 q;
    netop(&q,N231_PROFILE); assert(netreq(&q)==REDE54_ERR);
    q=dispatch231((rede_net70){.op=N159_NIC_CONFIG,.handle=1,.ip=0x0a00020f,
       .mask=0xffffff00,.gateway=NAT231,.dns=0x0a000203,.ttl=0x01010101},0);
    assert(q.now==N231_SAVED);
    q=dispatch231((rede_net70){.op=N105_ADAPTERS,.handle=1,.peer=1},0);
    assert(q.now==N231_SAVED);
    q=dispatch231((rede_net70){.op=N105_CONFIG,.handle=1,.ip=0xc0a80a32,
       .mask=0xffffff00,.dns=LAN231},0);
    assert(q.now==N231_SAVED);
    q=dispatch231((rede_net70){.op=N105_ROUTE,.handle=1,.ip=0xac100000,
       .mask=0xffff0000,.gateway=LAN231},0);
    assert(q.now==N231_SAVED);
    q=dispatch231((rede_net70){.op=N113_DNS_CONTROL,.handle=3,.ip=0x0a000203,.dns=LAN231},0);
    assert(q.now==N231_SAVED);
    u8 snap[REG214_SIZE]; u32 seq; int which;
    assert(!reg214_load(&service.fs,snap,&seq,&which) && seq==5 && which==1);
    dispatch231((rede_net70){.op=N105_CONFIG,.handle=1,.ip=0xc0a80a33,
       .mask=0xffffff00,.gateway=LAN231},N121_GATEWAY_CONFLICT);
    assert(!reg214_load(&service.fs,snap,&seq,&which) && seq==5);
    traffic231();
    setup231(1);
    service.mounted=0;
    assert(ul_network_restore231(&service)==3);
    assert(selected105==0 && native_net_state()==&cards[1].net);
    assert(cards[1].net.ip==0xc0a80a32 && cards[1].net.dns_override231==0x0a000203);
    q=dispatch231((rede_net70){.op=N159_NIC_CONFIG,.peer=0},0);
    assert(q.dns==0x0a000203 && q.ttl==LAN231);
    assert(cards[0].net.gateway==NAT231 && cards[0].net.dns_secondary113==0x01010101);
    assert(egress231(0xac100002)==&cards[1].net);
    assert(egress231(WAN231)==&cards[0].net);
    dispatch231((rede_net70){.op=N105_ROUTE,.handle=2,.ip=0xac100000,.mask=0xffff0000},0);
    dispatch231((rede_net70){.op=N105_CONFIG,.handle=2},0);
    setup231(0);
    assert(ul_network_restore231(&service)==3 && selected105==1);
    assert(!cards[1].net.static105 && !cards[1].net.ip && !cards[1].saved_routes231[0].gateway);
    service.fs.write=0;
    q=dispatch231((rede_net70){.op=N105_ADAPTERS,.handle=1,.peer=0},0);
    assert(q.now==N231_VOLATILE);
    cards[1].net.state=NET_BOUND;
    cards[1].dhcp_suppressed121=LAN231;
    cards[0].enabled=0;
    promote231();
    assert(cards[1].net.gateway==LAN231 && !cards[1].dhcp_suppressed121);
    free(disk231);
    puts("Stage 231 routing, DNS, registry, reversed PCI order, DHCP, read-only and failover OK");
    return 0;
}
