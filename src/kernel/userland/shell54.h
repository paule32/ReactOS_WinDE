#ifndef REDE_SHELL54_KERNEL_H
#define REDE_SHELL54_KERNEL_H
#include "invoke50.h"
#include "iso9660.h"
#include "../../userland/shell32/abi54.h"
#include "../../userland/shell32/net70.h"
#include "../../userland/shell32/app70.h"
/* All mutable filesystem and device state belongs to this supervisor object. */
typedef struct {
 fat32 fs;iso_fs55*cd;void*disk;sector_io read,write;
 int (*probe)(void*,ul32*);ul16 (*date)(void*);
 void (*present)(void*,const ul16*,int);void (*beep)(void*);void*ui;
 ul32 capacity,format_capacity;int mounted,locked,format_pending;
 ul8 format_sector[512];
 /* Optional removable FAT volume lookup. Never falls back to C:. */
 fat32 *(*usb_fs)(void*,char,int,ul32*);
 int (*usb_eject)(void*,char,ul32);void *usb_ctx;
 int (*net_call70)(rede_net70*);
 int (*app_call70)(void*,rede_app70*);void *app_ctx70;ul32 shell_space70;
} ul_shell54;
ul32 ul_shell_service54(void*,ul_platform43*,ul32,ul32,ul32,ul32);
/* Immutable boot bundle: exact same PE bytes as ISO /DBASE files. */
#define UL_SHELL_BUNDLE_MAX 131072u
int ul_shell_bundle54(const ul8*,ul32);
int ul_shell_image54(void*,const char*,const ul_backend*,ul8**,ul32*);
#endif
