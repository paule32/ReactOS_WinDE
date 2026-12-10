#include "subsystem_api.h"
#if KMOD_KIND==2
static const usb_service91 service = {
    sizeof(service),      KMOD_KERNEL_ABI91,  usb_manager_controller70, usb_manager_attach70,
    usb_manager_detach70, usb_manager_poll70, usb_manager_device70,     usb_manager_volume70};
#elif KMOD_KIND==3
static const fat_service91 service = {
    sizeof(service), KMOD_KERNEL_ABI91, fat_mount,    fat_open,    fat_read,
    fat_write,       fat_seek,          fat_create,   fat_mkdir,   fat_delete,
    fat_rmdir,       fat_write_extend,  fat_truncate, fat_mount115};
#elif KMOD_KIND==4
static const exfat_service91 service = {sizeof(service), KMOD_KERNEL_ABI91, exfat_mount77,
                                        exfat_cluster77};
#elif KMOD_KIND==5
static const hive_service91 service = {sizeof(service), KMOD_KERNEL_ABI91, hive_save, hive_load,
                                       hive_load_checked};
#elif KMOD_KIND==6
static const net_service91 service = {
    sizeof(service), KMOD_KERNEL_ABI91, net_init,          net_tick,
    net_input,       net_request70,     sizeof(net_state), NET92_SERVICE_VERSION};
#elif KMOD_KIND==7
static const font_service91 service = {sizeof(service),  KMOD_KERNEL_ABI91, ttf_open,
                                       ttf_glyph,        ttf_outline,       ttf_advance,
                                       ttf_raster_simple};
#elif KMOD_KIND==8
static const wm_service91 service = {sizeof(service), KMOD_KERNEL_ABI91, wm_caption91, wm_edges91};
#elif KMOD_KIND==9
static const rtl_service105 service = {sizeof(service), RTL105_SERVICE_ABI, RTL105_SERVICE_VERSION,
                                       sizeof(rtl8139), rtl8139_send,       rtl8139_recv,
                                       rtl8139_next105, rtl8139_init_at105};
#else
#error unknown service
#endif
static const kmod_kernel_api91 *kernel;
static unsigned self;
int KmodInitialize(const kmod_kernel_api91 *api, unsigned handle)
{
    if (!api || api->size < sizeof(*api) || api->abi != KMOD_KERNEL_ABI91 || !api->publish ||
        !api->withdraw || kernel)
        return -1;
    if (api->publish(api->ctx, handle, KMOD_KIND, &service))
        return -1;
    kernel = api;
    self = handle;
    return 0;
}
int KmodShutdown(void)
{
    if (!kernel || kernel->withdraw(kernel->ctx, self, KMOD_KIND))
        return -1;
    kernel = 0;
    return 0;
}
