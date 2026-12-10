#include "drives.h"
int usb_drive_add68(usb_drives68 *d, usb_storage65 *s, int w)
{
    if (!d || !s)
        return -1;
    for (int i = 0; i < 22; i++)
        if (d->slots[i].mounted && d->slots[i].device == s)
            return 'E' + i;
    for (int i = 0; i < 22; i++)
        if (!d->slots[i].mounted)
        {
            if (usb_volume_mount67(&d->slots[i], s, w))
                return -1;
            return 'E' + i;
        }
    return -1;
}
int usb_drive_remove68(usb_drives68 *d, char c)
{
    if (!d || c < 'E' || c > 'Z' || !d->slots[c - 'E'].mounted)
        return -1;
    usb_volume_unmount67(&d->slots[c - 'E']);
    return 0;
}
fat32 *usb_drive_get68(usb_drives68 *d, char c)
{
    if (c >= 'e' && c <= 'z')
        c -= 32;
    if (!d || c < 'E' || c > 'Z')
        return 0;
    usb_volume67 *v = &d->slots[c - 'E'];
    return v->mounted && v->device && v->device->ready ? &v->fs : 0;
}
