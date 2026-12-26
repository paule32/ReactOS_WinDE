/* Trusted build-embedded PE32 modules. No user-supplied Ring-0 code. */
#include "../../kmod/module_runtime.h"
#include "../../kmod/broker.h"
#include "../../kmod/dispatch.h"
#include "../../../drivers/audio/pcm187.h"
#include "../../../drivers/video/bochs264.h"
#include "../../../drivers/video/vmware274_activate.h"
#include "../../../drivers/video/vmware279_present.h"
#include "kmod_images91.h"
#include "kmod_files91.h"
typedef struct
{
    kmod_runtime91 runtime;
    kmod_broker91 broker;
} boot_kmods91;
static boot_kmods91 *boot_kmods;
static int (*net_bind_native92)(const net_service91 *);
static const net_service91 *net_bound92;
static int (*rtl_bind_native105)(const rtl_service105 *);
static const rtl_service105 *rtl_bound105;
static int (*audio_bind189)(const audio189_service *);
static const audio189_service *audio_bound189;
static int audio_attach189(void)
{
    if(audio_bound189) return 0;
    if(!boot_kmods||!audio_bind189) return -1;
    const audio189_service *a=kmod_service_acquire91(&boot_kmods->broker,AUDIO189_SERVICE);
    if(!a) return -1;
    if(audio_bind189(a)) { (void)kmod_service_release91(&boot_kmods->broker,AUDIO189_SERVICE); return -1; }
    audio_bound189=a; message("AUDIO189 AUDIO.SYS ACTIVE\n"); return 0;
}
static int audio_detach189(void)
{
    if(!audio_bound189) return 0;
    if(audio_bind189(0)) return -1;
    audio_bound189=0;
    return kmod_service_release91(&boot_kmods->broker,AUDIO189_SERVICE);
}
static int rtl_attach105(void)
{
    if (rtl_bound105)
        return 0;
    if (!boot_kmods || !rtl_bind_native105)
        return -1;
    const rtl_service105 *d = kmod_service_acquire91(&boot_kmods->broker, KMOD_SERVICE_RTL105);
    if (!d)
        return -1;
    if (rtl_bind_native105(d))
    {
        (void)kmod_service_release91(&boot_kmods->broker, KMOD_SERVICE_RTL105);
        return -1;
    }
    rtl_bound105 = d;
    message("NET105 RTL8139.SYS ACTIVE\n");
    return 0;
}
static int rtl_detach105(void)
{
    if (!rtl_bound105)
        return 0;
    if (rtl_bind_native105(0))
        return -1;
    rtl_bound105 = 0;
    return kmod_service_release91(&boot_kmods->broker, KMOD_SERVICE_RTL105);
}

static int net_attach92(void)
{
    if (net_bound92)
        return 0;
    if (!boot_kmods || !net_bind_native92)
        return -1;
    const net_service91 *s = kmod_service_acquire91(&boot_kmods->broker, KMOD_SERVICE_NET91);
    if (!s)
        return -1;
    if (net_bind_native92(s))
    {
        (void)kmod_service_release91(&boot_kmods->broker, KMOD_SERVICE_NET91);
        return -1;
    }
    net_bound92 = s;
    message("NET92 NETWORK.KMOD ACTIVE\n");
    return 0;
}
static int net_detach92(void)
{
    if (!net_bound92)
        return 0;
    if (net_bind_native92(0))
        return -1;
    net_bound92 = 0;
    if (kmod_service_release91(&boot_kmods->broker, KMOD_SERVICE_NET91))
        return -1;
    message("NET92 STATIC FALLBACK\n");
    return 0;
}
static int net_eq92(const char *a, const char *b)
{
    while (*a && *b)
    {
        char x = *a++, y = *b++;
        if (x >= 'A' && x <= 'Z')
            x += 32;
        if (y >= 'A' && y <= 'Z')
            y += 32;
        if (x != y)
            return 0;
    }
    return !*a && !*b;
}
static int kprotect91(void *c, void *p, size_t n, unsigned flags)
{
    boot_env50 *e = c;
    ul32 a = (ul32)(uintptr_t)p;
    if ((a & 4095) || a < ARENA || a >= ARENA + ARENA_SIZE || !n || n > ARENA + ARENA_SIZE - a)
        return -1;
    for (ul32 i=0;i<n;i+=4096) {
        ul32 *entry=arena_pte229(e,(a+i-ARENA)/4096u);
        if(!entry || !(*entry&PTE_ADDR)) return -1;
    }
    for (ul32 i=0;i<n;i+=4096) {
        ul32 *entry=arena_pte229(e,(a+i-ARENA)/4096u);
        *entry=(*entry&PTE_ADDR)|(flags?1u:0u)|(flags&2?2u:0u);
    }
    flush();
    return 0;
}
/* The prefix and allocator metadata are outside all protected image pages. */
static void *kalloc91(void *c, size_t n)
{
    if (!n || n > ARENA_SIZE - 8192)
        return 0;
    void *raw = allocate(c, (ul32)n + 8192);
    if (!raw)
        return 0;
    ul32 a = ((ul32)(uintptr_t)raw + 4099u) & ~4095u;
    ((void **)a)[-1] = raw;
    return (void *)a;
}
static void kfree91(void *c, void *p, size_t n)
{
    void *raw = ((void **)p)[-1];
    if (!kprotect91(c, p, n, 3))
        release(c, raw);
}
/* Map one Intel HDA BAR before any ring-3 address-space is cloned.
 * No DMA or device commands here; the native/audio module owns those. */
static void audio_hda190_map(boot_env50 *e)
{
    const volatile ul32 *native=(const volatile ul32 *)NATIVE_LOAD_BASE;
    if(native[0]!=0x344e4452u||native[1]!=1||native[0xe4/4]<NATIVE_LOAD_BASE||native[0xe4/4]>=NATIVE_CODE_END)return;
    void *(*exchange)(unsigned)=(void *(*)(unsigned))(uintptr_t)native[0xe4/4];
    uintptr_t setter=(uintptr_t)exchange(12);
    if(setter<NATIVE_LOAD_BASE||setter>=NATIVE_CODE_END)return;
    const unsigned va=0x56c00000u;
    if(e->directory[va>>22])return;
    for(unsigned d=0;d<32;d++)for(unsigned f=0;f<8;f++) {
        unsigned a=0x80000000u|(d<<11)|(f<<8),id=pci_read56(a,0);
        if((id&65535u)!=0x8086u||(pci_read56(a,8)>>8)!=0x040300u)continue;
        unsigned bar=pci_read56(a,0x10),type=bar&6u;
        if((bar&1)||!(bar&~15u)||(type!=0&&type!=4)||(type==4&&pci_read56(a,0x14)))return;
        bar&=~15u;if((bar&4095u)||bar>0xffffc000u)return;
        unsigned page=e->pa(e);if(!page)return;
        ul32 *pt=phys(e,page);if(!pt){e->pf(e,page);return;}
        zero(pt,4096);for(unsigned i=0;i<4;i++)pt[i]=(bar+i*4096u)|0x1bu;
        e->directory[va>>22]=page|3u;flush();
        ((void (*)(void *))setter)((void *)(uintptr_t)va);return;
    }
}
static void kmods_boot91(boot_env50 *e)
{
    audio_hda190_map(e);
    boot_kmods = allocate(e, sizeof(*boot_kmods));
    if (!boot_kmods)
        return;
    zero(boot_kmods, sizeof(*boot_kmods));
    kmod_runtime91 *r = &boot_kmods->runtime;
    r->memory = (kmod_memory91){e, kalloc91, kfree91, kprotect91};
    kmod_broker_init91(&boot_kmods->broker, r);
    pe_dispatch91_set(&boot_kmods->broker);
    int id = kmod_image_register91(r, kmod_peloader91, sizeof kmod_peloader91);
    if (id >= 0 && !kmod_load91(&r->manager, (unsigned)id))
        message("KMOD91 PELOADER RUNNING\n");
    else
        message("KMOD91 PELOADER UNAVAILABLE - STATIC FALLBACK\n");
    if (kmod_image_register91(r, kmod_probe91, sizeof kmod_probe91) < 0)
        message("KMOD91 PROBE REGISTER FAILED\n");
}
/* Probe only: the existing BIOS framebuffer remains the display owner. */
static void bochs_attach263(void) {
    kmod_runtime91 *r=&boot_kmods->runtime;
    int id=kmod_find91(&r->manager,"bochs.sys");
    if(id<0 || r->manager.slots[id].owners) return;
    for(unsigned d=0;d<32;d++) for(unsigned f=0;f<8;f++) {
        unsigned dev=0x80000000u|(d<<11)|(f<<8);
        if(pci_read56(dev,0)!=0x11111234u || (pci_read56(dev,8)>>24)!=3u || !(pci_read56(dev,4)&2u)) continue;
        if(kmod_load91(&r->manager,(unsigned)id)) return;
        const bochs264_service *s=kmod_service_acquire91(&boot_kmods->broker,BOCHS263_SERVICE);
        bochs263_result result={0};
        int ok=s && s->size==sizeof(*s) && s->abi==BOCHS264_ABI && s->probe && !s->probe(0x11111234u,pci_read56(dev,0x10),&result) && result.size==sizeof(result) && result.abi==BOCHS263_ABI;
        if(ok) {
            bochs264_mode mode={0}; bochs264_caps caps={0};
            mode.size=sizeof(mode); caps.size=sizeof(caps);
            if(s->get_mode && s->get_caps && !s->get_mode(&mode) && !s->get_caps(&caps))
                message("VIDEO264 MODE AND CAPS READ OK\n");
        }
        if(s) (void)kmod_service_release91(&boot_kmods->broker,BOCHS263_SERVICE);
        if(ok) message("VIDEO263 BOCHS.SYS PROBE OK - BIOS DISPLAY RETAINED\n");
        else { (void)kmod_unload91(&r->manager,(unsigned)id); message("VIDEO263 BOCHS PROBE FAILED - BIOS FALLBACK\n"); }
        return;
    }
}
/* Explicit internal entry only: caller must establish exclusive ownership,
 * obtain BAR mask while quiescent, and serialize on kernel CR3. */
static vmware274_binding vmware_binding275;
static const vmware267_service *vmware_bound275;
static vmware267_info vmware_info275;
static int __attribute__((used,section(".text.vmware_activate275"))) vmware_activate275(boot_env50 *e,unsigned dev,unsigned mask)
{
    if(!e || !boot_kmods || vmware_bound275 || vmware_binding275.state ||
       !e->video_map275 || !e->video_unmap275 || pci_read56(dev,0)!=0x040515adu ||
       (pci_read56(dev,8)>>24)!=3u || (pci_read56(dev,4)&7u)!=3u) return -1;
    const vmware267_service *s=kmod_service_acquire91(&boot_kmods->broker,VMWARE267_SERVICE);
    if(!s) return -1;
    vmware_info275.size=sizeof(vmware_info275);
    int rc=-1;
    if(s->size==sizeof(*s) && s->abi==VMWARE267_ABI && s->probe &&
       !s->probe(0x040515adu,pci_read56(dev,0x10),&vmware_info275)) {
        vmware274_mapping ops={e->video_map275,e->video_unmap275};
        rc=vmware274_activate(&vmware_binding275,&ops,s,&vmware_info275,pci_read56(dev,0x18),mask);
    }
    if(vmware_binding275.state || kmod_service_release91(&boot_kmods->broker,VMWARE267_SERVICE))
        vmware_bound275=s;
    return rc;
}
#include "../../../drivers/video/vmware276_stop.h"
static int __attribute__((used,section(".text.vmware_stop276"))) vmware_stop276(boot_env50 *e) {
    if(!e || !boot_kmods || !vmware_bound275 || !e->video_unmap275) return -1;
    vmware274_mapping ops={e->video_map275,e->video_unmap275};
    int rc=vmware276_stop(&vmware_binding275,&ops,vmware_bound275,&vmware_info275);
    if(!rc) {
        if(kmod_service_release91(&boot_kmods->broker,VMWARE267_SERVICE)) return -4;
        vmware_bound275=0;
    }
    return rc;
}
/* Explicit offline operation only: caller must stop all display users and DMA.
 * BDF is retained until both FIFO and broker reference are released. */
static unsigned vmware_owned278, vmware_bdf278;
static int __attribute__((used,section(".text.vmware_start278"))) vmware_start278(boot_env50 *e,unsigned bdf,unsigned offline) {
    unsigned bar[2], dev=bdf|0x80000000u;
    if(!e || offline!=1 || (bdf&0xff0000ffu) || vmware_owned278 || vmware_bound275 || vmware_binding275.state || !e->pci_claim278 || !e->pci_release278 || !e->pci_size278 || pci_read56(dev,0)!=0x040515adu || (pci_read56(dev,8)>>24)!=3u || (pci_read56(dev,4)&7u)!=3u) return -1;
    if(e->pci_claim278(bdf)) return -1;
    vmware_owned278=1; vmware_bdf278=bdf;
    int rc=-1;
    if(!e->pci_size278(bdf,bar) && pci_read56(dev,0x18)==bar[0] && (pci_read56(dev,4)&7u)==3u)
        rc=vmware_activate275(e,dev,bar[1]);
    if(!vmware_bound275 && !vmware_binding275.state) {
        if(e->pci_release278(bdf)) return -4;
        vmware_owned278=0;
    }
    return rc;
}
static int __attribute__((used,section(".text.vmware_end278"))) vmware_end278(boot_env50 *e) {
    if(!e || !vmware_owned278 || !e->pci_release278) return -1;
    if(vmware_bound275 || vmware_binding275.state) {
        int rc=vmware_stop276(e); if(rc) return rc;
    }
    if(e->pci_release278(vmware_bdf278)) return -4;
    vmware_owned278=0; return 0;
}
/* Explicit present entry; not called by the live compositor yet. */
static int __attribute__((used,section(".text.vmware_present279"))) vmware_present279(unsigned physical,unsigned pitch,unsigned width,unsigned height,const vmware279_rect *r,unsigned count) {
    if(!vmware_owned278) return -1;
    return vmware279_present(&vmware_binding275,vmware_bound275,&vmware_info275,physical,pitch,width,height,r,count);
}
/* Kernel-only request: physical identity mapped scanout, pitch, dimensions,
 * then one rectangle. Recheck live device before publishing. */
static int vmware_bridge280(const unsigned *q) {
    if(!q || !vmware_owned278 || vmware_binding275.state!=1 || !vmware_bound275) return -1;
    unsigned dev=vmware_bdf278|0x80000000u;
    vmware267_info live={0}; live.size=sizeof(live);
    if(pci_read56(dev,0)!=0x040515adu || (pci_read56(dev,4)&3u)!=3u ||
       !vmware_bound275->probe || vmware_bound275->probe(0x040515adu,pci_read56(dev,0x10),&live) ||
       live.io!=vmware_info275.io || live.fifo!=vmware_info275.fifo || live.fifo_bytes!=vmware_info275.fifo_bytes ||
       live.framebuffer!=vmware_info275.framebuffer || live.fb_offset!=vmware_info275.fb_offset ||
       live.width!=vmware_info275.width || live.height!=vmware_info275.height || live.pitch!=vmware_info275.pitch ||
       live.bpp!=16 || !live.enable) { vmware_binding275.state=2; return -4; }
    vmware279_rect r={q[4],q[5],q[6],q[7]};
    return vmware_present279(q[0],q[1],q[2],q[3],&r,1);
}
static void vmware_attach267(void) {
    kmod_runtime91 *r=&boot_kmods->runtime;
    int id=kmod_find91(&r->manager,"vmware.sys");
    if(id<0 || r->manager.slots[id].owners) return;
    for(unsigned d=0;d<32;d++) for(unsigned f=0;f<8;f++) {
        unsigned dev=0x80000000u|(d<<11)|(f<<8);
        if(pci_read56(dev,0)!=0x040515adu || (pci_read56(dev,8)>>24)!=3u || !(pci_read56(dev,4)&1u)) continue;
        if(kmod_load91(&r->manager,(unsigned)id)) return;
        const vmware267_service *s=kmod_service_acquire91(&boot_kmods->broker,VMWARE267_SERVICE);
        vmware267_info info={0}; info.size=sizeof(info);
        int ok=s && s->size==sizeof(*s) && s->abi==VMWARE267_ABI && s->probe && !s->probe(0x040515adu,pci_read56(dev,0x10),&info);
        if(s) (void)kmod_service_release91(&boot_kmods->broker,VMWARE267_SERVICE);
        if(ok) {
            unsigned bar=pci_read56(dev,0x18);
            if((pci_read56(dev,4)&2u) && !(bar&7u) && (bar&~15u)==info.fifo && info.fifo && !(info.fifo&4095u) && info.fifo_bytes>=4096u && !(info.fifo_bytes&4095u) && info.fifo_bytes<=0x01000000u)
                message("VIDEO271 FIFO BAR BASE MATCH - SIZE AND OWNERSHIP NOT VERIFIED\n");
            else message("VIDEO271 FIFO BAR REJECTED - BIOS FALLBACK\n");
            message("VIDEO267 VMWARE.SYS PROBE OK - BIOS DISPLAY RETAINED\n");
        }
        else { (void)kmod_unload91(&r->manager,(unsigned)id); message("VIDEO267 VMWARE PROBE FAILED - BIOS FALLBACK\n"); }
        return;
    }
}
static void kmods_iso_select189(boot_env50 *e, iso_fs55 *fs, int audio_only)
{
    if (!boot_kmods)
        return;
    message(fs ? kmod_marker91 : "SH235 NETWORK MODULE FROM BOOT IMAGE");
    message("\n");
    for (unsigned i = 0; i < sizeof kmod_files91 / sizeof kmod_files91[0]; i++)
    {
        if(audio_only && !net_eq92(kmod_files91[i].path,"/MODULES/audio.sys")) continue;
        /* Without ISO only the BIOS-staged network module is eligible.
         * Verify it against the same kernel-bound manifest before registering. */
        iso_node55 n;
        n.size = kmod_files91[i].size;
        if (fs)
        {
            if (!iso_lookup55(fs, kmod_files91[i].path, &n) ||
                n.size != kmod_files91[i].size || (n.flags & 2))
                continue;
        }
        else if (!net_eq92(kmod_files91[i].path,"/MODULES/network.kmod") ||
                 n.size > 28u*1024u || ul_get32(BUNDLE) != 0x3250434bu ||
                 BUNDLE[UL_SHELL_BUNDLE_MAX-1] != 1)
            continue;
        ul8 *p = allocate(e, n.size);
        if (!p)
            continue;
        if (!fs)
        {
            const ul8 *staged = BUNDLE + UL_SHELL_BUNDLE_MAX;
            for (ul32 j = 0; j < n.size; j++)
                p[j] = staged[j];
        }
        else if (!iso_read55(fs, &n, 0, p, n.size))
        {
            release(e, p);
            continue;
        }
        ul8 hash[32];
        sha256_sum75(p, n.size, hash);
        unsigned diff = 0;
        for (unsigned j = 0; j < 32; j++)
            diff |= hash[j] ^ kmod_files91[i].hash[j];
        if (diff || kmod_image_register91(&boot_kmods->runtime, p, n.size) < 0)
        {
            release(e, p);
            message("KMOD91 MEDIA REJECTED\n");
        }
        else
            message("KMOD91 MEDIA REGISTERED\n");
    }
    int audio=kmod_find91(&boot_kmods->runtime.manager,"audio.sys");
    if(audio>=0 && !kmod_load91(&boot_kmods->runtime.manager,(unsigned)audio)) {
        if(audio_attach189()) { (void)kmod_unload91(&boot_kmods->runtime.manager,(unsigned)audio); message("AUDIO189 STATIC FALLBACK\n"); }
    }
    if(audio_only) return;
    bochs_attach263();
    vmware_attach267();
    /* Optional module; all DHCP/ARP state stays in the native NIC owner. */
    int driver = kmod_find91(&boot_kmods->runtime.manager, "rtl8139.sys");
    if (driver >= 0 && !kmod_load91(&boot_kmods->runtime.manager, (unsigned)driver) &&
        rtl_attach105())
    {
        (void)kmod_unload91(&boot_kmods->runtime.manager, (unsigned)driver);
        message("NET105 RTL8139 STATIC FALLBACK\n");
    }
    int id = kmod_find91(&boot_kmods->runtime.manager, "network.kmod");
    if (id >= 0 && !kmod_load91(&boot_kmods->runtime.manager, (unsigned)id))
    {
        if (net_attach92())
        {
            (void)kmod_unload91(&boot_kmods->runtime.manager, (unsigned)id);
            message("NET92 STATIC FALLBACK\n");
        }
    }
}
static void kmods_iso91(boot_env50 *e, iso_fs55 *fs) { kmods_iso_select189(e,fs,0); }
static int kmods_cleanup91(boot_env50 *e)
{
    if (!boot_kmods)
        return 1;
    /* No safe hardware shutdown yet: retain arena and module reference. */
    if (vmware_owned278 || vmware_bound275 || vmware_binding275.state) return 0;
    if (audio_detach189() || net_detach92() || rtl_detach105())
        return 0;
    audio_bind189=0;
    net_bind_native92 = 0;
    rtl_bind_native105 = 0;
    pe_dispatch91_set(0);
    kmod_manager91 *m = &boot_kmods->runtime.manager;
    for (unsigned i = m->count; i > 0; i--)
        while (m->slots[i - 1].owners)
        {
            if (kmod_unload91(m, i - 1))
            {
                message("KMOD91 STOP FAILED - ARENA RETAINED\n");
                return 0;
            }
        }
    release(e, boot_kmods);
    boot_kmods = 0;
    return 1;
}
static void kmod_output91(void *c, const char *s)
{
    rede_app70 *r = c;
    while (*s && r->length < sizeof r->output - 1)
        r->output[r->length++] = (ul8)*s++;
    if (r->length < sizeof r->output)
        r->output[r->length++] = '\n';
}
static int kmod_app91(rede_app70 *r)
{
    if (r->op != APP70_START || !boot_kmods)
        return 0;
    r->length = 0;
    if(net_eq92(r->input,"audio.sys") && (net_eq92(r->program,"modunload")||net_eq92(r->program,"modstop"))) {
        kmod_output91(r,"AUDIO.SYS is pinned until supervisor shutdown"); r->status=APP70_FAILED; return 1;
    }
    int netcmd = net_eq92(r->input, "network.kmod"), rtlcmd = net_eq92(r->input, "rtl8139.sys");
    int rtl_unload =
        rtlcmd && (net_eq92(r->program, "modunload") || net_eq92(r->program, "modstop"));
    int rtl_load = rtlcmd && (net_eq92(r->program, "modload") || net_eq92(r->program, "modstart"));
    if (rtl_unload && rtl_detach105())
    {
        kmod_output91(r, "Driver still in use");
        r->status = APP70_FAILED;
        return 1;
    }
    int unloading =
        netcmd && (net_eq92(r->program, "modunload") || net_eq92(r->program, "modstop"));
    int loading = netcmd && (net_eq92(r->program, "modload") || net_eq92(r->program, "modstart"));
    if (unloading && net_detach92())
    {
        kmod_output91(r, "Network service still in use");
        r->status = APP70_FAILED;
        return 1;
    }
    if (!kmod_command91(&boot_kmods->runtime, r->program, r->input, kmod_output91, r))
        return 0;
    if (loading || unloading)
    {
        int id = kmod_find91(&boot_kmods->runtime.manager, "network.kmod");
        if (id >= 0 && boot_kmods->runtime.manager.slots[id].state == 2 && net_attach92())
            kmod_output91(r, "Network service not attached; static fallback");
    }
    if (rtl_load || rtl_unload)
    {
        int id = kmod_find91(&boot_kmods->runtime.manager, "rtl8139.sys");
        if (id >= 0 && boot_kmods->runtime.manager.slots[id].state == 2 && rtl_attach105())
            kmod_output91(r, "Driver service not attached; static fallback");
    }
    r->status = APP70_DONE;
    return 1;
}
