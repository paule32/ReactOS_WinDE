#ifndef REDE_BROKER91_H
#define REDE_BROKER91_H
#include "module_runtime.h"
#include "loader_api.h"
#define KMOD_SERVICE_MAX91 32
typedef struct
{
    const void *table;
    unsigned owner, borrowers;
} kmod_service_slot91;
typedef struct
{
    kmod_runtime91 *runtime;
    kmod_kernel_api91 api;
    kmod_service_slot91 slots[KMOD_SERVICE_MAX91];
} kmod_broker91;
void kmod_broker_init91(kmod_broker91 *, kmod_runtime91 *);
const void *kmod_service_acquire91(kmod_broker91 *, unsigned);
int kmod_service_release91(kmod_broker91 *, unsigned);
#endif
