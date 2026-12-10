#include "net.h"
/* Serialized Ring-0 owner. Caller pins the module until successful detach.
 * The driver and net_state never move; DHCP, ARP and counters are preserved.
 * Cooperative requests are cancelled before switching code owners. */
static const net_service91 *active;
static int reset92(const net_service91 *s, net_state *n)
{
    rede_net70 r = {0};
    r.version = REDE_NET70_ABI;
    r.op = N70_RESET;
    int rc = s ? s->request(n, &r) : net_request70(n, &r);
    return rc || r.result || r.reserved[0] != N92_ACK0 || r.reserved[1] != N92_ACK1 ? -1 : 0;
}
int net_bind92(const net_service91 *s, net_state *n)
{
    if (s == active)
        return 0;
    if (s && (s->size < sizeof(*s) || s->abi != NET92_SERVICE_ABI ||
              s->version != NET92_SERVICE_VERSION || s->state_size != sizeof(net_state) ||
              !s->request || !s->tick || !s->input || !s->init))
        return -1;
    if (reset92(active, n) || reset92(s, n))
        return -1;
    active = s;
    return 0;
}
int net_module_active92(void)
{
    return active != 0;
}
void net_tick92(net_state *n, u32 now)
{
    if (active)
        active->tick(n, now);
    else
        net_tick(n, now);
}
int net_input92(net_state *n, const u8 *f, u32 len)
{
    return active ? active->input(n, f, len) : net_input(n, f, len);
}
int net_request92(net_state *n, rede_net70 *r)
{
    return active ? active->request(n, r) : net_request70(n, r);
}
