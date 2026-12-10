#ifndef REDE_BULK66_H
#define REDE_BULK66_H
#include "storage.h"
typedef struct
{
    uint8_t config, iface, in_ep, out_ep;
    uint16_t in_max, out_max;
} usb_bulk_desc66;
int usb_bulk_find_speed69(const uint8_t *, uint32_t, usb_bulk_desc66 *, unsigned);
int usb_bulk_find66(const uint8_t *, uint32_t, usb_bulk_desc66 *);
/* packet callback: exact packet or error; controller owns DMA and NAK timeout. */
typedef struct
{
    void *ctx;
    int (*packet)(void *, uint8_t, uint8_t, void *, uint32_t);
    int (*control)(void *, uint8_t, uint8_t, uint16_t, uint16_t);
    usb_bulk_desc66 desc;
    uint8_t in_toggle, out_toggle;
    usb_storage65 storage;
} usb_bulk66;
int usb_bulk_bind66(usb_bulk66 *);
usb_storage65 *native_usb_storage66(void);
void native_usb_storage_stop66(void);
int native_usb_storage_quiesce69(void);
int native_usb_storage_online69(void);
#endif
