#ifndef REDE_USB_DRIVES68_H
#define REDE_USB_DRIVES68_H
#include "volume.h"
typedef struct
{
    usb_volume67 slots[22];
} usb_drives68;
int usb_drive_add68(usb_drives68 *, usb_storage65 *, int writable);
int usb_drive_remove68(usb_drives68 *, char);
fat32 *usb_drive_get68(usb_drives68 *, char);
#endif
