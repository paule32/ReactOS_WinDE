#include "loader_api.h"
static const kmod_kernel_api91 *kernel;
static unsigned self;
static const pe_service91 service = {
    sizeof(pe_service91), KMOD_KERNEL_ABI91, pe_inspect,     pe_map,
    ul_pe_parse,          ul_pe_map,         ul_module_bind, ul_module_export};
int KmodInitialize(const kmod_kernel_api91 *api, unsigned handle)
{
    if (!api || api->size < sizeof(*api) || api->abi != KMOD_KERNEL_ABI91 || !api->publish ||
        !api->withdraw || kernel)
        return -1;
    if (api->publish(api->ctx, handle, KMOD_SERVICE_PE32, &service))
        return -1;
    kernel = api;
    self = handle;
    return 0;
}
int KmodShutdown(void)
{
    if (!kernel || kernel->withdraw(kernel->ctx, self, KMOD_SERVICE_PE32))
        return -1;
    kernel = 0;
    return 0;
}
