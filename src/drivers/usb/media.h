#ifndef REDE_USB_MEDIA69_H
#define REDE_USB_MEDIA69_H
#include "drives.h"
/* One exclusive, polled host backend. Mount is an explicit user action;
 * detach never silently reuses a volume's identity. No cookie wraparound. */
typedef struct
{
    void *ctx;
    usb_storage65 *(*start)(void *);
    int (*online)(void *);
    int (*stop)(void *); /* nonzero only after DMA is quiescent */
} usb_host69;
typedef struct
{
    usb_host69 host;
    usb_drives68 drives;
    usb_storage65 *device;
    uint32_t generation;
} usb_media69;
void usb_media_init69(usb_media69 *, const usb_host69 *);
void usb_media_poll69(usb_media69 *);
int usb_media_stop69(usb_media69 *);
fat32 *usb_media_lookup69(void *, char, int, uint32_t *);
int usb_media_eject69(void *, char, uint32_t);
#endif
