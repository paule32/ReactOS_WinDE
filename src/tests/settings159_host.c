#include <assert.h>
#include <string.h>
#include "../userland/win32/settings159.c"
static unsigned applied, rejected, last_adapter, last_mode;
uint32_t RedeNetCall(rede_net70 *q)
{
    assert(q->op == N159_NIC_CONFIG);
    assert(q->peer < 2);
    q->reserved[0] = N92_ACK0;
    q->reserved[1] = N92_ACK1;
    q->result = 0;
    if (q->handle)
    {
        last_adapter = q->peer;
        last_mode = q->handle;
        if (rejected)
        {
            q->result = N70_ERROR;
            return 0;
        }
        applied++;
        if (q->handle == 1)
        {
            assert(q->ip == 0xc0a80101);
            assert(q->dns == 0x08080808);
            assert(q->ttl == 0x01010101);
        }
    }
    else
    {
        q->ip = 0xc0a80101;
        q->mask = 0xffffff00;
        q->gateway = 0xc0a801fe;
        q->dns = 0x08080808;
        q->ttl = 0x01010101;
        q->port = q->peer ? N105_STATIC : 0;
    }
    return 0;
}
static panel159_wire w;
static void req(unsigned op, unsigned a, unsigned b)
{
    w.version = PANEL159_ABI;
    w.kind = 3;
    w.op = op;
    w.a = a;
    w.b = b;
    assert(!panel_entry159(&w));
}
int main(void)
{
    req(0, 0, 0);
    assert(w.available == 3 && !w.mode);
    req(2, 10, 1);
    assert(!w.mode);
    req(2, 10, 10);
    assert(w.mode && w.automatic);
    req(3, '9', 0);
    assert(!strcmp(w.fields[0], "192.168.001.001"));
    req(2, 3, 0);
    assert(w.help);
    req(2, 2, 0);
    assert(!w.mode && !applied);
    req(2, 11, 100);
    req(2, 11, 110);
    assert(w.mode && !w.automatic && w.adapter == 1);
    assert((unsigned char)w.lines[0][0] == 0);
    req(3, 0, 0x47); /* home */
    assert(w.lines[0][0] == 0 && w.lines[0][1] == 1);
    req(3, '9', 0);
    assert(!strcmp(w.fields[0], "992.168.001.001") && w.lines[0][0] == 1);
    req(2, 1, 0);
    assert(w.mode && !applied && !strcmp(w.status, "Invalid IPv4 address"));
    req(3, '1', 0);
    req(3, '9', 0);
    req(3, '2', 0);
    assert(!strcmp(w.fields[0], "192.168.001.001") && w.lines[0][0] == 4);
    req(3, 0, 0x4b);
    assert(w.lines[0][0] == 2);
    req(3, 0, 0x53);
    assert(!strcmp(w.fields[0], "190.168.001.001"));
    req(3, '2', 0);
    req(3, 8, 0);
    assert(!strcmp(w.fields[0], "190.168.001.001"));
    req(3, '2', 0);
    req(3, '.', 0);
    assert(w.lines[0][0] == 8);
    req(3, 'x', 0);
    assert(w.lines[0][0] == 8);
    req(3, 9, 0);
    assert(w.focus == 1 && w.lines[0][1] == 3);
    req(2, 20, 0);
    assert(w.focus == 0 && w.lines[0][1] == 3);
    req(3, 0, 0x4f);
    assert((unsigned char)w.lines[0][0] == 15);
    req(3, '9', 0);
    assert(!strcmp(w.fields[0], "192.168.001.001"));
    req(3, 1, 0);
    assert(!strcmp(w.fields[0], "000.000.000.000"));
    { uint32_t v; assert(parse("255.255.255.255", &v) && v == 0xffffffffu);
      assert(!parse("256.000.000.000", &v)); assert(!parse("1.2.3.4", &v)); }
    req(2, 2, 0);
    req(2, 11, 200);
    req(2, 11, 210);
    rejected = 1;
    req(2, 1, 0);
    assert(w.mode && !applied);
    rejected = 0;
    req(2, 1, 0);
    assert(!w.mode && applied == 1 && last_adapter == 1 && last_mode == 1);
    req(2, 11, 300);
    req(2, 11, 310);
    req(2, 4, 0);
    req(2, 1, 0);
    assert(!w.mode && applied == 2 && last_mode == 2);
    return 0;
}
