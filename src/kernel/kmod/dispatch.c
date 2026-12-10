#include "dispatch.h"
static kmod_broker91 *active91;
void pe_dispatch91_set(kmod_broker91 *b)
{
    active91 = b;
}
const pe_service91 *pe_dispatch91_acquire(void)
{
    const pe_service91 *s = kmod_service_acquire91(active91, KMOD_SERVICE_PE32);
    if (s && (s->abi != KMOD_KERNEL_ABI91 || s->size < sizeof(*s)))
    {
        (void)kmod_service_release91(active91, KMOD_SERVICE_PE32);
        return 0;
    }
    return s;
}
void pe_dispatch91_release(void)
{
    (void)kmod_service_release91(active91, KMOD_SERVICE_PE32);
}

const fat_service91 *fat_dispatch91_acquire(void)
{
    const fat_service91 *s = kmod_service_acquire91(active91, KMOD_SERVICE_FAT91);
    if (s && (s->abi != KMOD_KERNEL_ABI91 || s->size < sizeof(*s)))
    {
        (void)kmod_service_release91(active91, KMOD_SERVICE_FAT91);
        return 0;
    }
    return s;
}
void fat_dispatch91_release(void)
{
    (void)kmod_service_release91(active91, KMOD_SERVICE_FAT91);
}
