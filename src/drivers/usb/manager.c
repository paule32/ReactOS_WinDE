#include "manager.h"
int usb_manager_controller70(usb_manager70 *m, usb_controller70 c)
{
    if (!m || !c.poll || m->controllers_count >= USB70_CONTROLLERS)
        return -1;
    unsigned i = m->controllers_count++;
    m->controllers[i] = c;
    return (int)i;
}
static usb_device70 *find(usb_manager70 *m, unsigned c, uint32_t id)
{
    for (unsigned i = 0; i < USB70_DEVICES; i++)
        if (m->devices[i].id == id && m->devices[i].controller == c)
            return &m->devices[i];
    return 0;
}
int usb_manager_attach70(usb_manager70 *m, unsigned c, uint32_t id, uint32_t parent, unsigned kind,
                         usb_storage65 *s)
{
    if (!m || c >= m->controllers_count || !id || find(m, c, id) || kind < USB70_HUB ||
        kind > USB70_STORAGE || m->generation >= 65535u)
        return -1;
    if (parent)
    {
        usb_device70 *p = find(m, c, parent);
        if (!p || p->kind != USB70_HUB)
            return -1;
    }
    if ((kind == USB70_STORAGE) != !!s)
        return -1;
    for (unsigned i = 0; i < USB70_DEVICES; i++)
        if (s && m->devices[i].storage == s)
            return -1;
    for (unsigned i = 0; i < USB70_DEVICES; i++)
        if (!m->devices[i].id)
        {
            usb_device70 *d = &m->devices[i];
            *d = (usb_device70){id, parent, ++m->generation, s, (uint8_t)c, (uint8_t)kind, 0};
            if (s)
            {
                int drive = usb_drive_add68(&m->drives, s, !s->write_protected);
                if (drive >= 0)
                    d->drive = (char)drive;
            }
            return (int)i;
        }
    return -1;
}
void usb_manager_detach70(usb_manager70 *m, unsigned c, uint32_t id)
{
    if (!m || !id)
        return;
    usb_device70 *d = find(m, c, id);
    if (!d)
        return;
    for (unsigned i = 0; i < USB70_DEVICES; i++)
        if (m->devices[i].id && m->devices[i].controller == c && m->devices[i].parent == id)
            usb_manager_detach70(m, c, m->devices[i].id);
    if (d->drive)
        usb_drive_remove68(&m->drives, d->drive);
    *d = (usb_device70){0};
}
void usb_manager_poll70(usb_manager70 *m)
{
    if (!m)
        return;
    for (unsigned i = 0; i < m->controllers_count; i++)
        m->controllers[i].poll(m->controllers[i].ctx);
    for (unsigned i = 0; i < USB70_DEVICES; i++)
    {
        usb_device70 *d = &m->devices[i];
        if (d->storage && !d->storage->ready)
            usb_manager_detach70(m, d->controller, d->id);
    }
}
const usb_device70 *usb_manager_device70(const usb_manager70 *m, unsigned i)
{
    return m && i < USB70_DEVICES && m->devices[i].id ? &m->devices[i] : 0;
}
fat32 *usb_manager_volume70(usb_manager70 *m, char drive, uint32_t generation)
{
    if (!m || !generation)
        return 0;
    for (unsigned i = 0; i < USB70_DEVICES; i++)
        if (m->devices[i].id && m->devices[i].drive == drive &&
            m->devices[i].generation == generation)
            return usb_drive_get68(&m->drives, drive);
    return 0;
}
