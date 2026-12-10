#ifndef REDE_SUBSYSTEM_API91_H
#define REDE_SUBSYSTEM_API91_H
#include "loader_api.h"
#include "../../native/native.h"
#include "../../native/network/network.h"
#include "../../native/network/net.h"
#include "../../drivers/usb/manager.h"
#include "exfat.h"
#include "wm_geometry.h"
enum
{
    KMOD_SERVICE_USB91 = 2,
    KMOD_SERVICE_FAT91 = 3,
    KMOD_SERVICE_EXFAT91 = 4,
    KMOD_SERVICE_HIVE91 = 5,
    KMOD_SERVICE_NET91 = 6,
    KMOD_SERVICE_FONT91 = 7,
    KMOD_SERVICE_WM91 = 8,
    KMOD_SERVICE_RTL105 = 9
};
typedef struct
{
    uint32_t size, abi;
    int (*controller)(usb_manager70 *, usb_controller70);
    int (*attach)(usb_manager70 *, unsigned, uint32_t, uint32_t, unsigned, usb_storage65 *);
    void (*detach)(usb_manager70 *, unsigned, uint32_t);
    void (*poll)(usb_manager70 *);
    const usb_device70 *(*device)(const usb_manager70 *, unsigned);
    fat32 *(*volume)(usb_manager70 *, char, uint32_t);
} usb_service91;
typedef struct
{
    uint32_t size, abi;
    int (*mount)(fat32 *, void *, sector_io, sector_io, u32);
    int (*open)(fat32 *, const char *, fatfile *);
    int (*read)(fatfile *, void *, u32, u32 *);
    int (*write)(fatfile *, const void *, u32, u32 *);
    int (*seek)(fatfile *, u32);
    int (*create)(fat32 *, const char *, fatfile *);
    int (*mkdir)(fat32 *, const char *);
    int (*remove)(fat32 *, const char *);
    int (*rmdir)(fat32 *, const char *);
    int (*extend)(fatfile *, const void *, u32, u32 *);
    int (*truncate)(fatfile *, u32);
    int (*mount_detail115)(fat32 *, void *, sector_io, sector_io, u32, u32 *);
} fat_service91;
typedef struct
{
    uint32_t size, abi;
    int (*mount)(exfat77 *, void *, exfat_read77, uint32_t);
    int (*cluster)(const exfat77 *, uint32_t, uint32_t, uint8_t *);
} exfat_service91;
typedef struct
{
    uint32_t size, abi;
    int (*save)(fatfile *, fatfile *, const void *, u32, u32);
    int (*load)(fatfile *, fatfile *, void *, u32, u32 *);
    int (*checked)(fatfile *, fatfile *, void *, u32, u32 *, int (*)(const u8 *));
} hive_service91;
typedef struct
{
    uint32_t size, abi;
    int (*open)(ttf *, void *, read_at, u32);
    int (*glyph)(ttf *, u32, u32 *);
    int (*outline)(ttf *, u32, u32 *, u32 *);
    int (*advance)(ttf *, u32, u16 *);
    int (*raster)(ttf *, u32, u32, u8 *, u32, u32, raster_work *);
} font_service91;
typedef struct
{
    uint32_t size, abi;
    unsigned (*caption)(uint32_t, uint32_t, uint32_t, uint32_t);
    unsigned (*edges)(uint32_t, uint32_t, uint32_t, uint32_t);
} wm_service91;
#endif
