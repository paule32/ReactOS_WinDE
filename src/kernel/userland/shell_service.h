#ifndef REDE_SHELL54_KERNEL_H
#define REDE_SHELL54_KERNEL_H
#include "invoke.h"
#include "../../drivers/video/video_control351.h"
#include "iso9660.h"
#include "../../userland/shell32/abi.h"
#include "../../userland/shell32/transfer300.h"
#include "../../userland/shell32/net.h"
#include "../../userland/shell32/app.h"
#include "../../userland/shell32/gui.h"
#include "../../userland/shell32/memory.h"
#include "../../userland/shell32/swap.h"
#include "../../userland/shell32/pcm.h"
#include "../../userland/user32/messagebox.h"
#include "../../common/registry336.h"

#define NET117_OWNERS 224u
typedef struct
{
    ul32 space, handle;
} net_owner117;
/* All mutable filesystem and device state belongs to this supervisor object. */
typedef struct
{
    fat32 fs;
    iso_fs55 *cd;
    void *disk;
    sector_io read, write;
    int (*probe)(void *, ul32 *);
    ul16 (*date)(void *);
    ul16 (*time296)(void *);
    void (*present)(void *, const ul16 *, int);
    int (*present50)(void *, const ul16 *, int);
    int (*present60)(void *, const ul16 *, int);
    int (*present213)(void *, const ul16 *, int, unsigned);
    ul16 frame213[DISPLAY213_MAX_CELLS];
    void (*beep)(void *);
    void *ui;
    ul32 capacity, format_capacity, format_owner141, format_space197;
    int mounted, locked, format_pending;
    u8 *registry_live336;
    u32 *registry_next336;
    ul32 dos_epoch288;
    int ftp_active117, net_tracking117; /* supervisor-owned network resource table */
    ul32 ftp_space117, ping_owner141, dns_owner141;
    unsigned foreground141;
    net_owner117 net_owners117[NET117_OWNERS];
    ul8 format_sector[512];
    /* Optional removable FAT volume lookup. Never falls back to C:. */
    fat32 *(*usb_fs)(void *, char, int, ul32 *);
    int (*usb_eject)(void *, char, ul32);
    void *usb_ctx;
    int (*net_call70)(rede_net70 *);
    int (*app_call70)(void *, rede_app70 *);
    void *app_ctx70;
    ul32 shell_space70, app_caller141;
    int (*gui_call)(void *, rede_gui *);
    void *gui_ctx;
    ul32 gui_ftp_space, gui_console_space, gui_documents;
    rede_gui gui_wire;
    ul32 clipboard_base143, clipboard_size143;
    ul32 folder_clip_base193, folder_clip_size193;
    int (*messagebox193)(const rede_messagebox193 *);
    int (*memory_info)(void *, rede_memory *);
    void *memory_ctx;
    int (*swap_call144)(void *, rede_swap *);
    void *swap_ctx144;
    int swap_active144;
    const ata_diagnostic *(*ata_diag115)(void);
    unsigned (*dma_audit115)(void *, ul32 *);
    void *dma_ctx115;
    int (*pcm_call187)(rede_pcm187 *, const int16_t *);
    /* Enabled only around a DBASEW file read. */
    int (*poll_read263)(void);
    int read_break263;
    struct ul_transfer_queue300 *transfer300;
    void *transfer_ctx300;
    int (*transfer_amiga300)(void *, unsigned, const char *, rede_transfer300 *);
    ul32 transfer_amiga_space300;
    video351_control video351;
    const ul32 *video_ticks351;
    ul32 video_ui_space351; /* only during a trusted DISPLAY.EXE call */
} ul_shell54;
#if defined(REDE_FREESTANDING) && defined(REDE_KMOD91) && defined(__i386__)
void ul_ftp_disk_sync370(void);
int ul_ftp_disk_tick370(int cooperative);
void ul_ftp_disk_drop370(ul_shell54 *, ul_platform43 *);
#endif
int ul_transfer_busy300(const ul_shell54 *);
int ul_transfer_amiga_active300(const ul_shell54 *);
int ul_transfer_protect300(const ul_shell54 *,unsigned,const char *,ul32);
void ul_transfer_tick300(ul_shell54 *, ul_platform43 *);
void ul_transfer_drop300(ul_shell54 *, ul_platform43 *);
unsigned ul_transfer_amiga_enqueue300(ul_shell54 *, ul_platform43 *, const char *);
fat32 *ul_shell_dos_volume288(ul_shell54 *, const char *, int, ul32 *);
ul32 ul_shell_service54(void *, ul_platform43 *, ul32, ul32, ul32, ul32);
unsigned ul_network_restore231(ul_shell54 *);
int ul_registry_flush228(ul_shell54 *);
void ul_video_restore394(ul_shell54 *);
struct reg375_edit;
void ul_registry_restore336(ul_shell54 *);
unsigned ul_registry_api336(ul_shell54 *,rede_registry336 *,int);
unsigned ul_registry_edit375(ul_shell54 *, u8 *, const struct reg375_edit *);
unsigned ul_registry_manage377(ul_shell54 *, u8 *, u32 *, const struct reg375_edit *);
unsigned ul_registry_import378(ul_shell54 *, u8 *, u32 *, const u8 *, unsigned);
void ul_net_release117(ul_shell54 *, ul32 space);
void ul_net_reset117(ul_shell54 *);
/* Immutable boot bundle: exact same PE bytes as ISO /DBASE files. */
#define UL_SHELL_BUNDLE_MAX 131072u
int ul_shell_bundle54(const ul8 *, ul32);
int ul_shell_image54(void *, const char *, const ul_backend *, ul8 **, ul32 *);
#endif
