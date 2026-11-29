#ifndef REDE_USB_HID_H
#define REDE_USB_HID_H
#include "../../native/native.h"
typedef struct {u8 config,iface,endpoint,maxpacket,interval;} hid_interface;
typedef struct {u32 type,scan,ascii,flags;} hid_event;
typedef struct {u8 previous[8],caps,repeat;u32 deadline;hid_event queue[16];u8 head,tail;} hid_keyboard;
int hid_find_boot(const u8*,u32,hid_interface*);
int hid_find_boot_mouse(const u8*,u32,hid_interface*);
int hid_mouse_report(const u8*,u32,u8*,hid_event*);
void hid_report(hid_keyboard*,const u8*,u32);
int hid_next(hid_keyboard*,u32,hid_event*);
int native_usb_start(u32);
int native_usb_poll(u32,hid_event*);
#endif
