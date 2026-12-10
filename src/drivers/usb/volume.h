#ifndef REDE_USB_VOLUME67_H
#define REDE_USB_VOLUME67_H
#include "storage.h"
#include "../../native/native.h"
typedef struct
{
    usb_storage65 *device;
    uint32_t start, count;
    fat32 fs;
    uint8_t mounted, writable;
} usb_volume67;
/* Mount a FAT32 superfloppy or one unambiguous primary FAT32 partition. */
int usb_volume_mount67(usb_volume67 *, usb_storage65 *, int writable);
void usb_volume_unmount67(usb_volume67 *);
#endif
