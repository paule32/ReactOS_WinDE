#include "media.h"
void usb_media_init69(usb_media69 *m, const usb_host69 *h)
{
    if (!m)
        return;
    *m = (usb_media69){0};
    if (h)
        m->host = *h;
}
int usb_media_stop69(usb_media69 *m)
{
    if (!m || !m->device)
        return 1;
    (void)usb_drive_remove68(&m->drives, 'E');
    int stopped = m->host.stop && m->host.stop(m->host.ctx);
    m->device = 0;
    return stopped;
}
void usb_media_poll69(usb_media69 *m)
{
    if (m && m->device && (!m->device->ready || !m->host.online || !m->host.online(m->host.ctx)))
        usb_media_stop69(m);
}
fat32 *usb_media_lookup69(void *ctx, char drive, int mount, uint32_t *generation)
{
    usb_media69 *m = ctx;
    if (!generation)
        return 0;
    *generation = 0;
    if (!m || drive != 'E')
        return 0;
    usb_media_poll69(m);
    if (!m->device && mount && m->generation < 65535u && m->host.start && m->host.stop &&
        m->host.online)
    {
        usb_storage65 *d = m->host.start(m->host.ctx);
        if (!d)
            return 0;
        if (!m->host.online(m->host.ctx) ||
            usb_drive_add68(&m->drives, d, !d->write_protected) != 'E')
        {
            m->host.stop(m->host.ctx);
            return 0;
        }
        m->device = d;
        m->generation++;
    }
    fat32 *f = usb_drive_get68(&m->drives, drive);
    if (f && m->device)
        *generation = m->generation;
    return f;
}
int usb_media_eject69(void *ctx, char drive, uint32_t generation)
{
    usb_media69 *m = ctx;
    uint32_t actual;
    if (!usb_media_lookup69(m, drive, 0, &actual) || actual != generation)
        return -1;
    if (usb_storage_sync69(m->device))
    {
        usb_media_poll69(m);
        return -1;
    }
    return usb_media_stop69(m) ? 0 : -1;
}
