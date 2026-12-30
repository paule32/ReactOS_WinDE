#include "../../../include/boot_api50.h"
#include "../../../include/native_layout.h"
/* One boot-owned, persistent PE32 shell. The kernel owns device I/O; no
 * application code is linked into this image. Serialized ring-3 event calls. */
#include "../shell_service.h"
#include "../dos21_288.h"
#include "../memory_info.h"
#include "pagefile.h"
#include "../atapi.h"
#include "../ahci.h"
#include "../dma.h"
#include "../../../common/sha25675.h"
#include "../../../common/clock152.h"
#include "net_hashes70.h"
#define ARENA_SIZE REDE_ARENA_MAX229
#include "boot_support.h"
#include "disk_cache_boot291.h"
#include "ahci_boot.h"
#ifdef REDE_USB_KERNEL69
#include "../../../drivers/usb/bulk.h"
#include "../../../drivers/usb/media.h"
#include "../../../drivers/usb/ehci.h"
#include "../../../drivers/usb/xhci.h"
#include "usb_boot.h"
#endif
#define BUNDLE ((const ul8*)0x78000u)
/* VGA font helper is declared after the port I/O functions. */
static void out8(ul16, ul8);
static ul8 in8(ul16);
#include "vga_font.h"
#include "vga_display211.h"
typedef struct
{
    ul_loader50 *loader;
    ul_invoker50 invoke;
    ul32 pid, owner141;
    int background;
    int stop_pending;
    ul_slice46 *slice;
} app_slot117;
#ifdef REDE_RDP278
typedef struct {
    app_slot117 app;
    ul_shell54 *svc;
    struct graph_slot159 *project;
    ul32 space, socket, account, stepped;
} remote_slot278;
/* Only numeric per-account counters cross the console boundary. */
typedef struct { ul32 fps10,lo,hi,rate,saved10,limit; } remote_stats284;
/* Kernel-only snapshot, copied by the taskbar before the next shell call. */
typedef struct {
    ul32 state, accounts, active, pending, limit, capacity, paused;
    remote_stats284 rows[16];
} remote_view279;
_Static_assert(sizeof(remote_view279)==28+16*24, "rdptray279.asm");

#endif
typedef struct gui_slot
{
    struct gui_slot *runner267;
    app_slot117 app, command141;
    ul32 id, kind, drive, media, space141;
    int search_pending, save_pending;
    char path[GUI_PATH];
} gui_slot;
typedef struct
{
    font59_state font;
    vga_display211 display211;
    ul_shared50 shared;
    ul_processes processes;
    ul_loader50 loader;
    ul_invoker50 invoke;
    ul_shell54 service;
    ata_disk disk;
    iso_fs55 iso;
    atapi55 cd;
    int recovery235;
    ahci56 sata;
    boot_env50 *env;
    ul32 pid, gate_lo, gate_hi, dos21_lo287, dos21_hi287;
    ul32 dosvectors288[16], dos_depth288;
    app_slot117 app70, ftp117;
#ifdef REDE_RDP278
    remote_slot278 remote[16];
    ul32 listener278,due278,first278;
    ul32 stopped279, retry279;
    remote_view279 tray279;
#endif
    gui_slot gui[GUI_LIMIT];
    ul32 gui_next;
    ul_pagefile144 pagefile144;
    ul_swap144 swap144;
    ul8 swap_bitmap144[(PAGEFILE144_SLOTS + 7) / 8];
} shell_state54;
#ifdef REDE_USB_KERNEL69
/* The experimental USB boot path owns UHCI exclusively; no HID DMA overlap. */
static usb_media69 *usb_media;
static usb_storage65 *usb_start_backend69(void *c)
{
    (void)c;
    if (usb_poison69)
        return 0;
    usb_storage65 *d = usb_xhci_start69();
    if (d || usb_poison69)
        return d;
    d = usb_ehci_start69();
    if (d || usb_poison69)
        return d;
    d = native_usb_storage66();
    if (d)
        usb_backend69 = 1;
    return d;
}
static int usb_online_backend69(void *c)
{
    (void)c;
    return usb_backend69 == 3   ? xhci_online69(&usb_xhci)
           : usb_backend69 == 2 ? ehci_online69(&usb_ehci)
           : usb_backend69 == 1 ? native_usb_storage_online69()
                                : 0;
}
static int usb_stop_backend69(void *c)
{
    (void)c;
    int ok = usb_backend69 == 3   ? usb_xhci_stop69()
             : usb_backend69 == 2 ? usb_ehci_stop69()
             : usb_backend69 == 1 ? native_usb_storage_quiesce69()
                                  : 1;
    usb_backend69 = 0;
    if (!ok)
        usb_poison69 = 1;
    return ok;
}
static void usb_start69(shell_state54 *s)
{
    usb_env69 = s->env;
    /* Reserve the supervisor MMIO PDE before creating any user directory. */
    if (!usb_map69(0x1000u, 4096))
        return;
    usb_unmap69();
    usb_media = allocate(s->env, sizeof(*usb_media));
    if (!usb_media)
        return;
    usb_host69 h = {0, usb_start_backend69, usb_online_backend69, usb_stop_backend69};
    usb_media_init69(usb_media, &h);
    s->service.usb_fs = usb_media_lookup69;
    s->service.usb_eject = usb_media_eject69;
    s->service.usb_ctx = usb_media;
    ul32 generation;
    if (usb_media_lookup69(usb_media, 'E', 1, &generation))
        message("USB69 E: FAT32 READY\n");
    else
        message("USB69 STORAGE UNAVAILABLE - SELECT E TO RETRY\n");
}
#ifdef REDE_USB_BOOT69
/* The EDD boot payload contains the trusted build's three PE images. Only
 * load these from the enumerated USB disk if their exact bytes agree. */
static ul32 boot_generation69;
static int usb_image69(void *ctx, const char *path, const ul_backend *b, ul8 **out, ul32 *n)
{
    ul32 gen, size;
    ul8 *expected = 0, *image = 0;
    *out = 0;
    *n = 0;
    fat32 *f = usb_media_lookup69(ctx, 'E', 0, &gen);
    if (!f || gen != boot_generation69)
        return 0;
    char full[24] = "DBASE      /";
    unsigned k;
    for (k = 0; k < 12; k++)
    {
        full[12 + k] = path[k];
        if (!path[k])
            break;
    }
    if (k != 11)
        return 0;
    if (!ul_shell_image54((void *)BUNDLE, full, b, &expected, &size))
        return 0;
    int ok = ul_fat_image(f, path, b, &image, n) && *n == size;
    if (ok)
        for (ul32 i = 0; i < size; i++)
            if (image[i] != expected[i])
            {
                ok = 0;
                break;
            }
    b->release(b->ctx, expected);
    if (!ok)
    {
        if (image)
            b->release(b->ctx, image);
        *n = 0;
        return 0;
    }
    *out = image;
    return 1;
}
#endif
#endif
#include "kmod_boot.inc"
/* Re-select the secondary channel after a transient boot failure. Keep the
 * primary channel reserved for the guest's data disks. */
static int mount_atapi235(shell_state54 *s)
{
    for (unsigned attempt = 0; attempt < 3; attempt++)
    {
        s->cd = (atapi55){0x170, 0x376, attempt == 2, 0, 0};
        if (!atapi_probe55(&s->cd))
            continue;
        if (iso_mount_capacity55(&s->iso, &s->cd, atapi_read55, s->cd.blocks))
        {
            s->iso.read_batch295=atapi_read295;
            s->service.cd = &s->iso;
            if (attempt)
                message("SH235 ATAPI MOUNT RETRY OK\n");
            return 1;
        }
        message("SH235 ATAPI READY - ISO9660 MOUNT FAILED\n");
    }
    return 0;
}
static shell_state54 *desktop153;
static shell_state54 *amiga_state174;
#include "netapps.inc"
#include "remote278.inc"
#include "dbbridge267.inc"
#include "gui_apps.inc"
static shell_state54 *active;
static int started;
static void out8(ul16 port, ul8 value)
{
    __asm__ volatile("outb %0,%1" ::"a"(value), "Nd"(port));
}
static ul8 in8(ul16 port)
{
    ul8 v;
    __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(port));
    return v;
}
static ul8 rtc(ul8 r)
{
    out8(0x70, r);
    return in8(0x71);
}
static ul32 bcd(ul8 v, ul8 mode)
{
    return mode & 4 ? v : ((v >> 4) > 9 || (v & 15) > 9 ? 255 : (ul32)(v >> 4) * 10 + (v & 15));
}
/* Read twice outside the CMOS update window. Never spin in the idle path. */
static ul32 clock_read152(void)
{
    if (rtc(10) & 128)
        return 0;
    ul8 sec = rtc(0), min = rtc(2), hour = rtc(4), mode = rtc(11);
    if ((rtc(10) & 128) || sec != rtc(0) || min != rtc(2) || hour != rtc(4) || mode != rtc(11) ||
        (rtc(10) & 128))
        return 0;
    return clock_decode152(sec, min, hour, mode);
}
static ul16 fat_time296(void *ctx)
{
    (void)ctx;
    unsigned t=clock_read152();
    if(!t)return 0;
    --t;return (ul16)(((t/3600u)<<11)|(((t/60u)%60u)<<5)|((t%60u)/2u));
}
static ul32 clock_last152, clock_next152;
static ul16 date(void *c)
{
    (void)c;
    static const ul8 days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    for (int i = 0; i < 10000; i++)
    {
        if (rtc(10) & 128)
            continue;
        ul8 d = rtc(7), m = rtc(8), y = rtc(9), cent = rtc(0x32), mode = rtc(11);
        if (rtc(10) & 128 || d != rtc(7) || m != rtc(8) || y != rtc(9) || cent != rtc(0x32) ||
            mode != rtc(11) || rtc(10) & 128)
            continue;
        ul32 year = bcd(y, mode), month = bcd(m, mode), day = bcd(d, mode),
             century = bcd(cent, mode);
        year += century >= 19 && century <= 21 ? century * 100 : (year >= 80 ? 1900 : 2000);
        if (year >= 1980 && year <= 2107 && month >= 1 && month <= 12 && day >= 1 &&
            day <= (ul32)days[month - 1] +
                       (month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)))
            return (ul16)((year - 1980) * 512 + month * 32 + day);
        break;
    }
    return 0;
}
static void present_cells211(bold248 *bold, const ul16 *f, int caret, unsigned cells)
{
    volatile ul16 *v = (volatile ul16 *)0xb8000;
    prepare248(bold,f,cells);
    for (ul32 i = 0; i < cells; i++)
    {
        ul16 next=display_cell248(bold,f[i]);
        if (v[i] != next) v[i] = next;
    }
    out8(0x3d4, 9);
    ul8 end = in8(0x3d5) & 31, start = end >= 2 ? end - 2 : end;
    out8(0x3d4, 0x0b);
    out8(0x3d5, end);
    out8(0x3d4, 0x0a);
    out8(0x3d5, (ul8)(start | (caret < 0 ? 0x20 : 0)));
    if (caret >= 0)
    {
        out8(0x3d4, 0x0e);
        out8(0x3d5, (ul8)(caret >> 8));
        out8(0x3d4, 0x0f);
        out8(0x3d5, (ul8)caret);
    }
}
static void present(void *c, const ul16 *f, int caret)
{
    shell_state54 *s=c;
    (void)vga_mode213(&s->display211,0);
    present_cells211(&s->display211.bold,f,caret,2000);
}
static int present50(void *c, const ul16 *f, int caret)
{
    shell_state54 *s=c;
    if(!vga_mode213(&s->display211,1))return 0;
    present_cells211(&s->display211.bold,f,caret,4000);return 1;
}
static int present60(void *c, const ul16 *f, int caret)
{
    shell_state54 *s=c;
    if(!vga_mode213(&s->display211,2))return 0;
    present_cells211(&s->display211.bold,f,caret,4800);return 1;
}
static int present213(void *c,const ul16 *f,int caret,unsigned mode)
{
    shell_state54 *s=c;
    if(mode>=3 && s->display211.mode213!=mode){
        int found=0;
        for(unsigned d=0;d<32;d++)for(unsigned f=0;f<8;f++){
            ul32 dev=0x80000000u|(d<<11)|(f<<8);
            if(pci_read56(dev,0)==0x11111234u && (pci_read56(dev,8)>>16)==0x0300u)found=1;
        }
        if(!found)return 0;
    }
    if(!vga_mode213(&s->display211,mode))return 0;
    present_cells211(&s->display211.bold,f,caret,display213_cols(mode)*display213_rows(mode));return 1;
}
static void beep(void *c)
{
    (void)c;
    ul8 old = in8(0x61);
    out8(0x43, 0xb6);
    out8(0x42, 0x97);
    out8(0x42, 0x0a);
    out8(0x61, old | 3);
    unsigned edges = 0;
    ul8 prev = 0;
    for (unsigned i = 0; i < 200000 && edges < 88; i++)
    {
        ul8 v = in8(0x61) & 32;
        if (v != prev)
        {
            edges++;
            prev = v;
        }
    }
    out8(0x61, old);
}
static int probe(void *c, ul32 *n)
{
    ata_disk *d = c;
    *d = (ata_disk){0x1f0, 0x3f6, 1, 1, 0};
    if (ata_pio_identify(d))
        return -1;
    *n = d->sectors;
    return 0;
}
static unsigned dma115(void *c, ul32 *count)
{
    shell_state54 *s = c;
    rede_net70 q = {0};
    *count = 0;
    q.version = REDE_NET70_ABI;
    q.op = N105_ADAPTERS;
    q.result = N70_ERROR;
    if (!s->service.net_call70 || s->service.net_call70(&q))
        return DMA115_RECORD;
    return ul_dma_audit115(&q, (const ul8 *)DMA115_BITMAP_BASE, (const ul8 *)DMA115_OWNED_BASE,
                           &s->shared.platform, (ul32)s->env->directory, &s->processes, s->sata.pa,
                           count);
}
static int memory_info142(void *ctx, rede_memory *r)
{
    shell_state54 *s = ctx;
    boot_env50 *e = s->env;
    if (!e->total_pages || !e->free_pages || !e->pmm_bitmap)
        return -1;
    return ul_memory_info142(&s->processes, &s->shared, e->pmm_bitmap, *e->total_pages,
                             *e->free_pages, r);
}
static int swap_call144(void *ctx, rede_swap *r)
{
    shell_state54 *s = ctx;
    int rc = 0;
    if (r->op == SWAP_ENABLE && !s->service.swap_active144)
    {
        if (s->service.format_pending || s->service.locked || !s->service.mounted ||
            !ul_pagefile_open144(&s->pagefile144, &s->service.fs, &s->shared.platform,
                                 PAGEFILE144_SLOTS))
            rc = -1;
        else
        {
            s->swap144 = (ul_swap144){.platform = &s->shared.platform,
                                      .processes = &s->processes,
                                      .ctx = &s->pagefile144,
                                      .read = ul_pagefile_read144,
                                      .write = ul_pagefile_write144,
                                      .bitmap = s->swap_bitmap144,
                                      .slots = PAGEFILE144_SLOTS,
                                      .free_pages = s->env->free_pages};
            if (!ul_swap_bind144(&s->swap144))
            {
                ul_pagefile_close144(&s->pagefile144);
                rc = -1;
            }
            else
            {
                s->service.swap_active144 = 1;
                message("PAGEFILE144 ENABLED\n");
            }
        }
    }
    else if (r->op == SWAP_DISABLE && s->service.swap_active144)
    {
        if (!ul_swap_unbind144(&s->swap144))
            rc = -1;
        else
        {
            ul_pagefile_close144(&s->pagefile144);
            s->service.swap_active144 = 0;
            message("PAGEFILE144 DISABLED\n");
        }
    }
    r->active = s->service.swap_active144;
    r->slots = r->active ? s->swap144.slots : 0;
    r->used = s->swap144.used;
    r->page_in = s->swap144.page_in;
    r->page_out = s->swap144.page_out;
    r->io_errors = s->swap144.io_errors;
    return rc;
}
/* Called by the IDT on the kernel CR3, with the original user context
 * suspended. Only a genuine not-present fault on an owned swap PTE resumes. */
static int swap_fault144(ul32 address, ul32 error)
{
    if (!active || !active->service.swap_active144 || !ul_cpu_current46 ||
        !ul_cpu_current46->active || (error & 13u) != 4u)
        return 0;
    return ul_swap_pagein144(&active->shared.platform, ul_cpu_current46->user_cr3, address);
}
static int valid_env(boot_env50 *e)
{
    ul16 tr;
    __asm__ volatile("str %0" : "=r"(tr));
    return e && e->directory && e->esp0 && e->idt && e->pa && e->pf && e->free_pages &&
           tr == 0x28 && cr3() == (ul32)e->directory;
}
static ul32 boot_dos21_287(void *, const char *);
static fat32 *boot_dos_volume288(void *,const char *,int,ul32 *);
static int boot_dos_output288(void *,const char *,ul32);
static unsigned boot_dos_exec288(void *,ul_process *,const char *,ul32 *,ul32 *);
static int boot_dos_callback288(void *,ul_process *,ul32,const ul32 *,ul32 *);
static int boot_dos_control288(void *,ul_process *);
static unsigned boot_dos_catalog288(void *,const char *);
static void boot_dos_cleanup288(shell_state54 *s)
{
    for(unsigned i=0;i<UL_PROCESS_LIMIT;i++){
        ul_process *p=&s->processes.slots[i];
        if(p->state==UL_RESIDENT){(void)ul_process_exit(&s->processes,p->pid,0);(void)ul_process_reap(&s->processes,p->pid);}
    }
    for(unsigned i=0;i<16;i++)s->env->idt[0x60*2+i]=s->dosvectors288[i];
}
static void install_gate(shell_state54 *s)
{
    ul32 *idt = s->env->idt, handler = (ul32)ul_cpu_gate46;
    s->gate_lo = idt[0x80 * 2];
    s->gate_hi = idt[0x80 * 2 + 1];
    *s->env->amiga_irq=ul_cpu_tick_amiga;
    idt[0x80 * 2] = (handler & 65535u) | (8u << 16);
    idt[0x80 * 2 + 1] = (handler & 0xffff0000u) | 0xee00u;
    s->dos21_lo287=idt[0x21*2];s->dos21_hi287=idt[0x21*2+1];
    handler=(ul32)ul_cpu_dos21_287;
    idt[0x21*2]=(handler&65535u)|(8u<<16);
    idt[0x21*2+1]=(handler&0xffff0000u)|0xee00u;
    s->invoke.service.dos21=boot_dos21_287;
    s->invoke.service.dos21_ctx=s;
    for(unsigned i=0;i<16;i++)s->dosvectors288[i]=idt[0x60*2+i];
    for(unsigned i=0;i<DOS288_VECTORS;i++){
        handler=ul_cpu_dosvectors288[i];
        idt[(0x60+i)*2]=(handler&65535u)|(8u<<16);
        idt[(0x60+i)*2+1]=(handler&0xffff0000u)|0xee00u;
    }
    s->invoke.service.dos_volume288=boot_dos_volume288;
    s->invoke.service.dos_output288=boot_dos_output288;
    s->invoke.service.dos_exec288=boot_dos_exec288;
    s->invoke.service.dos_callback288=boot_dos_callback288;
    s->invoke.service.dos_control288=boot_dos_control288;
    s->invoke.service.dos_catalog288=boot_dos_catalog288;
    s->invoke.service.dos_iso288=&s->iso;
}
static void cleanup(shell_state54 *s)
{
    boot_env50 *e = s->env;
    ul_transfer_drop300(&s->service,&s->shared.platform);
    gui_cleanup(s);
    app_cleanup70(s);
    if (s->pid)
    {
        ul_process *p = ul_process_find(&s->processes, s->pid);
        if (p)
        {
            if (p->state != UL_EXITED)
                ul_process_exit(&s->processes, s->pid, 0);
            (void)ul_loader_destroy50(&s->loader);
            (void)ul_process_reap(&s->processes, s->pid);
        }
    }

#ifdef REDE_USB_KERNEL69
    if (usb_media)
    {
        usb_media_stop69(usb_media);
        release(e, usb_media);
        usb_media = 0;
    }
    usb_table_stop69();
#endif
    if (s->service.swap_active144)
    {
        if (!ul_swap_unbind144(&s->swap144))
        {
            message("PAGEFILE144 CLEANUP FAILED\n");
            return;
        }
        ul_pagefile_close144(&s->pagefile144);
        s->service.swap_active144 = 0;
    }
    (void)vga_mode213(&s->display211,0);
    restore248(&s->display211.bold);
    font59_restore(&s->font);
    e->idt[0x80 * 2] = s->gate_lo;
    e->idt[0x80 * 2 + 1] = s->gate_hi;
    e->idt[0x21*2]=s->dos21_lo287;e->idt[0x21*2+1]=s->dos21_hi287;
    boot_dos_cleanup288(s);
    active = 0;
    if (s->sata.pa)
        ahci_release56(e, &s->sata);
    cache_stop291();
    release(e, s);
    if (kmods_cleanup91(e))
        arena_stop(e);
}
static int call(shell_state54 *s, ul32 op, const ul32 *ev, ul32 *out)
{
    ul_process *p = ul_process_find(&s->processes, s->pid);
    ul32 a[5] = {op, 0, 0, 0, 0};
    if (!p)
        return 0;
    if (ev)
        for (unsigned i = 0; i < 4; i++)
            a[i + 1] = ev[i];
    return ul_call_entry50(&s->invoke, p->pid, p->entry, a, 5, 0, out);
}
static int gui_available220(void);
static void network_bindings231(shell_state54 *s)
{
    /* Existing native module owns the physical NIC and idle polling. */
    const volatile ul32 *native = (const volatile ul32 *)NATIVE_LOAD_BASE;
    if (native[0] == 0x344e4452u && native[1] == 1 && native[0xa4 / 4] == REDE_NET70_MAGIC &&
        native[0xa8 / 4] >= NATIVE_LOAD_BASE && native[0xa8 / 4] < NATIVE_CODE_END)
        s->service.net_call70 = (int (*)(rede_net70 *))(uintptr_t)native[0xa8 / 4];
    if (s->service.net_call70 && native[0xac / 4] == NET92_NATIVE_MAGIC &&
        native[0xb0 / 4] >= NATIVE_LOAD_BASE && native[0xb0 / 4] < NATIVE_CODE_END)
        net_bind_native92 = (int (*)(const net_service91 *))(uintptr_t)native[0xb0 / 4];
    if (s->service.net_call70 && native[0xb4 / 4] == NET105_NATIVE_MAGIC &&
        native[0xbc / 4] >= NATIVE_LOAD_BASE && native[0xbc / 4] < NATIVE_CODE_END)
        rtl_bind_native105 = (int (*)(const rtl_service105 *))(uintptr_t)native[0xbc / 4];
}
static int boot_main(boot_env50 *e)
{
    if (active)
    {
        message("SH54 SINGLE INSTANCE\n");
        return 1;
    }
    if (started || !valid_env(e))
        return 0;
    started = 1;
    message("SH54 LOAD /DBASE/SHELL32.EXE\n");
    if (!arena_start(e))
        return 0;
    shell_state54 *s = allocate(e, sizeof(*s));
    if (!s)
    {
        arena_stop(e);
        return 0;
    }
    zero(s, sizeof(*s));
    s->env = e;
    cache_start291(e);
    install_gate(s);
    kmods_boot91(e);
    ul_platform43 raw = {e, e->directory, BOOT_PA_FN291(e), e->pf, phys, allocate, release};
    if (!ul_shared_init50(&s->shared, &raw) || !ul_process_init(&s->processes, &s->shared.backend))
        goto fail;
    network_bindings231(s);
    const volatile ul32 *native = (const volatile ul32 *)NATIVE_LOAD_BASE;
    if (native[0] == 0x344e4452u && native[1] == 1 &&
        native[0xe4/4] >= NATIVE_LOAD_BASE && native[0xe4/4] < NATIVE_CODE_END)
    {
        void *(*exchange)(unsigned) = (void *(*)(unsigned))(uintptr_t)native[0xe4/4];
        uintptr_t entry = (uintptr_t)exchange(8);
        if (entry >= NATIVE_LOAD_BASE && entry < NATIVE_CODE_END)
            s->service.pcm_call187 = (int (*)(rede_pcm187 *,const int16_t *))entry;
        uintptr_t bind=(uintptr_t)exchange(10);
        if(bind>=NATIVE_LOAD_BASE && bind<NATIVE_CODE_END)
            audio_bind189=(int (*)(const audio189_service *))bind;
    }
    s->service.memory_info = memory_info142;
    s->service.memory_ctx = s;
    s->service.swap_call144 = swap_call144;
    s->service.swap_ctx144 = s;
    s->service.gui_call = gui_call;
    s->service.gui_ctx = s;
    s->gui_next = 1;
    s->service.app_call70 = app_call70;
    s->service.app_ctx70 = s;
    s->service.net_tracking117 = 1;
    s->service.disk = &s->disk;
    s->service.read = ata_pio_read;
    s->service.write = ata_pio_write;
    s->service.probe = probe;
    s->service.ata_diag115 = ata_pio_diagnostic;
    s->service.dma_audit115 = dma115;
    s->service.dma_ctx115 = s;
    s->service.date = date;
    s->service.registry_live336=(u8 *)(uintptr_t)0x30000u;
    s->service.registry_next336=e->registry_next336;
    s->service.time296 = fat_time296;
    s->service.present = present;
    s->service.present50 = present50;
    s->service.present60 = present60;
    s->service.present213 = present213;
    s->service.ui = s;
    s->service.beep = beep;
    s->invoke.service.platform = &s->shared.platform;
    s->invoke.service.processes = &s->processes;
    s->invoke.service.loader = &s->loader;
    s->invoke.service.extension = ul_shell_service54;
    s->invoke.service.extension_ctx = &s->service;
    s->invoke.enter = ul_cpu_enter46;
    s->invoke.esp0 = e->esp0;

#ifdef REDE_USB_KERNEL69
    usb_start69(s);
#endif
#ifndef REDE_ISO_ONLY55
    /* Text boot stages the bundle even when the initial CD probe succeeds. */
    s->recovery235 = ul_get32(BUNDLE) == 0x3250434bu;
#endif
    int iso = mount_atapi235(s);
    if (!iso && ahci_boot56(e, &s->sata))
    {
        iso = iso_mount_capacity55(&s->iso, &s->sata, ahci_read56, s->sata.blocks);
        if (iso)
            message("SH56 AHCI CD OK\n");
    }
    if (iso)
    {
        kmods_iso91(e, &s->iso);
        s->service.cd = &s->iso;
        message("SH55 ISO9660 MOUNT OK\n");
        if (s->iso.rock)
            message("SH56 ROCK RIDGE\n");
        if (s->iso.joliet)
            message("SH56 JOLIET\n");
    }
    else
    {
#ifdef REDE_ISO_ONLY55
        message("SH55 ISO REQUIRED - MOUNT FAILED\n");
        goto fail;
#else
        message("SH55 ISO UNAVAILABLE - BUNDLE FALLBACK\n");
        /* ul_shell_image54 validates the complete bundle before each read. */
        kmods_iso91(e, 0);
#endif
    }

#ifdef REDE_USB_BOOT69
    fat32 *bootusb = usb_media_lookup69(usb_media, 'E', 0, &boot_generation69);
    if (bootusb)
    {
        ul_process *u = ul_spawn_source50(&s->loader, &s->processes, &s->shared.platform,
                                          &s->shared, bootusb, "SHELL32 EXE", 0, "",
                                          ul_dll_invoke50, &s->invoke, usb_image69, usb_media);
        if (u)
        {
            message("USB69 SHELL FROM FAT32\n");
            s->pid = u->pid;
            goto loaded69;
        }
        message("USB69 PE LOAD FAILED - BUNDLE FALLBACK\n");
    }
#endif
    ul_process *p = ul_spawn_source50(&s->loader, &s->processes, &s->shared.platform, &s->shared,
                                      &s->service.fs, "DBASE      /SHELL32 EXE", 0, "DBASE      ",
                                      ul_dll_invoke50, &s->invoke,
#ifdef REDE_ISO_ONLY55
                                      iso_image55, &s->iso
#else
                                      iso ? iso_image55 : ul_shell_image54,
                                      iso ? (void *)&s->iso : (void *)BUNDLE
#endif
    );
    if (!p)
        goto fail;
    s->pid = p->pid;
#ifdef REDE_USB_BOOT69
loaded69:;
#endif
    ul_process *shell = ul_process_find(&s->processes, s->pid);
    if (!shell)
        goto fail;
    if (ul_network_restore231(&s->service))
        message("NET231 REGISTRY RESTORED\n");
    s->service.shell_space70 = shell->space;
    ul32 result, init[4] = {0};
    message(
        "SH54 IMPORTS OK\n"); /* Stage 125: preserve all CP437 slots, including arrows and line art. */
    (void)font59_apply;
    init[0] = 0;
    clock_last152 = clock_read152();
    init[1] = clock_last152;
    init[2] = (ul32)gui_available220();
    clock_next152 = s->env->ticks ? *s->env->ticks + 100u : 0;
    message("SH125 VGA CP437 - UNICODE ESCAPES\n");
    if (!call(s, REDE54_INIT, init, &result) || result)
        goto fail;
    active = s;
    message("SH54 RING3 READY\n");
    return 1;
fail:
    message("SH54 START FAILED\n");
    cleanup(s);
    return 0;
}
static int boot_event(const ul32 *e)
{
    if (!active || !e)
        return -1;
    ul32 tick_event[4] = {3, 0, 0, 0};
    if (e[0] == 3)
    {
        ul32 now = active->env->ticks ? *active->env->ticks : 0;
        if ((int)(now - clock_next152) >= 0)
        {
            ul32 value = clock_read152();
            clock_next152 = now + (value ? 100u : 1u);
            if (value && value != clock_last152)
            {
                clock_last152 = value;
                tick_event[1] = value;
            }
        }
        e = tick_event;
        ftp_tick232(active);
        int transfer_pending=ul_transfer_busy300(&active->service);
        ul_transfer_tick300(&active->service,&active->shared.platform);
        int search_pending = 0;
        for (unsigned i = 0; i < GUI_LIMIT; i++)
            search_pending |= active->gui[i].search_pending | active->gui[i].save_pending;
        if (!e[1] && !search_pending && !transfer_pending && !active->service.foreground141 &&
            (!active->ftp117.pid || active->ftp117.background))
            return 0;
    }
#ifdef REDE_USB_KERNEL69
    if (usb_media)
        usb_media_poll69(usb_media);
#endif
    ul32 result;
    if (!call(active, REDE54_EVENT, e, &result) || result > REDE228_POWER_OFF)
    {
        message("SH54 EVENT FAILED\n");
        cleanup(active);
        return -1;
    }
    return (int)result;
}
#include "wallpaper361.inc"
#include "desktop153.inc"
#include "desktop219.inc"
#include "editor159.inc"
#include "amiga174.inc"
#include "environment221.inc"
#include "../../../common/dos21_287.h"
static ul32 boot_dos21_287(void *ctx,const char *name)
{
    shell_state54 *s=ctx;
    unsigned env=desktop153==s?DOS21_GUI287:active==s?DOS21_TEXT287:DOS21_OTHER287;
    if(!name)return env;
    if(env==DOS21_OTHER287)return 0;
    unsigned sub=boot_probe287(s,name,env==DOS21_GUI287);
    return sub==2||sub==3?sub:0;
}
#include "dos21_boot288.inc"
/* Preserve existing entry offsets. Version 5 appends desktop background paint. */
__attribute__((section(".ul_api"), used)) const struct
{
    ul32 magic, version;
    int (*entry)(boot_env50 *);
    void (*fault)(ul32);
    int (*event)(const ul32 *);
    int (*pagefault)(ul32, ul32);
    int (*desktop)(boot_env50 *);
    int (*desktop_event)(wdm_request153 *);
    editor158 *(*editor)(const ul32 *);
    panel159_wire *(*panel)(const ul32 *);
    const struct graph_desc160 *(*launch)(const char *);
    int (*graph_tick)(const ul32 *);
    int (*amiga)(boot_env50 *);
    int (*amiga_event)(amiga174 *);
    int (*start_gui219)(boot_env50 *);
    int (*switch_environment221)(unsigned);
    int (*video_present280)(const unsigned *);
    void (*wallpaper_paint)(ul16 *,unsigned,unsigned,unsigned);
    /* Build metadata follows the v5 entry table without changing its offsets. */
    char rdp_magic[4];
    ul32 rdp_accounts;
} ul_boot_api = {REDE_BOOT_API_MAGIC, REDE_BOOT_SHELL_VERSION,
                 boot_main,       ul_cpu_abort46,
                 boot_event,      swap_fault144,
                 boot_desktop153, boot_desktop_event153,
                 boot_editor159,  boot_panel159,
                 boot_launch160,  boot_graph_tick160,
                 boot_amiga174,   boot_amiga_event174, boot_start_gui219, boot_switch_environment221, vmware_bridge280,
                 wallpaper_paint361, {'R', 'D', 'P', '1'},
#ifdef REDE_RDP278
                 REDE_RDP278
#else
                 0
#endif
};

_Static_assert(sizeof(ul_boot_api)==(4u+REDE_BOOT_SHELL_ENTRIES)*sizeof(ul32),
               "Ring-3 boot module API and build metadata size");
