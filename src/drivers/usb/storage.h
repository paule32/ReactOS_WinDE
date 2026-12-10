#ifndef REDE_USB_STORAGE65_H
#define REDE_USB_STORAGE65_H
#include <stdint.h>
/* USB Mass Storage Bulk-Only Transport. The bus backend owns enumeration,
 * endpoint toggles, DMA, timeouts and class reset / clear-halt recovery. */
typedef struct
{
    void *ctx;
    int (*out)(void *, const void *, uint32_t);
    int (*in)(void *, void *, uint32_t);
    int (*recover)(void *);
    uint32_t tag, blocks, block_size;
    uint8_t lun, ready, write_protected;
} usb_storage65;
int usb_storage_capacity65(usb_storage65 *);
int usb_storage_probe69(usb_storage65 *);
int usb_storage_sync69(usb_storage65 *);
int usb_storage_read65(usb_storage65 *, uint32_t lba, uint32_t count, void *);
int usb_storage_write65(usb_storage65 *, uint32_t lba, uint32_t count, const void *);
#endif
