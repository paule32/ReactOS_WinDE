/* Trusted build-embedded PE32 modules. No user-supplied Ring-0 code. */
#include "../../kmod/module_runtime.h"
#include "../../kmod/broker.h"
#include "../../kmod/dispatch.h"
#include "../../../drivers/audio/pcm187.h"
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
