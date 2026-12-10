#include "broker.h"
static int publish(void *ctx, unsigned owner, unsigned service, const void *table)
{
    kmod_broker91 *b = ctx;
    if (!b || !b->runtime || !service || service >= KMOD_SERVICE_MAX91 || !table ||
        owner >= b->runtime->manager.count)
        return -1;
    kmod_service_slot91 *s = &b->slots[service];
    if (s->table || b->runtime->manager.slots[owner].state != 1)
        return -1;
    s->table = table;
    s->owner = owner;
    s->borrowers = 0;
    return 0;
}
static int withdraw(void *ctx, unsigned owner, unsigned service)
{
    kmod_broker91 *b = ctx;
    if (!b || !service || service >= KMOD_SERVICE_MAX91)
        return -1;
    kmod_service_slot91 *s = &b->slots[service];
    if (!s->table || s->owner != owner || s->borrowers)
        return -1;
    *s = (kmod_service_slot91){0};
    return 0;
}
void kmod_broker_init91(kmod_broker91 *b, kmod_runtime91 *r)
{
    if (!b || !r)
        return;
    *b = (kmod_broker91){0};
    b->runtime = r;
    b->api = (kmod_kernel_api91){sizeof(b->api), KMOD_KERNEL_ABI91, b, publish, withdraw};
    r->api = &b->api;
}
const void *kmod_service_acquire91(kmod_broker91 *b, unsigned service)
{
    if (!b || !b->runtime || !service || service >= KMOD_SERVICE_MAX91)
        return 0;
    kmod_service_slot91 *s = &b->slots[service];
    if (!s->table || s->borrowers == ~0u || kmod_pin91(&b->runtime->manager, s->owner))
        return 0;
    s->borrowers++;
    return s->table;
}
int kmod_service_release91(kmod_broker91 *b, unsigned service)
{
    if (!b || !b->runtime || !service || service >= KMOD_SERVICE_MAX91)
        return -1;
    kmod_service_slot91 *s = &b->slots[service];
    if (!s->table || !s->borrowers || kmod_unpin91(&b->runtime->manager, s->owner))
        return -1;
    s->borrowers--;
    return 0;
}
