#ifndef REDE_USB_MANAGER70_H
#define REDE_USB_MANAGER70_H
#include "drives.h"
/* Backend owns controller scheduling, enumeration, hub routes and DMA.
 * Device IDs must remain unique until detach; callbacks run serially. */
#define USB70_DEVICES 32
#define USB70_CONTROLLERS 8
typedef struct
{
    void *ctx;
    void (*poll)(void *);
} usb_controller70;
typedef struct
{
    uint32_t id, parent, generation;
    usb_storage65 *storage;
    uint8_t controller, kind;
    char drive;
} usb_device70;
enum
{
    USB70_HUB = 1,
    USB70_HID = 2,
    USB70_STORAGE = 3
};
typedef struct
{
    usb_controller70 controllers[USB70_CONTROLLERS];
    usb_device70 devices[USB70_DEVICES];
    usb_drives68 drives;
    uint32_t generation;
    unsigned controllers_count;
} usb_manager70;
int usb_manager_controller70(usb_manager70 *, usb_controller70);
int usb_manager_attach70(usb_manager70 *, unsigned, uint32_t, uint32_t, unsigned, usb_storage65 *);
void usb_manager_detach70(usb_manager70 *, unsigned, uint32_t);
void usb_manager_poll70(usb_manager70 *);
const usb_device70 *usb_manager_device70(const usb_manager70 *, unsigned);
fat32 *usb_manager_volume70(usb_manager70 *, char, uint32_t);
#endif
